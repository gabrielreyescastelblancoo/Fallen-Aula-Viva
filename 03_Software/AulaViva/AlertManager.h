#pragma once
#include "AppTypes.h"
enum class AlertSensor : uint8_t { NONE, CO2, PM25, HUMIDITY, DATA };
struct AlertResult { AlertLevel level; AlertSensor sensor; const char* message; };
class AlertManager { public: AlertResult evaluate(const MeasurementSnapshot& snapshot, uint32_t nowMs) const; };
