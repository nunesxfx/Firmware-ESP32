#pragma once

#include <Arduino.h>

#include "SensorData.h"

class SdLogger {
 public:
  SdLogger(uint8_t csPin, unsigned long logIntervalMs);

  bool begin();
  bool logIfDue(unsigned long currentTime, const SensorData& data,
                bool bleConnected);
  bool isAvailable() const;

 private:
  bool ensureHeader();

  uint8_t csPin_;
  unsigned long logIntervalMs_;
  unsigned long lastLogTime_ = 0;
  bool available_ = false;
};
