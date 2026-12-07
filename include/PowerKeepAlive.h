#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

class PowerKeepAlive {
 public:
  PowerKeepAlive(uint8_t ledPin, unsigned long intervalMs, unsigned long pulseMs);

  void begin();
  void update(unsigned long currentTime);

 private:
  static void core0WorkerTask(void* param);
  void runComputeSlice(unsigned long durationMs);

  uint8_t ledPin_;
  unsigned long intervalMs_;
  unsigned long pulseMs_;
  unsigned long lastPulseTime_ = 0;
  TaskHandle_t core0TaskHandle_ = nullptr;
  volatile float mathSink_ = 1.0F;
};
