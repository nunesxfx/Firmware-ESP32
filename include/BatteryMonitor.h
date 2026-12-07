#pragma once

#include <Arduino.h>

#include "SensorData.h"

class BatteryMonitor {
 public:
  BatteryMonitor(uint8_t adcPin, float dividerRatio, unsigned long intervalMs);

  void begin();
  void update(unsigned long currentTime, SensorData& data);

 private:
  static int voltageToPercent(float voltage);
  float readVoltage() const;

  uint8_t adcPin_;
  float dividerRatio_;
  unsigned long intervalMs_;
  unsigned long lastReadTime_ = 0;
  bool hasRead_ = false;
  float filteredVoltage_ = 0.0F;
};
