#ifndef ENVIRONMENTAL_ANALYSIS_H
#define ENVIRONMENTAL_ANALYSIS_H

#include "AulaViva.h"

struct EnvironmentalStatus {
    bool temperatureValid;
    bool humidityValid;
    bool pressureValid;
    bool co2Valid;
    bool gasValid;
    bool pm1Valid;
    bool pm25Valid;
    bool pm10Valid;
    bool distanceValid;

    bool abnormalConditions;
};

EnvironmentalStatus analyzeEnvironmentalData(
    const EnvironmentalData& data
);

#endif