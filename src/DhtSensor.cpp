#include "DhtSensor.h"

DhtSensor::DhtSensor(uint8_t pin, unsigned long intervalMs)
    : sensor_(pin, DHT22), intervalMs_(intervalMs) {}

void DhtSensor::begin() {
  sensor_.begin();
}

void DhtSensor::update(unsigned long currentTime, SensorData& data) {
  if (currentTime - lastReadTime_ < intervalMs_) {
    return;
  }

  lastReadTime_ = currentTime;

  const float humidity = sensor_.readHumidity();
  const float temperature = sensor_.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    data.dhtValid = false;
    Serial.println("Falha ao ler dados do sensor DHT22!");
  } else {
    data.humidity = humidity;
    data.ambientTemperature = temperature;
    data.dhtValid = true;

    Serial.print("Temp Ambiente: ");
    Serial.print(data.ambientTemperature, 2);
    Serial.println(" C");
    Serial.print("Umidade: ");
    Serial.print(data.humidity, 1);
    Serial.println(" %");
  }

  Serial.println("---");
}
