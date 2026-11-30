#include <Arduino.h>
#include "AulaViva.h"
#include "SensorManager.h"
#include "EnvironmentalAnalysis.h"
#include "EnvironmentalAlerts.h"
#include "DisplayManager.h"
#include "ConnectivityManager.h"
#include "BLECommunication.h"
#include <ArduinoJson.h>
#include <WebServer.h>
#include <WiFi.h>

EnvironmentalData readings = {};
WebServer apiServer(80);

static const char* sensorStateName(SensorAvailability state) {
    switch (state) {
        case SensorAvailability::READY:
            return "ready";

        case SensorAvailability::INITIALIZING:
            return "initializing";

        case SensorAvailability::STOPPED:
            return "stopped";

        case SensorAvailability::NO_VALID_DATA:
            return "no_valid_data";

        case SensorAvailability::NOT_INITIALIZED:
        default:
            return "not_initialized";
    }
}

static void buildEnvironmentalJson(JsonDocument& json) {
    json["timestamp_ms"] = readings.timestamp;

    JsonObject measurements = json["measurements"].to<JsonObject>();

    if (readings.co2Valid)
        measurements["co2"] = readings.co2;
    else
        measurements["co2"] = nullptr;

    if (readings.temperatureValid)
        measurements["temperature"] = readings.temperature;
    else
        measurements["temperature"] = nullptr;

    if (readings.humidityValid)
        measurements["humidity"] = readings.humidity;
    else
        measurements["humidity"] = nullptr;

    if (readings.pressureValid)
        measurements["pressure"] = readings.pressure;
    else
        measurements["pressure"] = nullptr;

    if (readings.pm1Valid)
        measurements["pm1"] = readings.pm1;
    else
        measurements["pm1"] = nullptr;

    if (readings.pm25Valid)
        measurements["pm25"] = readings.pm25;
    else
        measurements["pm25"] = nullptr;

    if (readings.pm10Valid)
        measurements["pm10"] = readings.pm10;
    else
        measurements["pm10"] = nullptr;

    JsonObject statusJson = json["sensor_status"].to<JsonObject>();

    statusJson["scd41"] = sensorStateName(readings.scd41State);
    statusJson["bme280"] = sensorStateName(readings.bme280State);
    statusJson["pms5003"] = sensorStateName(readings.pms5003State);

    statusJson["scd41_temperature"] =
        readings.scd41TemperatureValid ? "ready" : "unavailable";

    statusJson["scd41_humidity"] =
        readings.scd41HumidityValid ? "ready" : "unavailable";

    JsonObject age = json["measurement_age_ms"].to<JsonObject>();

    const unsigned long now = millis();

    age["co2"] = readings.co2Valid
        ? static_cast<long>(now - readings.co2Timestamp) : -1;

    age["temperature"] = readings.temperatureValid
        ? static_cast<long>(now - readings.temperatureTimestamp) : -1;

    age["humidity"] = readings.humidityValid
        ? static_cast<long>(now - readings.humidityTimestamp) : -1;

    age["pressure"] = readings.pressureValid
        ? static_cast<long>(now - readings.pressureTimestamp) : -1;

    age["pm1"] = readings.pm1Valid
        ? static_cast<long>(now - readings.pm1Timestamp) : -1;

    age["pm25"] = readings.pm25Valid
        ? static_cast<long>(now - readings.pm25Timestamp) : -1;

    age["pm10"] = readings.pm10Valid
        ? static_cast<long>(now - readings.pm10Timestamp) : -1;

    age["scd41_temperature"] = readings.scd41TemperatureValid
        ? static_cast<long>(now - readings.scd41TemperatureTimestamp) : -1;

    age["scd41_humidity"] = readings.scd41HumidityValid
        ? static_cast<long>(now - readings.scd41HumidityTimestamp) : -1;

    json["wifi_connected"] = (WiFi.status() == WL_CONNECTED);
}

void serializeEnvironmentalJson(Print& output) {
    JsonDocument json;

    buildEnvironmentalJson(json);

    serializeJson(json, output);
}

void initializeSystem() {
    Serial.begin(115200);

    Serial.println("Starting AulaViva initialization...");
    Serial.println("================================");
    Serial.println("       AULAVIVA SYSTEM");
    Serial.println("  ENVIRONMENTAL INTELLIGENCE");
    Serial.println("================================");

    Serial.println("Initializing system...");

    initializeSensorManager();
    initializeDisplayManager();
    initializeConnectivityManager();
    initializeBLECommunication();

    apiServer.on("/api/environment", HTTP_GET, []() {
        apiServer.sendHeader("Access-Control-Allow-Origin", "*");
        apiServer.sendHeader("Cache-Control", "no-store");

        JsonDocument json;
        buildEnvironmentalJson(json);

        String payload;
        serializeJson(json, payload);

        const bool hasValidReading =
            readings.co2Valid ||
            readings.temperatureValid ||
            readings.humidityValid ||
            readings.pressureValid ||
            readings.pm1Valid ||
            readings.pm25Valid ||
            readings.pm10Valid;

        apiServer.send(
            hasValidReading ? 200 : 503,
            "application/json",
            payload
        );
    });

    apiServer.onNotFound([]() {
        apiServer.sendHeader("Access-Control-Allow-Origin", "*");
        apiServer.send(
            404,
            "application/json",
            "{\"error\":\"not_found\"}"
        );
    });

    apiServer.begin();

    Serial.println("Preparing data processing...");
    Serial.println("Preparing communication modules...");
    Serial.println("System initialization complete.");
}

void readEnvironmentalSensors() {
    updateSensorReadings(readings);
}

void processEnvironmentalData() {
    Serial.println("Processing environmental data...");

    serializeEnvironmentalJson(Serial);
    Serial.println();

    char formattedValue[16];

    if (readings.temperatureValid) {
        snprintf(
            formattedValue,
            sizeof(formattedValue),
            "%.2f",
            readings.temperature
        );

        Serial.print("Temperature: ");
        Serial.println(formattedValue);
    } else {
        Serial.println("Temperature: DATA NOT AVAILABLE");
    }

    if (readings.gasLevelValid) {
        snprintf(
            formattedValue,
            sizeof(formattedValue),
            "%.2f",
            readings.gasLevel
        );

        Serial.print("Gas sensor signal: ");
        Serial.println(formattedValue);
    } else {
        Serial.println("Gas sensor: DATA NOT AVAILABLE");
    }

    EnvironmentalStatus status = analyzeEnvironmentalData(readings);

    Serial.println("Environmental analysis:");

    Serial.print("Temperature data: ");
    Serial.println(status.temperatureValid ? "VALID" : "UNAVAILABLE");

    Serial.print("Gas data: ");
    Serial.println(status.gasValid ? "VALID" : "UNAVAILABLE");

    Serial.print("Distance data: ");
    Serial.println(status.distanceValid ? "VALID" : "UNAVAILABLE");

    Serial.print("Abnormal conditions: ");
    Serial.println(status.abnormalConditions ? "DETECTED" : "NOT DETECTED");

    EnvironmentalAlert alert = evaluateEnvironmentalAlerts(status);

    Serial.println("Environmental alert:");

    Serial.print("Alert level: ");

    switch (alert.level) {
        case ALERT_NO_DATA:
            Serial.println("NO DATA");
            break;

        case ALERT_PARTIAL_DATA:
            Serial.println("PARTIAL DATA");
            break;

        case ALERT_NORMAL:
            Serial.println("NORMAL");
            break;

        case ALERT_WARNING:
            Serial.println("WARNING");
            break;

        default:
            Serial.println("UNKNOWN");
            break;
    }

    Serial.print("Available sensors: ");
    Serial.print(alert.availableSensors);
    Serial.print("/");
    Serial.println(alert.totalSensors);

    Serial.print("Alert message: ");
    Serial.println(alert.message);

    updateDisplay(readings, status, alert);
    updateBLEEnvironmentalData(readings);
}

void displaySystemStatus() {
    ConnectivityData connectivity = getConnectivityStatus();

    Serial.println("--------------------------------");
    Serial.println("AULAVIVA - SYSTEM STATUS");
    Serial.println("Status: RUNNING");
    Serial.println("Sensor manager: INITIALIZED");
    Serial.println("Environmental analysis: ACTIVE");
    Serial.println("Environmental alerts: ACTIVE");

    Serial.print("Wi-Fi: ");

    if (!connectivity.wifiInitialized) {
        Serial.println("NOT INITIALIZED");
    } else {
        switch (connectivity.wifiStatus) {
            case CONNECTION_DISABLED:
                Serial.println("DISABLED");
                break;

            case CONNECTION_DISCONNECTED:
                Serial.println("INITIALIZED - NOT CONNECTED");
                break;

            case CONNECTION_CONNECTING:
                Serial.println("CONNECTING");
                break;

            case CONNECTION_CONNECTED:
                Serial.println("CONNECTED");
                break;

            case CONNECTION_ERROR:
                Serial.println("ERROR");
                break;
        }
    }

    Serial.print("Bluetooth BLE: ");

    if (isBLECommunicationInitialized()) {
        Serial.println("SERVICE ACTIVE - ADVERTISING");
    } else if (connectivity.bluetoothInitialized) {
        Serial.println("STACK INITIALIZED");
    } else {
        Serial.println("NOT INITIALIZED");
    }

    Serial.println("--------------------------------");
}

void handleCommunicationServer() {
    apiServer.handleClient();
}