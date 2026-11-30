#ifndef CONNECTIVITY_MANAGER_H
#define CONNECTIVITY_MANAGER_H

#include <Arduino.h>

enum ConnectionStatus {
    CONNECTION_DISABLED,
    CONNECTION_DISCONNECTED,
    CONNECTION_CONNECTING,
    CONNECTION_CONNECTED,
    CONNECTION_ERROR
};

struct ConnectivityData {
    ConnectionStatus wifiStatus;
    ConnectionStatus bluetoothStatus;
    bool wifiInitialized;
    bool bluetoothInitialized;
};

extern ConnectivityData connectivity;

void initializeConnectivityManager();

bool connectToWiFi(
    const char* ssid,
    const char* password
);

void initializeBluetooth(
    const char* deviceName
);

void updateConnectivityManager();

ConnectivityData getConnectivityStatus();

#endif
