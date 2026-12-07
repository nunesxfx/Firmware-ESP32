#pragma once

struct SensorData {
  float bodyTemperature = 0.0F;
  float ambientTemperature = 0.0F;
  float humidity = 0.0F;
  float batteryVoltage = 0.0F;
  int batteryPercent = -1;
  bool bodyValid = false;
  bool dhtValid = false;
  bool batteryValid = false;
};
