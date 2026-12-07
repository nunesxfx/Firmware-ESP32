#pragma once

#include <Adafruit_SSD1306.h>

#include "SensorData.h"

class DisplayManager {
 public:
  DisplayManager(uint8_t width, uint8_t height, int8_t resetPin,
                 uint8_t address);

  bool begin();
  void showStartupMessage();
  void showMlxError();
  void showPairingPin(uint32_t pin);
  void render(const SensorData& data);

 private:
  void showMessage(const char* message);

  Adafruit_SSD1306 display_;
  uint8_t address_;
};
