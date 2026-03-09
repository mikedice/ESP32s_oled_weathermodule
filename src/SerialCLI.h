#pragma once
#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "Settings.h"

static const int MAX_APS = 10;

class SerialCLI {
public:
    SerialCLI(Adafruit_SSD1306& display, Settings& settings);
    void begin();
    void poll();

private:
    enum class State { MENU, SELECTING_AP, ENTERING_PASSWORD, ENTERING_ZIP };

    Adafruit_SSD1306& _display;
    Settings&         _settings;
    State             _state;
    String            _inputBuffer;

    String _apSSID[MAX_APS];
    bool   _apOpen[MAX_APS];
    int    _apCount;

    String _pendingSSID;
    bool   _pendingOpen;

    void printMenu();
    void handleLine(const String& line);
    void handleMenuChoice(const String& line);
    void doScan();
    void handleAPChoice(const String& line);
    void handlePassword(const String& line);
    void handleZip(const String& line);
    void printWifiStatus();
    bool connectWifi(const String& ssid, const String& password);
    void oledMessage(const String& line1, const String& line2 = "");
};
