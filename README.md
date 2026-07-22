# CO₂ Monitor

[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange)](https://platformio.org/)
[![Framework](https://img.shields.io/badge/Framework-Arduino-blue)](https://github.com/espressif/arduino-esp32)
[![Board](https://img.shields.io/badge/Board-ESP32_Dev_Module-green)](https://www.espressif.com/en/products/devkits/esp32-devkitc)
[![License](https://img.shields.io/badge/License-MIT-yellow)](LICENSE)

ESP32-based indoor air quality monitor featuring an **ASAIR ACD10 / ACD1200 CO₂ sensor**, a real-time web dashboard, **Blynk IoT** cloud integration, and an RGB air quality indicator.

## 📋 Features

- **Real-time CO₂ & Temperature monitoring** — reads the ACD10 sensor over I2C every 5 seconds
- **Embedded Web Dashboard** — dark-themed responsive UI served directly from the ESP32 on port 80 with:
  - Large CO₂ gauge with animated ring
  - Temperature display
  - Historical trend chart (2 hours @ 1 reading/min)
  - Settings panel (WiFi, calibration, device info)
- **Blynk IoT Integration** — remote monitoring via the Blynk mobile app
- **RGB LED Air Quality Indicator** ([common anode](https://en.wikipedia.org/wiki/Common_anode)):

| CO₂ Level (ppm) | Color      | Meaning        |
|-----------------|------------|----------------|
| < 800           | 🟢 Green   | Fresh air      |
| 800–1200        | 🟡 Yellow  | Moderate       |
| 1200–2000       | 🔴 Red     | Poor — ventilate |
| ≥ 2000          | 🔴 Flashing| Critical — act now |
| Warmup          | 🔵 Blue    | Sensor stabilizing |
| Error           | 🟣 Purple  | Sensor fault   |

- **WiFi Manager** — connects to saved network or falls back to AP mode (`ESP32_CO2_Config` / `12345678`) for first-time setup
- **Manual Sensor Calibration** — set baseline (400–5000 ppm) via web UI or Blynk
- **NTP Time Sync** — accurate timestamps for trend data
- **Configuration Persistence** — WiFi and Blynk settings stored in LittleFS flash memory

## 🧰 Hardware Requirements

| Component          | Details                           |
|--------------------|-----------------------------------|
| Microcontroller    | ESP32 Dev Module (ESP-WROOM-32)   |
| CO₂ Sensor         | ASAIR ACD10 or ACD1200 (I²C)      |
| Indicator LED      | Common-anode RGB LED (optional)   |
| Power              | 5V USB or external 3.3V supply    |

### Pin Connections

| Sensor / LED | ESP32 Pin |
|--------------|-----------|
| ACD10 SDA    | GPIO 21   |
| ACD10 SCL    | GPIO 22   |
| LED Red      | GPIO 16   |
| LED Green    | GPIO 17   |
| LED Blue     | GPIO 18   |

- I²C address: `0x2A`
- RGB LED is **common anode** — PWM at 5 kHz, 8-bit resolution, **LOW = ON**

## 🚀 Getting Started

### Prerequisites

- [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- Python 3.x

### Build

```bash
pio run
```

### Upload to Device

```bash
pio run --target upload
```

### Upload Filesystem (LittleFS)

The Blynk credentials file (`data/blynk.txt`) must be written to the flash filesystem:

```bash
pio run --target uploadfs
```

**Note:** The `data/blynk.txt` file is git-ignored for security. Create it with the following format:

```
#define BLYNK_TEMPLATE_ID "YourTemplateID"
#define BLYNK_TEMPLATE_NAME "CO2"
#define BLYNK_AUTH_TOKEN "YourAuthToken"
```

### Serial Monitor

```bash
pio device monitor
```

Baud rate: **115200**

## 🌐 Web Interface

After the device connects to WiFi, open the IP address shown in the serial monitor in any browser:

- **Dashboard** — real-time CO₂ and temperature readouts with a trend chart
- **Settings** — WiFi configuration, sensor calibration, device information
- **Blynk Status** — Blynk cloud connection status

The web UI is a single-page application built with vanilla HTML/CSS/JS (no frameworks) and compiled directly into the firmware.

## 📱 Blynk App Setup

1. Create a new Blynk template named "CO2"
2. Add the following virtual pins (V0–V5):
   - **V0** — CO₂ value (integer, read-only)
   - **V1** — Calibration trigger (integer, write: 400–5000)
   - **V2** — Sensor status (string, read-only)
   - **V3** — Temperature (float, read-only)
   - **V4** — RGB LED brightness (integer, 0–255, write)
   - **V5** — Firmware version (string, read-only)
3. Copy the auth token into `data/blynk.txt`

## ⚙️ Configuration

### Compile-time (`src/main.cpp`)

| Constant                | Default   | Description                    |
|-------------------------|-----------|--------------------------------|
| `FIRMWARE_VERSION`      | `2.1.0`   | Firmware version string        |
| `TIMEZONE_OFFSET_SEC`   | `18000`   | UTC offset in seconds (UTC+5)  |
| `CO2_READ_INTERVAL_MS`  | `5000`    | Sensor read interval (ms)      |
| `WIFI_TIMEOUT_MS`       | `15000`   | WiFi connection timeout (ms)   |
| `MAX_TREND_POINTS`      | `120`     | Trend chart data points        |

### Runtime (via web UI)

WiFi settings are stored in LittleFS as `/config.json` and can be updated from the web interface without re-flashing.

## 📁 Project Structure

```
├── src/
│   ├── main.cpp          # Firmware source (~1024 lines)
│   └── webpage.h         # Embedded web UI HTML/CSS/JS (~1142 lines)
├── data/
│   └── blynk.txt         # Blynk credentials (gitignored)
├── platformio.ini        # PlatformIO build configuration
├── .gitignore
└── README.md
```

## 👨‍💻 Development

### VS Code

The `.vscode/` directory includes recommended extensions and launch configurations for PlatformIO debugging.

### Adding Libraries

Edit `platformio.ini` and add dependencies to the `lib_deps` list, then run:

```bash
pio pkg install
```

## 📦 Dependencies

| Library                                                          | Version | Purpose                    |
|------------------------------------------------------------------|---------|----------------------------|
| [blynkkk/Blynk](https://github.com/blynkkk/blynk-library)       | 1.3.2   | IoT cloud platform         |
| [RobTillaart/ACD10](https://github.com/RobTillaart/ACD10)        | 0.2.3   | ACD10/ACD1200 CO₂ sensor   |
| [bblanchon/ArduinoJson](https://github.com/bblanchon/ArduinoJson)| 7.3.1   | JSON parsing               |

Built on the [Arduino ESP32](https://github.com/espressif/arduino-esp32) core (ESP-IDF v4.4.7).

## 📄 License

Distributed under the **MIT License**. See `LICENSE` for more information.

## 🤝 Contributing

Contributions are welcome! Please open an issue or pull request for any improvements or bug fixes.
