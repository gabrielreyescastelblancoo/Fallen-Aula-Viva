#include "DataLogger.h"
bool DataLogger::begin() { return false; } // No storage device has been selected.
bool DataLogger::append(const MeasurementSnapshot&) { return false; } // microSD is not implemented.
