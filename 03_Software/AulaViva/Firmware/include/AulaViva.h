#ifndef AULAVIVA_H
#define AULAVIVA_H

#include <Arduino.h>

enum class SensorAvailability : uint8_t {
    NOT_INITIALIZED,
    INITIALIZING,
    READY,
    STOPPED,
    NO_VALID_DATA
};

struct EnvironmentalData {
    float temperature;
    float humidity;
    float pressure;
    float co2;
    float gasLevel;
    float pm1;
    float pm25;
    float pm10;
    float distance;

    bool temperatureValid;
    bool humidityValid;
    bool pressureValid;
    bool co2Valid;
    bool gasLevelValid;
    bool pm1Valid;
    bool pm25Valid;
    bool pm10Valid;
    bool distanceValid;

    unsigned long timestamp;
    unsigned long co2Timestamp;
    unsigned long temperatureTimestamp;
    unsigned long humidityTimestamp;
    unsigned long pressureTimestamp;
    unsigned long pm1Timestamp;
    unsigned long pm25Timestamp;
    unsigned long pm10Timestamp;

    float scd41Temperature;
    float scd41Humidity;
    bool scd41TemperatureValid;
    bool scd41HumidityValid;
    unsigned long scd41TemperatureTimestamp;
    unsigned long scd41HumidityTimestamp;

    SensorAvailability scd41State;
    SensorAvailability bme280State;
    SensorAvailability pms5003State;
};

void initializeSystem();
void readEnvironmentalSensors();
void processEnvironmentalData();
void displaySystemStatus();
void handleCommunicationServer();

#endif