#include "Pms5003Sensor.h"
bool Pms5003Sensor::begin() { return false; } // no UART pins/logic level/protocol assumed
bool Pms5003Sensor::poll(Reading&) { return false; }
