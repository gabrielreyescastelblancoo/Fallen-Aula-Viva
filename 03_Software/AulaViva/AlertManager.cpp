#include "AlertManager.h"
#include "Config.h"
#include <math.h>

namespace {
bool usable(const Reading& reading) {
  return isUsableReading(reading);
}
bool stale(const Reading& reading, uint32_t nowMs) {
  return usable(reading) && (uint32_t)(nowMs - reading.updatedAtMs) > READING_STALE_AFTER_MS;
}
AlertResult evaluateThreshold(const Reading& reading, float warning, float high,
                              AlertSensor sensor, const char* label, uint32_t nowMs) {
  if (!usable(reading) || stale(reading, nowMs))
    return {AlertLevel::NORMAL, AlertSensor::NONE, "No valid data"};
  if (reading.value >= high) return {AlertLevel::HIGH, sensor, label};
  if (reading.value >= warning) return {AlertLevel::WARNING, sensor, label};
  return {AlertLevel::NORMAL, AlertSensor::NONE, "Readings within project settings"};
}
}

AlertResult AlertManager::evaluate(const MeasurementSnapshot& snapshot, uint32_t nowMs) const {
  const AlertResult candidates[] = {
    evaluateThreshold(snapshot.co2Ppm, CO2_WARNING_PPM, CO2_HIGH_PPM,
                      AlertSensor::CO2, "CO2 above project setting", nowMs),
    evaluateThreshold(snapshot.pm25UgM3, PM25_WARNING_UG_M3, PM25_HIGH_UG_M3,
                      AlertSensor::PM25, "PM2.5 above project setting", nowMs),
    evaluateThreshold(snapshot.humidityPct, HUMIDITY_WARNING_PCT, HUMIDITY_HIGH_PCT,
                      AlertSensor::HUMIDITY, "Humidity above project setting", nowMs)
  };

  // A valid high or warning reading takes precedence over an unrelated stale sensor.
  AlertResult highest{AlertLevel::NORMAL, AlertSensor::NONE, "Readings within project settings"};
  for (const AlertResult& candidate : candidates) {
    if ((int)candidate.level > (int)highest.level) highest = candidate;
  }
  if (highest.level == AlertLevel::HIGH || highest.level == AlertLevel::WARNING) return highest;

  const Reading* readings[] = {&snapshot.co2Ppm, &snapshot.pm25UgM3,
                               &snapshot.temperatureC, &snapshot.humidityPct};
  bool anyUsable = false;
  bool anyStale = false;
  for (const Reading* reading : readings) {
    anyUsable = anyUsable || usable(*reading);
    anyStale = anyStale || stale(*reading, nowMs);
  }
  if (anyStale) return {AlertLevel::SENSOR_ERROR, AlertSensor::DATA, "Sensor reading is out of date"};
  if (!anyUsable) return {AlertLevel::SENSOR_ERROR, AlertSensor::DATA, "No valid sensor data"};
  return highest;
}
