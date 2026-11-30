#pragma once

#include "EnvironmentalAnalysis.h"

enum AlertLevel {
    ALERT_NO_DATA,
    ALERT_PARTIAL_DATA,
    ALERT_NORMAL,
    ALERT_WARNING
};

struct EnvironmentalAlert {
    AlertLevel level;
    const char* message;
    int availableSensors;
    int totalSensors;
};

EnvironmentalAlert evaluateEnvironmentalAlerts(
    const EnvironmentalStatus& status
);