#include <Arduino.h>
#include <BLEDevice.h>
#include "ConnectivityManager.h"
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include "BLECommunication.h"

static BLEServer* bleServer = nullptr;
static BLEService* environmentalService = nullptr;
static BLECharacteristic* environmentalCharacteristic = nullptr;

static bool bleInitialized = false;

static const char* sensorStateName(SensorAvailability state) {
    switch (state) {
        case SensorAvailability::READY: return "ready";
        case SensorAvailability::INITIALIZING: return "initializing";
        case SensorAvailability::STOPPED: return "stopped";
        case SensorAvailability::NO_VALID_DATA: return "no_valid_data";
        case SensorAvailability::NOT_INITIALIZED:
        default: return "not_initialized";
    }
}

class AulaVivaServerCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer*) override {
        Serial.println("BLE client connected.");
    }

    void onDisconnect(BLEServer* server) override {
        Serial.println("BLE client disconnected.");

        if (server != nullptr && server->getAdvertising() != nullptr) {
            server->getAdvertising()->start();
        }
    }
};

static const char* SERVICE_UUID = "8f3a0001-7d2b-4c9e-a1f0-123456789abc";
static const char* CHARACTERISTIC_UUID = "8f3a0002-7d2b-4c9e-a1f0-123456789abc";

void initializeBLECommunication() {
    if (bleInitialized) {
        return;
    }

    initializeBluetooth("AulaViva");

    if (!connectivity.bluetoothInitialized) {
        Serial.println("BLE initialization failed: Bluetooth is unavailable.");
        return;
    }

    const esp_err_t mtuResult = BLEDevice::setMTU(247);

    if (mtuResult == ESP_OK) {
        Serial.printf("BLE local MTU configured: %u\n", BLEDevice::getMTU());
    } else {
        Serial.printf("BLE MTU request failed: %d\n", mtuResult);
    }

    BLEAdvertising* advertising = BLEDevice::getAdvertising();

    if (advertising == nullptr) {
        Serial.println("BLE initialization failed: advertising unavailable.");
        return;
    }

    bleServer = BLEDevice::createServer();

    if (bleServer == nullptr) {
        Serial.println("BLE initialization failed: server creation failed.");
        return;
    }

    bleServer->setCallbacks(new AulaVivaServerCallbacks());

    environmentalService = bleServer->createService(SERVICE_UUID);

    if (environmentalService == nullptr) {
        Serial.println("BLE initialization failed: service creation failed.");
        return;
    }

    environmentalCharacteristic =
        environmentalService->createCharacteristic(
            CHARACTERISTIC_UUID,
            BLECharacteristic::PROPERTY_READ |
            BLECharacteristic::PROPERTY_NOTIFY
        );

    if (environmentalCharacteristic == nullptr) {
        Serial.println("BLE initialization failed: characteristic creation failed.");
        return;
    }

    environmentalCharacteristic->addDescriptor(new BLE2902());
    environmentalCharacteristic->setValue("AulaViva ready");

    environmentalService->start();

    advertising->addServiceUUID(SERVICE_UUID);
    advertising->start();

    bleInitialized = true;

    Serial.println("BLE environmental service initialized.");
    Serial.println("AulaViva is advertising over Bluetooth.");
}

void updateBLEEnvironmentalData(const EnvironmentalData &readings) {
    if (!bleInitialized || environmentalCharacteristic == nullptr) {
        return;
    }

    JsonDocument payload;
    payload["timestamp_ms"] = readings.timestamp;

    JsonObject measurements = payload["measurements"].to<JsonObject>();

    if (readings.co2Valid) measurements["co2"] = readings.co2;
    else measurements["co2"] = nullptr;

    if (readings.temperatureValid) measurements["temperature"] = readings.temperature;
    else measurements["temperature"] = nullptr;

    if (readings.humidityValid) measurements["humidity"] = readings.humidity;
    else measurements["humidity"] = nullptr;

    if (readings.pressureValid) measurements["pressure"] = readings.pressure;
    else measurements["pressure"] = nullptr;

    if (readings.pm1Valid) measurements["pm1"] = readings.pm1;
    else measurements["pm1"] = nullptr;

    if (readings.pm25Valid) measurements["pm25"] = readings.pm25;
    else measurements["pm25"] = nullptr;

    if (readings.pm10Valid) measurements["pm10"] = readings.pm10;
    else measurements["pm10"] = nullptr;

    JsonObject status = payload["sensor_status"].to<JsonObject>();
    status["scd41"] = sensorStateName(readings.scd41State);
    status["bme280"] = sensorStateName(readings.bme280State);
    status["pms5003"] = sensorStateName(readings.pms5003State);
    status["scd41_temperature"] = readings.scd41TemperatureValid ? "ready" : "unavailable";
    status["scd41_humidity"] = readings.scd41HumidityValid ? "ready" : "unavailable";

    const unsigned long now = millis();
    JsonObject ages = payload["measurement_age_ms"].to<JsonObject>();
    ages["co2"] = readings.co2Valid ? static_cast<long>(now - readings.co2Timestamp) : -1;
    ages["temperature"] = readings.temperatureValid ? static_cast<long>(now - readings.temperatureTimestamp) : -1;
    ages["humidity"] = readings.humidityValid ? static_cast<long>(now - readings.humidityTimestamp) : -1;
    ages["pressure"] = readings.pressureValid ? static_cast<long>(now - readings.pressureTimestamp) : -1;
    ages["pm1"] = readings.pm1Valid ? static_cast<long>(now - readings.pm1Timestamp) : -1;
    ages["pm25"] = readings.pm25Valid ? static_cast<long>(now - readings.pm25Timestamp) : -1;
    ages["pm10"] = readings.pm10Valid ? static_cast<long>(now - readings.pm10Timestamp) : -1;
    ages["scd41_temperature"] = readings.scd41TemperatureValid
        ? static_cast<long>(now - readings.scd41TemperatureTimestamp) : -1;
    ages["scd41_humidity"] = readings.scd41HumidityValid
        ? static_cast<long>(now - readings.scd41HumidityTimestamp) : -1;
    payload["wifi_connected"] = WiFi.status() == WL_CONNECTED;

    char payloadBuffer[700];

    const size_t expectedSize = measureJson(payload);

    if (expectedSize == 0 || expectedSize >= sizeof(payloadBuffer)) {
        Serial.println("BLE update skipped: JSON payload is too large or empty.");
        return;
    }

    const size_t serializedSize =
        serializeJson(payload, payloadBuffer, sizeof(payloadBuffer));

    if (serializedSize != expectedSize) {
        Serial.println("BLE update skipped: JSON serialization was incomplete.");
        return;
    }

    environmentalCharacteristic->setValue(payloadBuffer);

    {
        const auto peers = bleServer->getPeerDevices(false);

        if (peers.empty()) {
            Serial.println("BLE notification skipped: no connected peer details.");
            return;
        }

        size_t maxNotificationSize = 512;

        size_t connectedPeers = 0;

        for (const auto& peer : peers) {
            if (!peer.second.connected) {
                continue;
            }

            ++connectedPeers;

            const size_t peerMtu = peer.second.mtu;
            const size_t peerLimit = peerMtu > 3 ? peerMtu - 3 : 0;

            if (peerLimit < maxNotificationSize) {
                maxNotificationSize = peerLimit;
            }
        }

        if (connectedPeers == 0) {
            Serial.println("BLE notification skipped: no active connected peers.");
            return;
        }

        if (expectedSize > maxNotificationSize) {
            Serial.printf(
                "BLE notification skipped: JSON is %u bytes; negotiated limit is %u bytes.\n",
                static_cast<unsigned>(expectedSize),
                static_cast<unsigned>(maxNotificationSize)
            );
            return;
        }

        environmentalCharacteristic->notify();
    }
}

bool isBLECommunicationInitialized() {
    return bleInitialized;
}
