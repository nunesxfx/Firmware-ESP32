#include "OfflineStorage.h"

#include <LittleFS.h>
#include <cmath>

namespace {

constexpr char OFFLINE_FILE_PATH[] = "/offline.bin";
constexpr size_t MAX_OFFLINE_RECORDS = 2000;
constexpr uint8_t FLAG_DHT_VALID = 0x01;

int16_t toDeci(float value) {
  if (isnan(value)) {
    return 0;
  }
  return static_cast<int16_t>(lroundf(value * 10.0F));
}

}  // namespace

OfflineStorage::OfflineStorage(unsigned long logIntervalMs)
    : logIntervalMs_(logIntervalMs) {}

bool OfflineStorage::begin() {
  ready_ = LittleFS.begin(true);
  if (!ready_) {
    Serial.println("AVISO: LittleFS indisponivel; buffer offline desativado.");
    return false;
  }
  loadState();
  Serial.printf("LittleFS pronto (registros offline pendentes: %u)\n",
                static_cast<unsigned int>(pendingCount()));
  return true;
}

void OfflineStorage::loadState() {
  readIndex_ = 0;
  totalRecords_ = 0;
  if (!LittleFS.exists(OFFLINE_FILE_PATH)) {
    return;
  }
  File file = LittleFS.open(OFFLINE_FILE_PATH, "r");
  if (!file) {
    return;
  }
  totalRecords_ = file.size() / sizeof(OfflineRecord);
  file.close();
}

bool OfflineStorage::hasPending() const {
  return ready_ && readIndex_ < totalRecords_;
}

size_t OfflineStorage::pendingCount() const {
  if (!ready_ || readIndex_ >= totalRecords_) {
    return 0;
  }
  return totalRecords_ - readIndex_;
}

bool OfflineStorage::logIfDue(unsigned long currentTime,
                              const SensorData& data) {
  if (!ready_ || !data.bodyValid || isnan(data.bodyTemperature)) {
    return false;
  }
  if (lastLogTime_ != 0 && currentTime - lastLogTime_ < logIntervalMs_) {
    return false;
  }
  lastLogTime_ = currentTime;

  if (totalRecords_ >= MAX_OFFLINE_RECORDS) {
    return false;
  }

  OfflineRecord record{};
  record.skinTempDeci = toDeci(data.bodyTemperature);
  record.ambientTempDeci = data.dhtValid ? toDeci(data.ambientTemperature) : 0;
  record.humidityDeci = data.dhtValid ? toDeci(data.humidity) : 0;
  record.batteryPercent =
      data.batteryValid ? static_cast<int8_t>(data.batteryPercent) : -1;
  record.flags = data.dhtValid ? FLAG_DHT_VALID : 0;
  record.uptimeSec = currentTime / 1000UL;

  File file = LittleFS.open(OFFLINE_FILE_PATH, "a");
  if (!file) {
    return false;
  }
  const size_t written =
      file.write(reinterpret_cast<const uint8_t*>(&record), sizeof(record));
  file.close();

  if (written != sizeof(record)) {
    return false;
  }
  totalRecords_++;
  Serial.printf("Offline salvo no LittleFS (#%u, pele=%.1f C)\n",
                static_cast<unsigned int>(pendingCount()),
                data.bodyTemperature);
  return true;
}

bool OfflineStorage::peekNext(OfflineRecord& recordOut) {
  if (!hasPending()) {
    return false;
  }
  File file = LittleFS.open(OFFLINE_FILE_PATH, "r");
  if (!file) {
    return false;
  }
  const size_t offset = readIndex_ * sizeof(OfflineRecord);
  if (!file.seek(offset)) {
    file.close();
    return false;
  }
  const size_t bytesRead =
      file.read(reinterpret_cast<uint8_t*>(&recordOut), sizeof(recordOut));
  file.close();
  return bytesRead == sizeof(recordOut);
}

void OfflineStorage::advanceAndCleanup() {
  if (!hasPending()) {
    return;
  }
  readIndex_++;
  if (readIndex_ >= totalRecords_) {
    LittleFS.remove(OFFLINE_FILE_PATH);
    readIndex_ = 0;
    totalRecords_ = 0;
    Serial.println("Buffer offline LittleFS sincronizado e limpo!");
  }
}
