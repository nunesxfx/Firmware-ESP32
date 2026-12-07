#include "BatteryMonitor.h"

#include <cmath>

namespace {

constexpr uint8_t ADC_SAMPLES = 16;
constexpr float MIN_VALID_BATTERY_V = 2.50F;
constexpr float MAX_VALID_BATTERY_V = 4.50F;
constexpr float EMA_ALPHA = 0.25F;

struct VoltagePoint {
  float voltage;
  int percent;
};

constexpr VoltagePoint LI_ION_CURVE[] = {
    {4.20F, 100}, {4.10F, 90}, {4.00F, 80}, {3.90F, 70},
    {3.82F, 60},  {3.76F, 50}, {3.70F, 40}, {3.64F, 30},
    {3.55F, 20},  {3.42F, 10}, {3.25F, 0},
};

}  // namespace

BatteryMonitor::BatteryMonitor(uint8_t adcPin, float dividerRatio,
                               unsigned long intervalMs)
    : adcPin_(adcPin), dividerRatio_(dividerRatio), intervalMs_(intervalMs) {}

void BatteryMonitor::begin() {
  pinMode(adcPin_, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(adcPin_, ADC_11db);
}

float BatteryMonitor::readVoltage() const {
  uint32_t totalMilliVolts = 0;
  for (uint8_t i = 0; i < ADC_SAMPLES; ++i) {
    totalMilliVolts += analogReadMilliVolts(adcPin_);
  }
  const float avgPinVolts =
      (static_cast<float>(totalMilliVolts) / ADC_SAMPLES) / 1000.0F;
  return avgPinVolts * dividerRatio_;
}

int BatteryMonitor::voltageToPercent(float voltage) {
  if (voltage >= LI_ION_CURVE[0].voltage) {
    return 100;
  }
  constexpr size_t count = sizeof(LI_ION_CURVE) / sizeof(LI_ION_CURVE[0]);
  if (voltage <= LI_ION_CURVE[count - 1].voltage) {
    return 0;
  }

  for (size_t i = 0; i + 1 < count; ++i) {
    const auto& high = LI_ION_CURVE[i];
    const auto& low = LI_ION_CURVE[i + 1];
    if (voltage >= low.voltage) {
      const float ratio = (voltage - low.voltage) / (high.voltage - low.voltage);
      return low.percent +
             static_cast<int>(lroundf(ratio * (high.percent - low.percent)));
    }
  }
  return 0;
}

void BatteryMonitor::update(unsigned long currentTime, SensorData& data) {
  if (hasRead_ && currentTime - lastReadTime_ < intervalMs_) {
    return;
  }

  lastReadTime_ = currentTime;
  const float measuredVoltage = readVoltage();

  if (isnan(measuredVoltage) || measuredVoltage < MIN_VALID_BATTERY_V ||
      measuredVoltage > MAX_VALID_BATTERY_V) {
    data.batteryValid = false;
    data.batteryPercent = -1;
    data.batteryVoltage = 0.0F;
    hasRead_ = true;
    return;
  }

  if (!data.batteryValid || !hasRead_) {
    filteredVoltage_ = measuredVoltage;
  } else {
    filteredVoltage_ =
        (EMA_ALPHA * measuredVoltage) + ((1.0F - EMA_ALPHA) * filteredVoltage_);
  }
  hasRead_ = true;

  data.batteryVoltage = filteredVoltage_;
  data.batteryPercent = voltageToPercent(filteredVoltage_);
  data.batteryValid = true;

  Serial.print("Bateria: ");
  Serial.print(data.batteryVoltage, 2);
  Serial.print(" V (");
  Serial.print(data.batteryPercent);
  Serial.println("%)");
}
