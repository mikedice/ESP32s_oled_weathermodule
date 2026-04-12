# Copilot Instructions: ESP32s OLED Weather Module

## Build, Upload, and Monitor

This is a **PlatformIO Arduino project** targeting the Arduino Nano ESP32. All commands use the `pio` CLI:

```bash
# Build the project
pio run

# Upload to the board
pio run --target upload

# Open serial monitor (115200 baud)
pio device monitor --baud 115200

# Build + upload + monitor in one command
pio run --target upload && pio device monitor --baud 115200
```

**Upload configuration:**
- Protocol: `esptool`
- Port: `/dev/cu.usbmodem*` (macOS)
- Monitor baud rate: 115200

**No formal test suite exists** - testing is done via serial monitor interaction and observing the OLED display.

## Architecture Overview

### Multi-Core Design
The project uses **FreeRTOS dual-core execution** to keep the display responsive:
- **Core 0**: Weather fetching task (`weatherTaskFunc`) - runs HTTP requests to wttr.in
- **Core 1**: Main loop - handles display updates, serial CLI polling, and NTP

Communication between cores uses a binary semaphore (`fetchTrigger`) to signal when weather should be fetched.

### Component Responsibilities

**`main.cpp`** - Orchestrates the entire application:
- Display rendering (alternating weather/sun pages every 4 seconds)
- WiFi connection management and NTP time sync
- Spawns the weather fetch task on Core 0
- Polls the SerialCLI for user commands
- Draws WiFi status icon and date/time on every frame

**`Settings.h/.cpp`** - Persistent storage layer:
- Wraps ESP32's `Preferences` library (NVS - Non-Volatile Storage)
- Stores WiFi SSID/password and weather zip code
- Provides `isWeatherDirty()` flag to trigger immediate re-fetch when zip code changes

**`SerialCLI.h/.cpp`** - Interactive configuration interface:
- State machine with 4 states: MENU, SELECTING_AP, ENTERING_PASSWORD, ENTERING_ZIP
- Handles WiFi scanning, network selection, and password entry
- Stores settings via the Settings class
- Uses the OLED display for visual feedback during configuration

### Data Flow: Weather Fetching

1. Every 10 minutes (or when zip code changes), main loop signals `fetchTrigger` semaphore
2. `weatherTaskFunc` (Core 0) wakes up and makes HTTPS GET to `wttr.in/<zip>?format=%C|%t|%S|%s`
3. Response is pipe-delimited: condition | temperature | sunrise | sunset
4. Core 0 updates global strings (`weatherText`, `tempText`, `sunriseText`, `sunsetText`)
5. Main loop (Core 1) reads these strings to render the display

### Display Pages

The OLED alternates between two full-screen pages:
- **Weather Page**: Large temperature + condition string
- **Sun Page**: Sunrise and sunset times

Both pages share a **bottom status bar**:
- Left side: Current date and time (NTP-synced, US Pacific timezone)
- Right side: WiFi icon (filled dot = connected, X = disconnected)

While fetching weather, an **animated spinner** is shown.

## Key Conventions

### Hardcoded Constants
- **Timezone**: `PST8PDT,M3.2.0,M11.1.0` (US Pacific) - hardcoded in `main.cpp:100`
- **NTP server**: `pool.ntp.org`
- **Weather API**: `wttr.in` with custom format string
- **OLED I2C address**: `0x3C`
- **Page switch interval**: 4 seconds
- **Weather refresh interval**: 10 minutes

### FreeRTOS Task Creation
When spawning tasks, always use `xTaskCreatePinnedToCore()` with explicit core affinity:
```cpp
xTaskCreatePinnedToCore(weatherTaskFunc, "weatherTask", 8192, nullptr, 1, nullptr, 0);
//                                                                               ^ Core 0
```

### Display Helper Pattern
Use `oledMsg(line1, line2)` for simple two-line messages during setup/status changes. For complex rendering, clear the display and use Adafruit GFX drawing primitives.

### Settings "Dirty Flag" Pattern
When the zip code changes via CLI, `Settings::setZipCode()` sets an internal `_weatherDirty` flag. Main loop checks `settings.isWeatherDirty()` to trigger an immediate weather fetch (bypassing the 10-minute timer).

### Serial CLI State Machine
The CLI uses an enum-based state machine. Always return to `State::MENU` after completing an operation (successful WiFi connect, zip code set, etc.). Each state expects specific input format.

### WiFi Connection Flow
1. Check `settings.hasWifiConfig()` - if true, auto-connect on boot
2. If connection fails or no saved credentials, user must configure via serial CLI
3. NTP is started **only after** first successful WiFi connection (`ntpStarted` flag)

## Hardware-Specific Details

**Board**: Arduino Nano ESP32 (dual-core ESP32-S3)
- Display on default I2C pins (Wire.begin() uses defaults)
- No explicit pin configuration needed for I2C
- Serial available immediately on USB (no need to wait for Serial on ESP32)

**Upload troubleshooting**: If upload fails, hold the BOOT button on the Nano ESP32 while connecting USB.
