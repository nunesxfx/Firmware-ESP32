#include "PowerKeepAlive.h"

#include <cmath>

namespace {

constexpr unsigned long SLICE_DURATION_MS = 20;

}  // namespace

PowerKeepAlive::PowerKeepAlive(uint8_t ledPin, unsigned long intervalMs,
                               unsigned long pulseMs)
    : ledPin_(ledPin), intervalMs_(intervalMs), pulseMs_(pulseMs) {}

void PowerKeepAlive::begin() {
  pinMode(ledPin_, OUTPUT);
  digitalWrite(ledPin_, LOW);

  xTaskCreatePinnedToCore(core0WorkerTask, "KeepAliveC0", 2048, this, 1,
                          &core0TaskHandle_, 0);
}

void PowerKeepAlive::update(unsigned long currentTime) {
  if (currentTime - lastPulseTime_ < intervalMs_) {
    return;
  }
  lastPulseTime_ = currentTime;

  digitalWrite(ledPin_, HIGH);
  if (core0TaskHandle_ != nullptr) {
    xTaskNotifyGive(core0TaskHandle_);
  }

  const unsigned long startMs = millis();
  while (millis() - startMs < pulseMs_) {
    runComputeSlice(SLICE_DURATION_MS);
    vTaskDelay(1);
  }

  digitalWrite(ledPin_, LOW);
}

void PowerKeepAlive::core0WorkerTask(void* param) {
  auto* self = static_cast<PowerKeepAlive*>(param);
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const unsigned long startMs = millis();
    while (millis() - startMs < self->pulseMs_) {
      self->runComputeSlice(SLICE_DURATION_MS);
      vTaskDelay(1);
    }
  }
}

void PowerKeepAlive::runComputeSlice(unsigned long durationMs) {
  const unsigned long sliceStart = millis();
  float acc = mathSink_;
  uint32_t mix = 0x13579BDFUL;
  while (millis() - sliceStart < durationMs) {
    for (int i = 0; i < 256; ++i) {
      mix = (mix * 1664525UL) + 1013904223UL;
      acc = (acc * 1.000123F) + static_cast<float>(mix & 0xFFU) * 0.001F;
      if (acc > 1000.0F) {
        acc = 1.0F;
      }
    }
  }
  mathSink_ = acc;
}
