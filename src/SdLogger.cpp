#include "SdLogger.h"

#include <SD.h>
#include <SPI.h>
#include <cmath>

namespace {

constexpr char SD_LOG_PATH[] = "/telemetria_log.csv";
constexpr uint32_t SD_SPI_FREQ_HZ = 4000000;

}  // namespace

SdLogger::SdLogger(uint8_t csPin, unsigned long logIntervalMs)
    : csPin_(csPin), logIntervalMs_(logIntervalMs) {}

bool SdLogger::begin() {
  SPI.begin(18, 19, 23, csPin_);
  available_ = SD.begin(csPin_, SPI, SD_SPI_FREQ_HZ);
  if (!available_) {
    Serial.println(
        "AVISO: Modulo/Cartao SD nao detectado (seguindo com LittleFS).");
    return false;
  }
  ensureHeader();
  Serial.println("Cartao SD pronto (/telemetria_log.csv).");
  return true;
}

bool SdLogger::isAvailable() const { return available_; }

bool SdLogger::ensureHeader() {
  if (!available_ || SD.exists(SD_LOG_PATH)) {
    return true;
  }
  File file = SD.open(SD_LOG_PATH, FILE_WRITE);
  if (!file) {
    return false;
  }
  file.println("uptime_s,pele_c,ambiente_c,umidade_pct,dht_valido,bateria_pct,modo");
  file.close();
  return true;
}

bool SdLogger::logIfDue(unsigned long currentTime, const SensorData& data,
                        bool bleConnected) {
  if (!available_ || !data.bodyValid || isnan(data.bodyTemperature)) {
    return false;
  }
  if (lastLogTime_ != 0 && currentTime - lastLogTime_ < logIntervalMs_) {
    return false;
  }
  lastLogTime_ = currentTime;

  File file = SD.open(SD_LOG_PATH, FILE_APPEND);
  if (!file) {
    Serial.println("AVISO: Falha ao gravar no cartao SD.");
    return false;
  }

  char line[96];
  const int battery = data.batteryValid ? data.batteryPercent : -1;
  snprintf(line, sizeof(line), "%lu,%.1f,%.1f,%.1f,%d,%d,%s",
           currentTime / 1000UL, data.bodyTemperature,
           data.dhtValid ? data.ambientTemperature : 0.0F,
           data.dhtValid ? data.humidity : 0.0F, data.dhtValid ? 1 : 0, battery,
           bleConnected ? "ONLINE" : "OFFLINE");
  file.println(line);
  file.close();
  return true;
}
