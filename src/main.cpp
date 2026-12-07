#include <Wire.h>
#include <esp_system.h>

#include "BatteryMonitor.h"
#include "BleTelemetry.h"
#include "DhtSensor.h"
#include "DisplayManager.h"
#include "MlxSensor.h"
#include "OfflineStorage.h"
#include "PowerKeepAlive.h"
#include "ProjectConfig.h"
#include "SdLogger.h"
#include "SensorData.h"

namespace {

constexpr unsigned long MLX_RETRY_INTERVAL_MS = 3000;

// Estrutura compartilhada com a última leitura consolidada dos sensores
SensorData sensorData;

// Instâncias dos módulos de hardware e armazenamento
DhtSensor dhtSensor(ProjectConfig::DHT_PIN, ProjectConfig::DHT_INTERVAL_MS);
MlxSensor mlxSensor(ProjectConfig::MLX_ADDRESS, ProjectConfig::MLX_INTERVAL_MS);
BatteryMonitor batteryMonitor(ProjectConfig::BATTERY_ADC_PIN,
                              ProjectConfig::BATTERY_DIVIDER_RATIO,
                              ProjectConfig::BATTERY_INTERVAL_MS);
OfflineStorage offlineStorage(ProjectConfig::OFFLINE_LOG_INTERVAL_MS);
SdLogger sdLogger(ProjectConfig::SD_CS_PIN, ProjectConfig::SD_LOG_INTERVAL_MS);
PowerKeepAlive powerKeepAlive(ProjectConfig::KEEPALIVE_LED_PIN,
                              ProjectConfig::KEEPALIVE_INTERVAL_MS,
                              ProjectConfig::KEEPALIVE_PULSE_MS);
BleTelemetry bleTelemetry(ProjectConfig::BLE_DEVICE_NAME,
                          ProjectConfig::BLE_SERVICE_UUID,
                          ProjectConfig::BLE_TELEMETRY_UUID);
DisplayManager displayManager(ProjectConfig::OLED_WIDTH,
                              ProjectConfig::OLED_HEIGHT,
                              ProjectConfig::OLED_RESET,
                              ProjectConfig::OLED_ADDRESS);

// Estado de inicialização e controle do PIN de pareamento BLE
bool displayReady = false;
bool mlxReady = false;
unsigned long lastMlxRetryTime = 0;
unsigned long lastOfflineSyncTime = 0;
bool showingPairingPin = false;
uint32_t displayedPin = 0;

}  // namespace

void setup() {
  // 1. Configuração básica da CPU e monitor serial
  setCpuFrequencyMhz(ProjectConfig::CPU_FREQ_MHZ);
  Serial.begin(115200);
  Serial.printf("Reset reason: %d\n", static_cast<int>(esp_reset_reason()));

  // 2. Inicialização dos módulos locais (armazenamento, bateria, sensores e BLE)
  offlineStorage.begin();
  sdLogger.begin();
  batteryMonitor.begin();
  powerKeepAlive.begin();
  dhtSensor.begin();
  bleTelemetry.begin();
  delay(150);

  // 3. Inicialização do barramento I2C (Display OLED e sensor MLX90614)
  Wire.begin(ProjectConfig::I2C_SDA, ProjectConfig::I2C_SCL, 100000);

  displayReady = displayManager.begin();
  if (!displayReady) {
    Serial.print("AVISO: Display OLED nao encontrado no endereco 0x");
    Serial.println(ProjectConfig::OLED_ADDRESS, HEX);
  } else {
    displayManager.showStartupMessage();
  }

  mlxReady = mlxSensor.begin(&Wire);
  if (!mlxReady) {
    Serial.println("ERRO: Sensor MLX90614 nao encontrado! Tentando novamente...");
    if (displayReady) {
      displayManager.showMlxError();
    }
  } else {
    Serial.println("MLX90614 conectado!");
  }
}

void loop() {
  const unsigned long currentTime = millis();

  // 1. Prioridade máxima: exibir o PIN de 6 dígitos durante pareamento BLE seguro
  uint32_t pairingPin = 0;
  if (bleTelemetry.getPairingPin(pairingPin)) {
    if (displayReady && (!showingPairingPin || displayedPin != pairingPin)) {
      displayManager.showPairingPin(pairingPin);
      showingPairingPin = true;
      displayedPin = pairingPin;
    }
    return;
  }
  if (showingPairingPin) {
    showingPairingPin = false;
    if (displayReady) {
      displayManager.render(sensorData);
    }
  }

  // 2. Atualizações periódicas de bateria, pulso keep-alive e sensor ambiente
  batteryMonitor.update(currentTime, sensorData);
  powerKeepAlive.update(currentTime);
  dhtSensor.update(currentTime, sensorData);

  // 3. Reconexão automática caso o sensor MLX90614 falhe na inicialização
  if (!mlxReady) {
    if (currentTime - lastMlxRetryTime >= MLX_RETRY_INTERVAL_MS) {
      lastMlxRetryTime = currentTime;
      mlxReady = mlxSensor.begin(&Wire);
      if (mlxReady) {
        Serial.println("MLX90614 reconectado!");
      }
    }
    return;
  }

  // 4. Sincronização do buffer offline (LittleFS) quando o app reconecta via BLE
  if (bleTelemetry.isSubscribed() && offlineStorage.hasPending() &&
      currentTime - lastOfflineSyncTime >=
          ProjectConfig::OFFLINE_SYNC_INTERVAL_MS) {
    lastOfflineSyncTime = currentTime;
    OfflineRecord buffered{};
    if (offlineStorage.peekNext(buffered) &&
        bleTelemetry.publishBuffered(buffered, currentTime / 1000UL)) {
      offlineStorage.advanceAndCleanup();
    }
  }

  // 5. Leitura principal de temperatura corporal e envio/gravação
  if (mlxSensor.update(currentTime, sensorData)) {
    const bool subscribed = bleTelemetry.isSubscribed();
    if (subscribed) {
      bleTelemetry.publish(sensorData);
    } else {
      offlineStorage.logIfDue(currentTime, sensorData);
    }
    sdLogger.logIfDue(currentTime, sensorData, subscribed);
    if (displayReady) {
      displayManager.render(sensorData);
    }
  }
}
