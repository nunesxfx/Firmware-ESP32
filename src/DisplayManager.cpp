#include <Wire.h>

#include "DisplayManager.h"

DisplayManager::DisplayManager(uint8_t width, uint8_t height, int8_t resetPin,
                               uint8_t address)
    : display_(width, height, &Wire, resetPin, 100000UL, 100000UL),
      address_(address) {}

bool DisplayManager::begin() {
  return display_.begin(SSD1306_SWITCHCAPVCC, address_);
}

void DisplayManager::showStartupMessage() {
  showMessage("Iniciando sensores...");
}

void DisplayManager::showMlxError() {
  showMessage("Erro no MLX90614!");
}

void DisplayManager::showPairingPin(uint32_t pin) {
  char pinText[8];
  snprintf(pinText, sizeof(pinText), "%06lu", static_cast<unsigned long>(pin));

  display_.clearDisplay();
  display_.setTextColor(SSD1306_WHITE);
  display_.setTextSize(1);
  display_.setCursor(18, 4);
  display_.print("PAREAMENTO BLE");
  display_.drawLine(0, 15, 127, 15, SSD1306_WHITE);

  display_.setCursor(16, 22);
  display_.print("Digite o PIN:");

  display_.setTextSize(2);
  display_.setCursor(28, 38);
  display_.print(pinText);
  display_.display();
}

void DisplayManager::showMessage(const char* message) {
  display_.clearDisplay();
  display_.setTextSize(1);
  display_.setTextColor(SSD1306_WHITE);
  display_.setCursor(0, 25);
  display_.println(message);
  display_.display();
}

void DisplayManager::render(const SensorData& data) {
  display_.clearDisplay();
  display_.setTextColor(SSD1306_WHITE);

  display_.setTextSize(1);
  display_.setCursor(0, 4);
  display_.print("TELEMETRIA IoT");
  display_.setCursor(78, 4);
  if (data.batteryValid) {
    display_.print("Bat:");
    display_.print(data.batteryPercent);
    display_.print("%");
  } else {
    display_.print("Pwr:USB");
  }
  display_.drawLine(0, 15, 127, 15, SSD1306_WHITE);

  display_.setCursor(0, 20);
  display_.print("Pele (IR):");
  display_.setTextSize(2);
  display_.setCursor(0, 31);
  if (data.bodyValid) {
    display_.print(data.bodyTemperature, 1);
    display_.setTextSize(1);
    display_.print(" ");
    display_.print((char)247);
    display_.print("C");
  } else {
    display_.print("--.-");
    display_.setTextSize(1);
    display_.print(" ");
    display_.print((char)247);
    display_.print("C");
  }

  display_.drawLine(0, 49, 127, 49, SSD1306_WHITE);

  display_.setTextSize(1);
  display_.setCursor(0, 54);
  if (data.dhtValid) {
    display_.print("Amb:");
    display_.print(data.ambientTemperature, 1);
    display_.print((char)247);
    display_.print("C | Umid:");
    display_.print(data.humidity, 0);
    display_.print("%");
  } else {
    display_.print("DHT22: Aguardando...");
  }

  display_.display();
}
