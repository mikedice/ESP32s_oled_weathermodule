#include "SerialCLI.h"
#include <WiFi.h>

SerialCLI::SerialCLI(Adafruit_SSD1306& display, Settings& settings)
    : _display(display), _settings(settings),
      _state(State::MENU), _apCount(0), _pendingOpen(false) {}

void SerialCLI::begin() {
    printMenu();
}

void SerialCLI::poll() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\r') continue;
        if (c == '\b' || c == 127) {  // backspace
            if (_inputBuffer.length() > 0) {
                _inputBuffer.remove(_inputBuffer.length() - 1);
                Serial.print("\b \b");
            }
            continue;
        }
        Serial.print(c);  // echo
        if (c == '\n') {
            _inputBuffer.trim();
            handleLine(_inputBuffer);
            _inputBuffer = "";
        } else {
            _inputBuffer += c;
        }
    }
}

void SerialCLI::handleLine(const String& line) {
    switch (_state) {
        case State::MENU:              handleMenuChoice(line); break;
        case State::SELECTING_AP:      handleAPChoice(line);   break;
        case State::ENTERING_PASSWORD: handlePassword(line);   break;
        case State::ENTERING_ZIP:      handleZip(line);        break;
    }
}

void SerialCLI::printMenu() {
    Serial.println();
    Serial.println("=== Menu ===");
    Serial.println("[1] Configure Wi-Fi");
    Serial.println("[2] Wi-Fi status");
    Serial.println("[3] Set weather zip code");
    Serial.print("> ");
}

void SerialCLI::handleMenuChoice(const String& line) {
    if (line == "1") {
        doScan();
    } else if (line == "2") {
        printWifiStatus();
        printMenu();
    } else if (line == "3") {
        String cur = _settings.hasZipCode() ? _settings.getZipCode() : "(none)";
        Serial.printf("Current zip: %s\nEnter new zip code: ", cur.c_str());
        _state = State::ENTERING_ZIP;
    } else {
        Serial.println("Unknown option.");
        printMenu();
    }
}

void SerialCLI::doScan() {
    Serial.println("Scanning for networks...");
    oledMessage("Scanning...");

    WiFi.mode(WIFI_STA);
    int n = WiFi.scanNetworks();
    _apCount = min(n, MAX_APS);

    if (_apCount == 0) {
        Serial.println("No networks found.");
        oledMessage("No networks", "found");
        delay(2000);
        printMenu();
        return;
    }

    Serial.println();
    for (int i = 0; i < _apCount; i++) {
        _apSSID[i] = WiFi.SSID(i);
        _apOpen[i] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
        Serial.printf("[%d] %s %s\n", i + 1,
                      _apSSID[i].c_str(),
                      _apOpen[i] ? "(open)" : "(secured)");
    }
    Serial.println("[0] Cancel");
    Serial.print("> ");
    _state = State::SELECTING_AP;
}

void SerialCLI::handleAPChoice(const String& line) {
    int choice = line.toInt();

    if (choice == 0) {
        _state = State::MENU;
        printMenu();
        return;
    }
    if (choice < 1 || choice > _apCount) {
        Serial.println("Invalid choice.");
        Serial.print("> ");
        return;
    }

    _pendingSSID = _apSSID[choice - 1];
    _pendingOpen = _apOpen[choice - 1];

    if (_pendingOpen) {
        if (connectWifi(_pendingSSID, "")) {
            _settings.setWifi(_pendingSSID, "");
            Serial.println("Connected and saved.");
        } else {
            Serial.println("Connection failed.");
        }
        _state = State::MENU;
        printMenu();
    } else {
        Serial.printf("Password for '%s': ", _pendingSSID.c_str());
        _state = State::ENTERING_PASSWORD;
    }
}

void SerialCLI::handlePassword(const String& line) {
    if (connectWifi(_pendingSSID, line)) {
        _settings.setWifi(_pendingSSID, line);
        Serial.println("Connected and saved.");
    } else {
        Serial.println("Connection failed.");
    }
    _state = State::MENU;
    printMenu();
}

bool SerialCLI::connectWifi(const String& ssid, const String& password) {
    Serial.printf("Connecting to '%s'...\n", ssid.c_str());
    oledMessage("Connecting...", ssid.substring(0, 14));

    WiFi.disconnect(true);
    delay(100);

    if (password.length() > 0) {
        WiFi.begin(ssid.c_str(), password.c_str());
    } else {
        WiFi.begin(ssid.c_str());
    }

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
        delay(200);
        Serial.print(".");
    }
    Serial.println();

    bool connected = (WiFi.status() == WL_CONNECTED);
    if (connected) {
        Serial.printf("Connected! IP: %s\n", WiFi.localIP().toString().c_str());
        oledMessage("Connected!", WiFi.localIP().toString());
    } else {
        oledMessage("Failed!", "");
    }
    delay(2000);
    return connected;
}

void SerialCLI::handleZip(const String& line) {
    if (line.length() == 0) {
        Serial.println("Cancelled.");
    } else {
        _settings.setZipCode(line);
        Serial.printf("Zip code saved: %s\n", line.c_str());
    }
    _state = State::MENU;
    printMenu();
}

void SerialCLI::printWifiStatus() {
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("Connected to: %s\n", WiFi.SSID().c_str());
        Serial.printf("IP address:  %s\n", WiFi.localIP().toString().c_str());
        Serial.printf("Signal:      %d dBm\n", WiFi.RSSI());
    } else {
        Serial.println("Not connected.");
        if (_settings.hasWifiConfig()) {
            Serial.printf("Saved SSID: %s\n", _settings.getSSID().c_str());
        }
    }
}

void SerialCLI::oledMessage(const String& line1, const String& line2) {
    _display.clearDisplay();
    _display.setTextSize(1);
    _display.setTextColor(SSD1306_WHITE);
    _display.setCursor(0, 4);
    _display.println(line1);
    if (line2.length() > 0) {
        _display.setCursor(0, 18);
        _display.println(line2);
    }
    _display.display();
}
