#include "MlxSensor.h"

#include <cmath>

namespace {

constexpr float MIN_VALID_OBJECT_TEMP_C = -20.0F;
constexpr float MAX_VALID_OBJECT_TEMP_C = 100.0F;

}  // namespace

MlxSensor::MlxSensor(uint8_t address, unsigned long intervalMs)
    : address_(address), intervalMs_(intervalMs) {}

bool MlxSensor::begin(TwoWire* wire) {
  return sensor_.begin(address_, wire);
}

bool MlxSensor::update(unsigned long currentTime, SensorData& data) {
  if (currentTime - lastReadTime_ < intervalMs_) {
    return false;
  }

  lastReadTime_ = currentTime;
  const float reading = sensor_.readObjectTempC();

  if (isnan(reading) || reading < MIN_VALID_OBJECT_TEMP_C ||
      reading > MAX_VALID_OBJECT_TEMP_C) {
    data.bodyValid = false;
    Serial.println("Falha ao ler dados do sensor MLX90614!");
    return true;
  }

  data.bodyTemperature = reading;
  data.bodyValid = true;

  Serial.print("Temperatura da pele: ");
  Serial.print(data.bodyTemperature, 1);
  Serial.println(" C");

  return true;
}
