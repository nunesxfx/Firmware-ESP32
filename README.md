# 📡 ESP32 Telemetria Térmica BLE

Firmware modular desenvolvido em **C++ (Arduino / PlatformIO)** para **ESP32**, responsável pela aquisição contínua de temperatura superficial, temperatura/umidade ambiente e nível de bateria, com exibição em display OLED, buffer offline em flash (`LittleFS`), log em cartão microSD e transmissão via **Bluetooth Low Energy (BLE)** com pareamento seguro por PIN.

---

## 📋 Sobre o Projeto

O firmware realiza a coleta periódica e não bloqueante de múltiplos sensores no ESP32, garantindo que nenhuma leitura seja perdida em caso de desconexão Bluetooth:

- **Programação Modular em C++** — cada periférico encapsulado em sua própria classe (`include/` e `src/`)
- **Execução Não Bloqueante** — temporização baseada em `millis()` no `loop()` para evitar travamentos
- **Segurança no Enlace BLE** — `LE Secure Connections`, bonding e proteção MITM com PIN dinâmico de 6 dígitos exibido no display OLED
- **Resiliência Offline** — gravação binária compacta em `LittleFS` (até 2.000 registros) com sincronização automática ao reconectar, além de log CSV contínuo em cartão microSD

---

## 🏗️ Arquitetura do Firmware

```text
┌─────────────────────────────────────────────────────────────┐
│                    main.cpp (Orquestrador)                  │
│   setup() · loop() não bloqueante · reconexão MLX90614      │
├──────────────────────────────┬──────────────────────────────┤
│      AQUISIÇÃO (Sensores)    │     SAÍDA & COMUNICAÇÃO      │
│  MlxSensor (I2C · 500 ms)    │  BleTelemetry (PIN / MITM)   │
│  DhtSensor (GPIO · 2 s)      │  DisplayManager (OLED I2C)   │
│  BatteryMonitor (ADC + EMA)  │  OfflineStorage (LittleFS)   │
│  PowerKeepAlive (Dual-Core)  │  SdLogger (SPI · CSV)        │
├──────────────────────────────┴──────────────────────────────┤
│              ProjectConfig.h & SensorData.h                 │
│     Pinos · Endereços I2C · Intervalos · Estado Shared      │
└─────────────────────────────────────────────────────────────┘
```

---

## 🛠️ Hardware e Tecnologias

| Componente / Camada | Especificação |
|---------------------|---------------|
| Microcontrolador | ESP32 (`esp32dev`, 240 MHz, partição `huge_app.csv`) |
| Linguagem / Build | C++ (Arduino Framework) + PlatformIO |
| Sensor Infravermelho | MLX90614 (barramento I²C `0x5A`, `GPIO 21/22`) |
| Sensor Ambiente | DHT22 (`GPIO 4`, temperatura e umidade relativa) |
| Display Local | OLED SSD1306 128×64 (I²C `0x3C`) |
| Armazenamento | Flash interna (`LittleFS`) + módulo microSD (SPI `GPIO 5/18/19/23`) |
| Energia | Monitoramento ADC (`GPIO 34`, divisor 2×, filtro EMA) + keep-alive dual-core (`GPIO 2`) |
| Comunicação | BLE 4.2+ com `ESP_GATT_PERM_READ_ENC_MITM` e PIN dinâmico |

---

## 🚀 Como Compilar

### Pré-requisitos

- **VS Code** com a extensão **PlatformIO IDE** (ou **PlatformIO CLI**)

### Passos

```powershell
# 1. Clone o repositório
git clone https://github.com/nunesxfx/esp32-telemetria-termica-ble.git
cd esp32-telemetria-termica-ble

# 2. Compile o firmware
pio run

# 3. (Opcional) Grave no ESP32 e abra o monitor serial
pio run -t upload
pio device monitor -b 115200
```

---

## 📁 Estrutura do Projeto

```text
esp32-telemetria-termica-ble/
├── platformio.ini                 # Configuração do ESP32 e bibliotecas Adafruit
├── include/
│   ├── ProjectConfig.h            # Pinos, endereços I2C, intervalos e UUIDs BLE
│   ├── SensorData.h               # Struct compartilhada com as leituras atuais
│   ├── MlxSensor.h                # Interface do sensor infravermelho MLX90614
│   ├── DhtSensor.h                # Interface do sensor ambiente DHT22
│   ├── BatteryMonitor.h           # Interface do monitor de bateria (ADC + EMA)
│   ├── BleTelemetry.h             # Interface do servidor BLE seguro (PIN/MITM)
│   ├── OfflineStorage.h           # Interface do buffer binário em LittleFS
│   ├── SdLogger.h                 # Interface do logger CSV em microSD
│   ├── DisplayManager.h           # Interface do display OLED SSD1306
│   └── PowerKeepAlive.h           # Interface do pulso dual-core para powerbank
├── src/
│   ├── main.cpp                   # Inicialização e loop principal não bloqueante
│   ├── MlxSensor.cpp              # Leitura e validação de faixa (-20..100 °C)
│   ├── DhtSensor.cpp              # Leitura periódica de ambiente e umidade
│   ├── BatteryMonitor.cpp         # Curva Li-Ion + média móvel exponencial (EMA)
│   ├── BleTelemetry.cpp           # Pareamento seguro com PIN e notificações BLE
│   ├── OfflineStorage.cpp         # Gravação e drenagem ordenada em LittleFS
│   ├── SdLogger.cpp               # Escrita de /telemetria_log.csv via SPI
│   ├── DisplayManager.cpp         # Telas de telemetria, erro e PIN de pareamento
│   └── PowerKeepAlive.cpp         # Tarefa FreeRTOS no Core 0 para carga periódica
├── .gitignore
└── README.md
```

---

## 📚 Conceitos Aplicados

| Conceito | Onde é aplicado |
|----------|----------------|
| **Encapsulamento e Modularidade (C++)** | Uma classe por periférico (`MlxSensor`, `BleTelemetry`, `OfflineStorage`, etc.) |
| **Temporização Não Bloqueante** | Controle por `millis()` em `main.cpp` e em cada módulo de sensor |
| **FreeRTOS Dual-Core** | `xTaskCreatePinnedToCore` e `xTaskNotifyGive` em `PowerKeepAlive.cpp` |
| **Protocolos de Hardware** | I²C (`Wire`), SPI (`SD`), ADC 12-bit e Bluetooth Low Energy (GATT) |
| **Segurança BLE** | `LE Secure Connections`, `Bonding` e `ESP_GATT_PERM_READ_ENC_MITM` |
| **Persistência Embarcada** | `LittleFS` (struct binária compacta) e `SD` (arquivo CSV) |
| **Filtragem de Sinal** | Sobreamostragem (16 leituras) + Média Móvel Exponencial (EMA) em `BatteryMonitor.cpp` |

---

## 📄 Direitos Autorais

**Todos os direitos reservados.** Código experimental acadêmico disponibilizado exclusivamente para visualização em portfólio técnico; não autorizado para redistribuição ou uso comercial sem consentimento prévio do autor.

---

<p align="center">
  Desenvolvido em C++ para ESP32 — Fatec Santo André
</p>
