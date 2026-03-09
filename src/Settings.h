#pragma once
#include <Arduino.h>
#include <Preferences.h>

class Settings {
public:
    void begin();
    bool hasWifiConfig();
    String getSSID();
    String getPassword();
    void setWifi(const String& ssid, const String& password);
    void clearWifi();
    bool hasZipCode();
    String getZipCode();
    void setZipCode(const String& zip);
    bool isWeatherDirty();
    void clearWeatherDirty();

private:
    Preferences _prefs;
    bool _weatherDirty = false;
};
