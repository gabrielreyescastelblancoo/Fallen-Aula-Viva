#include <Arduino.h>
#include "EnvironmentalAnalysis.h"

EnvironmentalStatus analyzeEnvironmentalData(
    const EnvironmentalData& data
) {
    EnvironmentalStatus status = {};

    status.temperatureValid = data.temperatureValid;
    status.humidityValid = data.humidityValid;
    status.pressureValid = data.pressureValid;
    status.co2Valid = data.co2Valid;
    status.gasValid = data.gasLevelValid;
    status.pm1Valid = data.pm1Valid;
    status.pm25Valid = data.pm25Valid;
    status.pm10Valid = data.pm10Valid;
    status.distanceValid = data.distanceValid;

    status.abnormalConditions = false;

    if (data.temperatureValid) {
        if (data.temperature < 10.0 || data.temperature > 35.0) {
            status.abnormalConditions = true;
        }
    }

    return status;
}