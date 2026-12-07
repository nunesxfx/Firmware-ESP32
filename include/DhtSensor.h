#pragma once

#include <Arduino.h>
#include <DHT.h>

#include "SensorData.h"

class DhtSensor {
 public:
  DhtSensor(uint8_t pin, unsigned long intervalMs);

  void begin();
  void update(unsigned long currentTime, SensorData& data);

 private:
  DHT sensor_;
  unsigned long intervalMs_;
  unsigned long lastReadTime_ = 0;
};
