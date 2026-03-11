# Project: ESP32s OLED Weather Module

## Overview
A PlatformIO Arduino project targeting the Arduino Nano ESP32. Displays live weather conditions, temperature, sunrise/sunset times, and the current date/time on a 128x64 OLED screen. Weather data is fetched from wttr.in over WiFi. WiFi credentials and zip code are configured via a serial CLI and persisted in NVS (Non-Volatile Storage).

## Hardware
- **Board**: Arduino Nano ESP32 (`arduino_nano_esp32`)
- **Platform**: Espressif ESP32 (`espressif32`)
- **Framework**: Arduino
- **Display**: 128x64 SSD1306 OLED via I2C (address `0x3C`)
- **Serial baud rate**: 115200

## Project Structure
```
ESP32s_oled_weathermodule/
  platformio.ini       # PlatformIO build/upload configuration
  src/
    main.cpp           # Main sketch: display loop, WiFi, NTP, weather fetching
    Settings.h/.cpp    # Persistent settings (WiFi credentials, zip code) via Preferences
    SerialCLI.h/.cpp   # Interactive serial menu for WiFi setup and zip code config
```

## Build & Upload
This project uses [PlatformIO](https://platformio.org/). Common commands:

```bash
# Build
pio run

# Upload to board
pio run --target upload

# Open serial monitor
pio device monitor --baud 115200

# Build + upload + monitor
pio run --target upload && pio device monitor --baud 115200
```

Upload protocol is `esptool`. Upload port is set to `/dev/cu.usbmodem*`.

## Runtime Behavior

### Display
- Alternates every 4 seconds between two pages:
  - **Weather page**: condition string + large temperature
  - **Sun page**: sunrise and sunset times
- Bottom bar always shows: date/time (NTP-synced) + WiFi status icon (filled dot = connected, X = disconnected)
- While fetching weather, shows an animated spinner

### Weather Fetching
- Fetches from `wttr.in/<zip>?format=%C|%t|%S|%s` every 10 minutes
- Runs on **core 0** via FreeRTOS task (`weatherTaskFunc`), triggered by a binary semaphore
- Main loop runs on **core 1**
- Also re-fetches immediately when zip code is changed via CLI

### NTP / Time
- NTP configured on first WiFi connection (`pool.ntp.org`)
- Timezone hardcoded to `PST8PDT,M3.2.0,M11.1.0` (US Pacific)

### Serial CLI (115200 baud)
Connect via serial monitor to access the menu:
- **[1] Configure Wi-Fi** — scans networks, select by number, enter password
- **[2] Wi-Fi status** — shows SSID, IP, signal strength
- **[3] Set weather zip code** — sets location for weather lookups

Credentials and zip code are saved to NVS and restored on boot.

## Library Dependencies
```
adafruit/Adafruit SSD1306@^2.5.7
adafruit/Adafruit GFX Library@^1.11.9
```
