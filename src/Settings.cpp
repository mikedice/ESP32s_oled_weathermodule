#include "Settings.h"

void Settings::begin() {
    _prefs.begin("app", false);
}

bool Settings::hasWifiConfig() {
    return _prefs.getString("ssid", "").length() > 0;
}

String Settings::getSSID() {
    return _prefs.getString("ssid", "");
}

String Settings::getPassword() {
    return _prefs.getString("pass", "");
}

void Settings::setWifi(const String& ssid, const String& password) {
    _prefs.putString("ssid", ssid);
    _prefs.putString("pass", password);
}

void Settings::clearWifi() {
    _prefs.remove("ssid");
    _prefs.remove("pass");
}

bool Settings::hasZipCode() {
    return _prefs.getString("zip", "").length() > 0;
}

String Settings::getZipCode() {
    return _prefs.getString("zip", "");
}

void Settings::setZipCode(const String& zip) {
    _prefs.putString("zip", zip);
    _weatherDirty = true;
}

bool Settings::isWeatherDirty() {
    return _weatherDirty;
}

void Settings::clearWeatherDirty() {
    _weatherDirty = false;
}
