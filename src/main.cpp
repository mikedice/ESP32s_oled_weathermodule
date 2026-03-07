#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Settings.h"
#include "SerialCLI.h"

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 32
#define OLED_RESET    -1
#define OLED_I2C_ADDR 0x3C
#define BALL_RADIUS   4

// Wi-Fi icon position (8x8 area, lower-right corner)
#define ICON_CX 123
#define ICON_CY 27

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Settings settings;
SerialCLI serialCLI(display, settings);

float bx, by;
float dx = 2.3f;
float dy = 1.7f;

void waitForSerial(uint16_t timeout = 2000);
void drawWifiIcon();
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

    bx = SCREEN_WIDTH / 2;
    by = SCREEN_HEIGHT / 2;

    serialCLI.begin();
}

void loop() {
    serialCLI.poll();

    // Move ball
    bx += dx;
    by += dy;

    // Bounce off walls
    if (bx - BALL_RADIUS <= 0)             { bx = BALL_RADIUS;                 dx = -dx; }
    if (bx + BALL_RADIUS >= SCREEN_WIDTH)  { bx = SCREEN_WIDTH  - BALL_RADIUS; dx = -dx; }
    if (by - BALL_RADIUS <= 0)             { by = BALL_RADIUS;                 dy = -dy; }
    if (by + BALL_RADIUS >= SCREEN_HEIGHT) { by = SCREEN_HEIGHT - BALL_RADIUS; dy = -dy; }

    display.clearDisplay();
    display.fillCircle((int)bx, (int)by, BALL_RADIUS, SSD1306_WHITE);
    drawWifiIcon();
    display.display();

    delay(20);  // ~50 fps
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

void oledMsg(const String& line1, const String& line2) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 4);
    display.println(line1);
    if (line2.length() > 0) {
        display.setCursor(0, 18);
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
