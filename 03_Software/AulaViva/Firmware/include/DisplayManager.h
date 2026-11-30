#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Arduino.h>
#include "AulaViva.h"
#include "EnvironmentalAnalysis.h"
#include "EnvironmentalAlerts.h"

void initializeDisplayManager();

void updateDisplay(
    const EnvironmentalData& data,
    const EnvironmentalStatus& status,
    const EnvironmentalAlert& alert
);

bool isDisplayInitialized();

#endif