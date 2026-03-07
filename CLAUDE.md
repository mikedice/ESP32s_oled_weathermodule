# Project: esp32s-oled-test

## Overview
A PlatformIO Arduino project targeting the Arduino Nano ESP32. The project name suggests it is intended for testing an OLED display with the ESP32S chip. Currently the code is a minimal scaffold (serial heartbeat), likely to be expanded with OLED functionality.

## Hardware
- **Board**: Arduino Nano ESP32 (`arduino_nano_esp32`)
- **Platform**: Espressif ESP32 (`espressif32`)
- **Framework**: Arduino
- **Serial baud rate**: 115200

## Project Structure
```
esp32s-oled-test/
  platformio.ini   # PlatformIO build/upload configuration
  src/
    main.cpp       # Main Arduino sketch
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

Upload protocol is `esptool`.

## Current Code Behavior
`src/main.cpp` initializes serial at 115200, waits up to 2 seconds for a PC to connect, then prints a "seconds have passed" counter every second via `Serial.println`.

## Library Dependencies
`lib_deps` in `platformio.ini` is currently empty. OLED libraries (e.g., Adafruit SSD1306, U8g2) will need to be added here when OLED development begins.
