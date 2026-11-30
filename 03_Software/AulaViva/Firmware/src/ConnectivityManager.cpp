#include <Arduino.h>
#include <WiFi.h>
#include <BLEDevice.h>
#include "ConnectivityManager.h"

#if __has_include("WifiSecrets.h")
#include "WifiSecrets.h"
#endif

ConnectivityData connectivity = {
    CONNECTION_DISABLED,
    CONNECTION_DISABLED,
    false,
    false
};
static unsigned long wifiLastReconnectAttempt = 0;
static unsigned long wifiConnectionStartedAt = 0;

constexpr unsigned long WIFI_CONNECTION_TIMEOUT_MS = 15000UL;
constexpr unsigned long WIFI_RECONNECT_INTERVAL_MS = 30000UL;

void initializeConnectivityManager() {
    Serial.println("Initializing connectivity manager...");

    WiFi.mode(WIFI_STA);
    connectivity.wifiInitialized = true;
    connectivity.wifiStatus = CONNECTION_DISCONNECTED;

    connectivity.bluetoothInitialized = false;
    connectivity.bluetoothStatus = CONNECTION_DISCONNECTED;

    Serial.println("Wi-Fi manager initialized.");
    Serial.println("Bluetooth BLE initialization pending.");

#if defined(AULAVIVA_WIFI_SSID) && defined(AULAVIVA_WIFI_PASSWORD)
    connectToWiFi(AULAVIVA_WIFI_SSID, AULAVIVA_WIFI_PASSWORD);
#else
    connectivity.wifiStatus = CONNECTION_DISABLED;
    Serial.println("Wi-Fi credentials not configured; reconnection disabled.");
#endif
}

bool connectToWiFi(
    const char* ssid,
    const char* password
) {
    if (!connectivity.wifiInitialized) {
        connectivity.wifiStatus = CONNECTION_ERROR;
        return false;
    }

    if (ssid == nullptr || password == nullptr || ssid[0] == '\0') {
        connectivity.wifiStatus = CONNECTION_ERROR;
        return false;
    }

    wifiConnectionStartedAt = millis();
    wifiLastReconnectAttempt = wifiConnectionStartedAt;
    connectivity.wifiStatus = CONNECTION_CONNECTING;

    WiFi.begin(ssid, password);

    Serial.println("Connecting to Wi-Fi...");

    return true;
}

void initializeBluetooth(
    const char* deviceName
) {
    if (deviceName == nullptr || deviceName[0] == '\0') {
        connectivity.bluetoothStatus = CONNECTION_ERROR;
        return;
    }

    if (!connectivity.bluetoothInitialized) {
        BLEDevice::init(deviceName);
        connectivity.bluetoothInitialized = true;
    }

    connectivity.bluetoothStatus = CONNECTION_DISCONNECTED;

    Serial.println("Bluetooth BLE device initialized.");
}

ConnectivityData getConnectivityStatus() {
    if (connectivity.wifiInitialized) {
        if (WiFi.status() == WL_CONNECTED) {
            connectivity.wifiStatus = CONNECTION_CONNECTED;
        } else if (connectivity.wifiStatus != CONNECTION_CONNECTING &&
                   connectivity.wifiStatus != CONNECTION_ERROR) {
            connectivity.wifiStatus = CONNECTION_DISCONNECTED;
        }
    }

    return connectivity;
}

void updateConnectivityManager() {
    if (!connectivity.wifiInitialized) return;

    const unsigned long now = millis();

    if (WiFi.status() == WL_CONNECTED) {
        connectivity.wifiStatus = CONNECTION_CONNECTED;
        return;
    }

    if (connectivity.wifiStatus == CONNECTION_CONNECTING) {
        if (now - wifiConnectionStartedAt < WIFI_CONNECTION_TIMEOUT_MS) {
            return;
        }

        connectivity.wifiStatus = CONNECTION_ERROR;
        Serial.println("Wi-Fi connection attempt timed out.");
    }

#if defined(AULAVIVA_WIFI_SSID) && defined(AULAVIVA_WIFI_PASSWORD)
    if (now - wifiLastReconnectAttempt >= WIFI_RECONNECT_INTERVAL_MS) {
        wifiLastReconnectAttempt = now;
        wifiConnectionStartedAt = now;
        connectivity.wifiStatus = CONNECTION_CONNECTING;

        Serial.println("Retrying Wi-Fi connection...");
        WiFi.begin(AULAVIVA_WIFI_SSID, AULAVIVA_WIFI_PASSWORD);
    }
#endif
}
