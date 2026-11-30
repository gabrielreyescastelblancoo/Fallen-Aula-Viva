#include <Arduino.h>
#include "EnvironmentalAlerts.h"

EnvironmentalAlert evaluateEnvironmentalAlerts(
    const EnvironmentalStatus& status
) {
    EnvironmentalAlert alert = {};

    alert.totalSensors = 9;
    alert.availableSensors = 0;

    if (status.temperatureValid) alert.availableSensors++;
    if (status.humidityValid) alert.availableSensors++;
    if (status.pressureValid) alert.availableSensors++;
    if (status.co2Valid) alert.availableSensors++;
    if (status.gasValid) alert.availableSensors++;
    if (status.pm1Valid) alert.availableSensors++;
    if (status.pm25Valid) alert.availableSensors++;
    if (status.pm10Valid) alert.availableSensors++;
    if (status.distanceValid) alert.availableSensors++;

    bool allDataAvailable =
        alert.availableSensors == alert.totalSensors;

    bool anyDataAvailable =
        alert.availableSensors > 0;

    if (status.abnormalConditions) {
        alert.level = ALERT_WARNING;
        alert.message = "Environmental conditions require attention.";
    }
    else if (!anyDataAvailable) {
        alert.level = ALERT_NO_DATA;
        alert.message = "No environmental data available.";
    }
    else if (!allDataAvailable) {
        alert.level = ALERT_PARTIAL_DATA;
        alert.message = "Some environmental data is unavailable.";
    }
    else {
        alert.level = ALERT_NORMAL;
        alert.message = "Environmental conditions within reference ranges.";
    }

    return alert;
}