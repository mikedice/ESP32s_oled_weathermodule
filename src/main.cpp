#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Settings.h"
#include "SerialCLI.h"

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define OLED_I2C_ADDR 0x3C

// Wi-Fi icon (bottom-right, shares row with datetime)
#define ICON_CX 124
#define ICON_CY  60

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Settings settings;
SerialCLI serialCLI(display, settings);

bool ntpStarted = false;
String weatherText = "";
String tempText    = "";
String sunriseText = "";
String sunsetText  = "";
unsigned long lastWeatherFetch = 0;
unsigned long lastPageSwitch = 0;
bool showSunPage = false;
const unsigned long WEATHER_INTERVAL = 10UL * 60UL * 1000UL;
const unsigned long PAGE_INTERVAL    =  4UL * 1000UL;

// Dual-core weather fetching
SemaphoreHandle_t fetchTrigger;
volatile bool isFetching = false;

void waitForSerial(uint16_t timeout = 2000);
void fetchWeather();
void weatherTaskFunc(void* param);
void drawWeather();
void drawSunInfo();
void drawSpinner();
void drawWifiIcon();
void drawDateTime();
void oledMsg(const String& line1, const String& line2 = "");

void setup() {
    Serial.begin(115200);
    waitForSerial();

    Wire.begin();

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
        Serial.println("SSD1306 init failed");
        while (true);
    }

    settings.begin();

    // Auto-connect if saved credentials exist
    if (settings.hasWifiConfig()) {
        oledMsg("Connecting...", settings.getSSID().substring(0, 14));
        Serial.printf("Auto-connecting to '%s'...\n", settings.getSSID().c_str());

        WiFi.mode(WIFI_STA);
        WiFi.begin(settings.getSSID().c_str(), settings.getPassword().c_str());

        unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
            delay(200);
            Serial.print(".");
        }
        Serial.println();

        if (WiFi.status() == WL_CONNECTED) {
            Serial.printf("Connected! IP: %s\n", WiFi.localIP().toString().c_str());
            oledMsg("Connected!", WiFi.localIP().toString());
        } else {
            Serial.println("Auto-connect failed.");
            oledMsg("WiFi failed", "Use CLI to retry");
        }
        delay(2000);
    }

    serialCLI.begin();

    fetchTrigger = xSemaphoreCreateBinary();
    xTaskCreatePinnedToCore(weatherTaskFunc, "weatherTask", 8192, nullptr, 1, nullptr, 0);
}

void loop() {
    serialCLI.poll();

    if (WiFi.status() == WL_CONNECTED) {
        if (!ntpStarted) {
            configTime(0, 0, "pool.ntp.org");
            setenv("TZ", "PST8PDT,M3.2.0,M11.1.0", 1);
            tzset();
            ntpStarted = true;
        }
        if (!isFetching && (weatherText.isEmpty() || millis() - lastWeatherFetch > WEATHER_INTERVAL || settings.isWeatherDirty())) {
            settings.clearWeatherDirty();
            lastWeatherFetch = millis();
            xSemaphoreGive(fetchTrigger);
        }
    }

    if (millis() - lastPageSwitch > PAGE_INTERVAL) {
        showSunPage = !showSunPage;
        lastPageSwitch = millis();
    }

    display.clearDisplay();
    if (isFetching) {
        drawSpinner();
    } else if (showSunPage) {
        drawSunInfo();
    } else {
        drawWeather();
    }
    drawWifiIcon();
    drawDateTime();
    display.display();

    delay(250);
}

void drawWifiIcon() {
    if (WiFi.status() == WL_CONNECTED) {
        // Filled dot = connected
        display.fillCircle(ICON_CX, ICON_CY, 3, SSD1306_WHITE);
    } else {
        // X = not connected
        display.drawLine(ICON_CX - 3, ICON_CY - 3, ICON_CX + 3, ICON_CY + 3, SSD1306_WHITE);
        display.drawLine(ICON_CX + 3, ICON_CY - 3, ICON_CX - 3, ICON_CY + 3, SSD1306_WHITE);
    }
}

void fetchWeather() {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    String location = settings.hasZipCode() ? settings.getZipCode() : "";
    http.begin(client, "https://wttr.in/" + location + "?format=%C|%t|%S|%s&u");
    http.setTimeout(8000);
    int code = http.GET();
    if (code == 200) {
        String response = http.getString();
        response.trim();
        // Parse 4 pipe-separated fields: condition|temp|sunrise|sunset
        int s1 = response.indexOf('|');
        int s2 = response.indexOf('|', s1 + 1);
        int s3 = response.lastIndexOf('|');
        if (s1 > 0 && s2 > s1 && s3 > s2) {
            weatherText = response.substring(0, s1);
            tempText    = response.substring(s1 + 1, s2);
            sunriseText = response.substring(s2 + 1, s3);
            sunsetText  = response.substring(s3 + 1);
            weatherText.trim();  tempText.trim();
            sunriseText.trim();  sunsetText.trim();
            weatherText.replace("\xc2\xb0", "");
            tempText.replace("\xc2\xb0", "");
            if (weatherText.length() > 21) weatherText = weatherText.substring(0, 21);
        }
    }
    http.end();
}

void weatherTaskFunc(void* param) {
    for (;;) {
        xSemaphoreTake(fetchTrigger, portMAX_DELAY);
        isFetching = true;
        fetchWeather();
        isFetching = false;
    }
}

void drawSpinner() {
    static const char* frames[] = { "   ", ".  ", ".. ", "..." };
    int frame = (millis() / 300) % 4;
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 20);
    display.print("Fetching weather");
    display.setCursor(0, 36);
    display.print(frames[frame]);
}

void drawWeather() {
    if (weatherText.length() == 0) return;
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 4);
    display.print(weatherText);
    display.setTextSize(2);
    display.setCursor(0, 20);
    display.print(tempText);
}

void drawSunInfo() {
    if (sunriseText.length() == 0 && sunsetText.length() == 0) return;
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 12);
    display.print("Sunrise: " + sunriseText);
    display.setCursor(0, 30);
    display.print("Sunset:  " + sunsetText);
}

void drawDateTime() {
    if (!ntpStarted) return;
    time_t now = time(nullptr);
    if (now < 1000000000) return;  // not yet synced
    struct tm *timeinfo = localtime(&now);
    char buf[20];
    strftime(buf, sizeof(buf), "%m/%d/%Y %H:%M:%S", timeinfo);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 56);
    display.print(buf);
}

void oledMsg(const String& line1, const String& line2) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 20);
    display.println(line1);
    if (line2.length() > 0) {
        display.setCursor(0, 36);
        display.println(line2);
    }
    display.display();
}

void waitForSerial(uint16_t timeout) {
    unsigned long start = millis();
    while (!Serial && (millis() - start < timeout)) {
        ;
    }
}
