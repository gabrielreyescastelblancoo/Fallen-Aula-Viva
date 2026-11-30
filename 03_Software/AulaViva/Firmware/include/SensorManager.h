#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <Arduino.h>
#include "AulaViva.h"

void initializeSensorManager();
void updateSensorReadings(EnvironmentalData &readings);
void updatePmsReadings(EnvironmentalData &readings);
bool areSensorsInitialized();

#endif