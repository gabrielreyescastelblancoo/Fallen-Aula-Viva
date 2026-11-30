#ifndef BLE_COMMUNICATION_H
#define BLE_COMMUNICATION_H

#include <Arduino.h>
#include "AulaViva.h"

void initializeBLECommunication();
void updateBLEEnvironmentalData(const EnvironmentalData &readings);
bool isBLECommunicationInitialized();

#endif