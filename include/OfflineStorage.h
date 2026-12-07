#pragma once

#include <Arduino.h>

#include "SensorData.h"

struct OfflineRecord {
  int16_t skinTempDeci;
  int16_t ambientTempDeci;
  int16_t humidityDeci;
  int8_t batteryPercent;
  uint8_t flags;
  uint32_t uptimeSec;
};

class OfflineStorage {
 public:
  explicit OfflineStorage(unsigned long logIntervalMs);

  bool begin();
  bool logIfDue(unsigned long currentTime, const SensorData& data);
  bool hasPending() const;
  size_t pendingCount() const;
  bool peekNext(OfflineRecord& recordOut);
  void advanceAndCleanup();

 private:
  void loadState();

  unsigned long logIntervalMs_;
  unsigned long lastLogTime_ = 0;
  bool ready_ = false;
  size_t totalRecords_ = 0;
  size_t readIndex_ = 0;
};
