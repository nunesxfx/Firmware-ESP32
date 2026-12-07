#pragma once

#include <BLE2902.h>
#include <BLECharacteristic.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEService.h>
#include <BLEUtils.h>

#include "OfflineStorage.h"
#include "SensorData.h"

class BleTelemetry {
 public:
  BleTelemetry(const char* deviceName, const char* serviceUuid,
               const char* telemetryUuid);

  void begin();
  void publish(const SensorData& data);
  bool publishBuffered(const OfflineRecord& record, uint32_t currentUptimeSec);
  bool isSubscribed() const;
  bool getPairingPin(uint32_t& pinOut) const;

 private:
  class ServerCallbacks;
  class SecurityCallbacks;
  BLECharacteristic* characteristic_ = nullptr;
  BLE2902* cccd_ = nullptr;
  BLEServer* server_ = nullptr;
  volatile bool clientConnected_ = false;
  volatile bool pairingActive_ = false;
  volatile uint32_t pairingPin_ = 0;
  const char* deviceName_;
  const char* serviceUuid_;
  const char* telemetryUuid_;
};
