#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "DisplayManager.h"

bool displayInitialized = false;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);

static const char* alertLevelName(AlertLevel level) {
    switch (level) {
        case ALERT_NO_DATA: return "NO DATA";
        case ALERT_PARTIAL_DATA: return "PARTIAL";
        case ALERT_NORMAL: return "NORMAL";
        case ALERT_WARNING: return "WARN";
        default: return "UNKNOWN";
    }
}

void initializeDisplayManager() {
    Serial.println("Initializing display manager...");

    displayInitialized =
        oled.begin(SSD1306_SWITCHCAPVCC, 0x3C) ||
        oled.begin(SSD1306_SWITCHCAPVCC, 0x3D);

    if (!displayInitialized) {
        Serial.println("OLED: not detected (128x64 I2C candidates 0x3C/0x3D)");
        return;
    }

    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(0, 0);
    oled.println("AULAVIVA");
    oled.println("OLED initializing");
    oled.display();
    Serial.println("OLED: initialized");
}

void updateDisplay(
    const EnvironmentalData& data,
    const EnvironmentalStatus& status,
    const EnvironmentalAlert& alert
) {
    if (!displayInitialized) {
        Serial.println("Display manager is not initialized.");
        return;
    }

    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(0, 0);
    oled.println("AULAVIVA");

    oled.setCursor(0, 10);
    oled.print("CO2 ");
    if (data.co2Valid) oled.print((int)data.co2);
    else oled.print("--");
    oled.println(" ppm");

    oled.setCursor(0, 20);
    oled.print("TEMP ");
    if (data.temperatureValid) oled.print(data.temperature, 1);
    else oled.print("--.-");
    oled.println(" C");

    oled.setCursor(64, 20);
    oled.print("RH ");
    if (data.humidityValid) oled.print((int)data.humidity);
    else oled.print("--");
    oled.println("%");

    oled.setCursor(0, 30);
    oled.print("PRESS ");
    if (data.pressureValid) oled.print(data.pressure, 0);
    else oled.print("----");
    oled.println(" hPa");

    oled.setCursor(0, 40);
    oled.print("PM1 ");
    if (data.pm1Valid) oled.print((int)data.pm1);
    else oled.print("--");
    oled.print("  PM25 ");
    if (data.pm25Valid) oled.print((int)data.pm25);
    else oled.print("--");

    oled.setCursor(0, 50);
    oled.print("PM10 ");
    if (data.pm10Valid) oled.print((int)data.pm10);
    else oled.print("--");
    oled.print(" ");
    oled.print(alertLevelName(alert.level));
    oled.display();

    char temperatureText[8];
    char humidityText[8];

    if (data.temperatureValid && status.temperatureValid) {
        snprintf(
            temperatureText,
            sizeof(temperatureText),
            "%.1f",
            data.temperature
        );
    } else {
        snprintf(temperatureText, sizeof(temperatureText), "--.-");
    }

    if (data.humidityValid && status.humidityValid) {
        snprintf(
            humidityText,
            sizeof(humidityText),
            "%.0f",
            data.humidity
        );
    } else {
        snprintf(humidityText, sizeof(humidityText), "--");
    }

    char line1[17];
    char line2[17];

    snprintf(
        line1,
        sizeof(line1),
        "T:%s H:%s",
        temperatureText,
        humidityText
    );

    const char* alertLabel = "UNKNOWN";

    switch (alert.level) {
        case ALERT_NO_DATA:
            alertLabel = "NO DATA";
            break;

        case ALERT_PARTIAL_DATA:
            alertLabel = "PARTIAL";
            break;

        case ALERT_NORMAL:
            alertLabel = "NORMAL";
            break;

        case ALERT_WARNING:
            alertLabel = "WARNING";
            break;

        default:
            alertLabel = "UNKNOWN";
            break;
    }

    snprintf(
        line2,
        sizeof(line2),
        "%s %d/%d",
        alertLabel,
        alert.availableSensors,
        alert.totalSensors
    );

    Serial.println();
    Serial.println("===== DISPLAY PREVIEW =====");
    Serial.println(line1);
    Serial.println(line2);
    Serial.println("===========================");
}

bool isDisplayInitialized() {
    return displayInitialized;
}
