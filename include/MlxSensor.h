#pragma once

#include <Wire.h>
#include <Adafruit_MLX90614.h>

#include "SensorData.h"

class MlxSensor {
 public:
  MlxSensor(uint8_t address, unsigned long intervalMs);

  bool begin(TwoWire* wire);
  bool update(unsigned long currentTime, SensorData& data);

 private:
  Adafruit_MLX90614 sensor_;
  uint8_t address_;
  unsigned long intervalMs_;
  unsigned long lastReadTime_ = 0;
};
