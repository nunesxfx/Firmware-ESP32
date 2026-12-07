#pragma once

#include <Arduino.h>

// Centraliza os pinos, endereços I2C, intervalos de leitura e UUIDs do BLE
namespace ProjectConfig {

// Pinos de sensores e periféricos do ESP32
constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t SD_CS_PIN = 5;
constexpr uint8_t BATTERY_ADC_PIN = 34;
constexpr uint8_t KEEPALIVE_LED_PIN = 2;
constexpr uint8_t I2C_SDA = 21;
constexpr uint8_t I2C_SCL = 22;

// Parâmetros de energia e frequência da CPU
constexpr float BATTERY_DIVIDER_RATIO = 2.0F;
constexpr uint32_t CPU_FREQ_MHZ = 240;
constexpr unsigned long KEEPALIVE_INTERVAL_MS = 15000;
constexpr unsigned long KEEPALIVE_PULSE_MS = 1000;

// Configuração do display OLED e barramento I2C
constexpr uint8_t OLED_WIDTH = 128;
constexpr uint8_t OLED_HEIGHT = 64;
constexpr int8_t OLED_RESET = -1;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint8_t MLX_ADDRESS = 0x5A;

// Intervalos de coleta e sincronização (sem travar o loop)
constexpr unsigned long MLX_INTERVAL_MS = 500;
constexpr unsigned long DHT_INTERVAL_MS = 2000;
constexpr unsigned long BATTERY_INTERVAL_MS = 5000;
constexpr unsigned long OFFLINE_LOG_INTERVAL_MS = 15000;
constexpr unsigned long OFFLINE_SYNC_INTERVAL_MS = 250;
constexpr unsigned long SD_LOG_INTERVAL_MS = 15000;

// Identificação genérica do serviço Bluetooth Low Energy (BLE) para demonstração
constexpr char BLE_DEVICE_NAME[] = "ESP32-Telemetria-BLE";
constexpr char BLE_SERVICE_UUID[] = "00000001-0000-1000-8000-00805f9b34fb";
constexpr char BLE_TELEMETRY_UUID[] = "00000002-0000-1000-8000-00805f9b34fb";

}  // namespace ProjectConfig
