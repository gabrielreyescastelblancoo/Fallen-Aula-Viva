#include <Arduino.h>
#include "AulaViva.h"
#include "SensorManager.h"
#include "ConnectivityManager.h"

const unsigned long UPDATE_INTERVAL = 5000;

unsigned long lastUpdate = 0;
extern EnvironmentalData readings;

void setup() {
    Serial.begin(115200);

    Serial.println("AulaViva serial test:");
    Serial.println("12.5");

    initializeSystem();
}

void loop() {
    unsigned long currentTime = millis();
    updatePmsReadings(readings);
    updateConnectivityManager();
    handleCommunicationServer();

    if (currentTime - lastUpdate >= UPDATE_INTERVAL) {
        lastUpdate = currentTime;

        readEnvironmentalSensors();
        processEnvironmentalData();
        displaySystemStatus();
    }
}