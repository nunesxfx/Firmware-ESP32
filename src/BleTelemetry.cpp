#include "BleTelemetry.h"

#include <BLE2902.h>
#include <BLEAdvertising.h>
#include <BLESecurity.h>
#include <cmath>
#include <cstring>

class BleTelemetry::ServerCallbacks : public BLEServerCallbacks {
 public:
  explicit ServerCallbacks(BleTelemetry* telemetry) : telemetry_(telemetry) {}

  void onConnect(BLEServer*) override { telemetry_->clientConnected_ = true; }

  void onDisconnect(BLEServer* server) override {
    telemetry_->clientConnected_ = false;
    telemetry_->pairingActive_ = false;
    server->startAdvertising();
  }

 private:
  BleTelemetry* telemetry_;
};

class BleTelemetry::SecurityCallbacks : public BLESecurityCallbacks {
 public:
  explicit SecurityCallbacks(BleTelemetry* telemetry) : telemetry_(telemetry) {}

  void onPassKeyNotify(uint32_t passKey) override {
    telemetry_->pairingPin_ = passKey;
    telemetry_->pairingActive_ = true;
    Serial.printf("PIN de pareamento BLE: %06lu\n",
                  static_cast<unsigned long>(passKey));
  }

  bool onSecurityRequest() override { return true; }

  void onAuthenticationComplete(esp_ble_auth_cmpl_t desc) override {
    telemetry_->pairingActive_ = false;
    if (desc.success) {
      Serial.println("Pareamento BLE autenticado com sucesso!");
    } else {
      Serial.printf("Falha na autenticacao BLE (motivo=%u)\n", desc.fail_reason);
    }
  }

 private:
  BleTelemetry* telemetry_;
};

BleTelemetry::BleTelemetry(const char* deviceName, const char* serviceUuid,
                           const char* telemetryUuid)
    : deviceName_(deviceName),
      serviceUuid_(serviceUuid),
      telemetryUuid_(telemetryUuid) {}

void BleTelemetry::begin() {
  // 1. Inicializa o controlador BLE com potência moderada e MTU de 64 bytes
  BLEDevice::init(deviceName_);
  BLEDevice::setPower(ESP_PWR_LVL_P6);
  BLEDevice::setMTU(64);
  BLEDevice::setSecurityCallbacks(new SecurityCallbacks(this));

  // 2. Cria servidor, serviço e característica protegida por criptografia + MITM
  server_ = BLEDevice::createServer();
  server_->setCallbacks(new ServerCallbacks(this));
  BLEService* service = server_->createService(serviceUuid_);
  characteristic_ = service->createCharacteristic(
      telemetryUuid_, BLECharacteristic::PROPERTY_READ |
                          BLECharacteristic::PROPERTY_NOTIFY);
  characteristic_->setAccessPermissions(ESP_GATT_PERM_READ_ENC_MITM);
  cccd_ = new BLE2902();
  cccd_->setAccessPermissions(ESP_GATT_PERM_READ_ENC_MITM |
                              ESP_GATT_PERM_WRITE_ENC_MITM);
  characteristic_->addDescriptor(cccd_);

  // 3. Configura LE Secure Connections + Bonding + PIN dinâmico de 6 dígitos
  BLESecurity::setForceAuthentication(false);
  BLESecurity::setAuthenticationMode(true, true, true);
  BLESecurity::setCapability(ESP_IO_CAP_OUT);
  BLESecurity::setPassKey(false);
  BLESecurity::regenPassKeyOnConnect(true);
  BLESecurity::setKeySize();
  BLESecurity::setInitEncryptionKey();
  BLESecurity::setRespEncryptionKey();
  service->start();

  // 4. Inicia o anúncio (advertising) para descoberta pelo cliente BLE
  BLEAdvertising* advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(serviceUuid_);
  advertising->setScanResponse(true);
  advertising->setMinPreferred(0x18);
  advertising->setMaxPreferred(0x30);
  advertising->start();

  Serial.print("BLE iniciado (PIN MITM ativo): ");
  Serial.println(deviceName_);
}

bool BleTelemetry::isSubscribed() const {
  return clientConnected_ && !pairingActive_ && cccd_ != nullptr &&
         cccd_->getNotifications();
}

bool BleTelemetry::getPairingPin(uint32_t& pinOut) const {
  if (!pairingActive_) {
    return false;
  }
  pinOut = pairingPin_;
  return true;
}

void BleTelemetry::publish(const SensorData& data) {
  if (characteristic_ == nullptr || !isSubscribed() || !data.bodyValid ||
      isnan(data.bodyTemperature)) {
    return;
  }

  char payload[40];
  const int batteryPercent = data.batteryValid ? data.batteryPercent : -1;
  const int length = snprintf(payload, sizeof(payload), "%.1f,%.1f,%.1f,%d,%d",
                              data.bodyTemperature, data.ambientTemperature,
                              data.humidity, data.dhtValid ? 1 : 0,
                              batteryPercent);
  if (length <= 0 || static_cast<size_t>(length) >= sizeof(payload)) {
    return;
  }
  characteristic_->setValue(reinterpret_cast<uint8_t*>(payload),
                            static_cast<size_t>(length));
  characteristic_->notify();
}

bool BleTelemetry::publishBuffered(const OfflineRecord& record,
                                   uint32_t currentUptimeSec) {
  if (characteristic_ == nullptr || !isSubscribed()) {
    return false;
  }
  const uint32_t ageSec = (currentUptimeSec >= record.uptimeSec)
                              ? (currentUptimeSec - record.uptimeSec)
                              : 0UL;
  const int dhtValid = (record.flags & 0x01) ? 1 : 0;
  char payload[48];
  const int length = snprintf(
      payload, sizeof(payload), "B,%.1f,%.1f,%.1f,%d,%d,%lu",
      record.skinTempDeci / 10.0F, record.ambientTempDeci / 10.0F,
      record.humidityDeci / 10.0F, dhtValid, static_cast<int>(record.batteryPercent),
      static_cast<unsigned long>(ageSec));
  if (length <= 0 || static_cast<size_t>(length) >= sizeof(payload)) {
    return false;
  }
  characteristic_->setValue(reinterpret_cast<uint8_t*>(payload),
                            static_cast<size_t>(length));
  characteristic_->notify();
  return true;
}
