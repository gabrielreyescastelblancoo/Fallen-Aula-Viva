#pragma once
#include <Arduino.h>
#include <math.h>

enum class DataSource : uint8_t { NONE, SIMULATED, HARDWARE };
enum class AlertLevel : uint8_t { NORMAL, WARNING, HIGH, SENSOR_ERROR };
enum class SensorState : uint8_t { NOT_CONFIGURED, READY, ERROR };

struct Reading {
  float value = NAN;
  bool valid = false;
  DataSource source = DataSource::NONE;
  uint32_t updatedAtMs = 0;
  int64_t epochSeconds = 0; // zero means no trusted wall-clock time
  bool hasEpochTime = false;
};

struct MeasurementSnapshot {
  Reading co2Ppm;
  Reading pm25UgM3;
  Reading temperatureC;
  Reading humidityPct;
  uint32_t sequence = 0;
};

inline bool isRecognizedDataSource(DataSource source) {
  return source == DataSource::SIMULATED || source == DataSource::HARDWARE;
}

inline bool isUsableReading(const Reading& reading) {
  return reading.valid && isfinite(reading.value) && isRecognizedDataSource(reading.source);
}

inline bool hasAnyUsableReading(const MeasurementSnapshot& snapshot) {
  return isUsableReading(snapshot.co2Ppm) || isUsableReading(snapshot.pm25UgM3) ||
         isUsableReading(snapshot.temperatureC) || isUsableReading(snapshot.humidityPct);
}

inline void attachEpochToNewReading(Reading& reading, const Reading& previous,
                                    bool hasTrustedEpoch, int64_t epochSeconds) {
  if (!isUsableReading(reading)) return;
  const bool isNewSample = !isUsableReading(previous) ||
                           reading.updatedAtMs != previous.updatedAtMs;
  if (!isNewSample) return;
  reading.hasEpochTime = hasTrustedEpoch && epochSeconds >= 0;
  reading.epochSeconds = reading.hasEpochTime ? epochSeconds : 0;
}

inline Reading makeReading(float value, DataSource source, uint32_t nowMs,
                           float minimum, float maximum,
                           int64_t epochSeconds = 0, bool hasEpochTime = false) {
  Reading reading;
  const bool validBounds = isfinite(minimum) && isfinite(maximum) && minimum <= maximum;
  const bool validSource = isRecognizedDataSource(source);
  reading.value = value;
  reading.valid = validBounds && validSource && isfinite(value) && value >= minimum && value <= maximum;
  // Preserve the supplied source tag for diagnosis even when validation rejects it.
  // valid remains the gate for every measurement consumer; NONE means unavailable.
  reading.source = source;
  reading.updatedAtMs = nowMs;
  reading.hasEpochTime = reading.valid && hasEpochTime && epochSeconds >= 0;
  reading.epochSeconds = reading.hasEpochTime ? epochSeconds : 0;
  return reading;
}
