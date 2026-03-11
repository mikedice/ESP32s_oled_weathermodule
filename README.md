# ESP32 OLED Weather Module

An Arduino project for the **Arduino Nano ESP32** that displays current weather conditions, temperature, sunrise/sunset times, and the current date/time on a 128x64 OLED display.

## Features

- Fetches live weather data from [wttr.in](https://wttr.in) via HTTPS
- Displays weather condition and temperature
- Alternates between weather page and sunrise/sunset page
- Shows current date and time (NTP-synced, US Pacific time)
- Wi-Fi connection status indicator
- Weather data refreshes every 10 minutes
- Weather fetching runs on a separate CPU core (Core 0) to keep the display responsive
- Serial CLI for configuring Wi-Fi and zip code; settings persist in flash (NVS)

## Hardware

- **Board**: Arduino Nano ESP32
- **Display**: 128x64 SSD1306 OLED (I2C, address `0x3C`)
- **Connection**: I2C (SDA/SCL default pins)

## Dependencies

Managed via PlatformIO:

- `adafruit/Adafruit SSD1306 @ ^2.5.7`
- `adafruit/Adafruit GFX Library @ ^1.11.9`

## Build & Upload

This project uses [PlatformIO](https://platformio.org/).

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

## Configuration

On first boot, use the serial monitor (115200 baud) to configure the device via the CLI:

1. **Scan & connect to Wi-Fi** — select your network and enter the password
2. **Set zip code** — used to fetch local weather from wttr.in

Settings are saved to flash and restored automatically on subsequent boots.

## Project Structure

```
ESP32s_oled_weathermodule/
  platformio.ini       # PlatformIO build configuration
  src/
    main.cpp           # Main sketch: display loop, weather fetching, NTP
    SerialCLI.h/.cpp   # Serial command-line interface for Wi-Fi/zip setup
    Settings.h/.cpp    # NVS-backed persistent settings (Wi-Fi, zip code)
```

## License

MIT — see [LICENSE](LICENSE).
