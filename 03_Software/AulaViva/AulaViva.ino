#include <Arduino.h>
#include "Config.h"
#include "SensorManager.h"
#include "DisplayManager.h"
#include "AlertManager.h"
#include "DataLogger.h"
#include "MeasurementHistory.h"
#include "MeasurementStatistics.h"
#include <string.h>

SensorManager sensors;
DisplayManager display;
AlertManager alerts;
DataLogger logger;
MeasurementHistory history;
MeasurementSnapshot latest;
uint32_t lastMeasurement = 0;
uint32_t lastDisplay = 0;
AlertLevel previousAlertLevel = AlertLevel::SENSOR_ERROR;
AlertSensor previousAlertSensor = AlertSensor::DATA;

bool getTrustedEpoch(int64_t&) { return false; }

const char* readingStatus(const Reading& reading, uint32_t nowMs) {
  if (reading.source == DataSource::NONE && !reading.valid) return "UNAVAILABLE";
  if (!isUsableReading(reading)) return "INVALID";
  return (uint32_t)(nowMs - reading.updatedAtMs) > READING_STALE_AFTER_MS ? "STALE" : "valid";
}

const char* readingSource(const Reading& reading) {
  if (!isRecognizedDataSource(reading.source)) {
    return reading.source == DataSource::NONE ? "UNAVAILABLE" : "UNKNOWN SOURCE";
  }
  return reading.source == DataSource::SIMULATED ? "SIMULATED" : "HARDWARE";
}

void printCurrentMetric(const char* label, const char* unit, const Reading& reading,
                        uint32_t nowMs) {
  const char* status = readingStatus(reading, nowMs);
  if (strcmp(status, "valid") == 0) {
    Serial.print(label);
    Serial.print("=");
    Serial.print(reading.value, 1);
    Serial.print(" ");
    Serial.print(unit);
    Serial.print(" [");
    Serial.print(readingSource(reading));
    Serial.print("]");
  } else if (strcmp(status, "STALE") == 0) {
    Serial.printf("%s=-- %s [%s, STALE]", label, unit, readingSource(reading));
  } else if (strcmp(status, "INVALID") == 0) {
    Serial.printf("%s=-- %s [%s, INVALID]", label, unit, readingSource(reading));
  } else {
    Serial.printf("%s=-- %s [UNAVAILABLE]", label, unit);
  }
}

void printMetricStatistics(const char* label, const char* unit,
                           const MetricStatistics& statistics) {
  if (statistics.validSamples == 0) {
    Serial.printf("%s avg=-- min=-- max=-- valid=0 excluded=%lu unavailable=%lu trend=%s",
                  label, static_cast<unsigned long>(statistics.excludedSamples),
                  static_cast<unsigned long>(statistics.unavailableSamples),
                  trendName(statistics.trend));
    return;
  }
  Serial.printf("%s avg=", label);
  Serial.print(statistics.average, 1);
  Serial.printf(" %s min=", unit);
  Serial.print(statistics.minimum, 1);
  Serial.print(" max=");
  Serial.print(statistics.maximum, 1);
  Serial.printf(" valid=%lu excluded=%lu unavailable=%lu trend=%s",
                static_cast<unsigned long>(statistics.validSamples),
                static_cast<unsigned long>(statistics.excludedSamples),
                static_cast<unsigned long>(statistics.unavailableSamples),
                trendName(statistics.trend));
  if (statistics.trend != TrendDirection::INSUFFICIENT_DATA) {
    Serial.print(" (delta=");
    if (statistics.trendDelta > 0.0f) Serial.print("+");
    Serial.print(statistics.trendDelta, 1);
    Serial.printf(" %s)", unit);
  }
}

void printSourceStatistics(const char* source, const SourceStatistics& statistics,
                           size_t historySnapshots) {
  Serial.printf("Statistics %s | snapshots=%lu | ", source,
                static_cast<unsigned long>(historySnapshots));
  printMetricStatistics("CO2", "ppm", statistics.co2Ppm);
  Serial.print(" | ");
  printMetricStatistics("PM2.5", "ug/m3", statistics.pm25UgM3);
  Serial.print(" | ");
  printMetricStatistics("Temp", "C", statistics.temperatureC);
  Serial.print(" | ");
  printMetricStatistics("RH", "%", statistics.humidityPct);
  Serial.println("");
}

void setup() {
  Serial.begin(115200);
  Serial.println("AulaViva starting");
  Serial.println(SIMULATED_DATA ? "Example mode: values are not sensor readings" : "Hardware mode: sensors not configured");
  sensors.begin();
  if (!display.begin()) Serial.println("Display not configured; dashboard preview follows in Serial Monitor.");
  if (!logger.begin()) Serial.println("Storage not configured.");
}
void loop() {
  const uint32_t now = millis();
  if ((uint32_t)(now - lastMeasurement) >= MEASUREMENT_INTERVAL_MS) {
    lastMeasurement = now;
    const MeasurementSnapshot previous = latest;
    sensors.update(latest, now);
    int64_t epoch = 0;
    const bool clockValid = getTrustedEpoch(epoch);
    attachEpochToNewReading(latest.co2Ppm, previous.co2Ppm, clockValid, epoch);
    attachEpochToNewReading(latest.pm25UgM3, previous.pm25UgM3, clockValid, epoch);
    attachEpochToNewReading(latest.temperatureC, previous.temperatureC, clockValid, epoch);
    attachEpochToNewReading(latest.humidityPct, previous.humidityPct, clockValid, epoch);
    const bool anyReadingAvailable = hasAnyUsableReading(latest);
    if (anyReadingAvailable) history.add(latest);
    const AlertResult alert = alerts.evaluate(latest, now);
    if (anyReadingAvailable && !logger.append(latest)) { /* Optional storage is unavailable. */ }
    Serial.printf("Sample %lu | source=%s | ", (unsigned long)latest.sequence,
      SIMULATED_DATA ? "SIMULATED" : "HARDWARE_NOT_CONFIGURED");
    Serial.printf("CO2 %s, PM2.5 %s, Temp %s, RH %s\n",
      readingStatus(latest.co2Ppm, now), readingStatus(latest.pm25UgM3, now),
      readingStatus(latest.temperatureC, now), readingStatus(latest.humidityPct, now));
    Serial.print("Current | ");
    printCurrentMetric("CO2", "ppm", latest.co2Ppm, now);
    Serial.print(" | ");
    printCurrentMetric("PM2.5", "ug/m3", latest.pm25UgM3, now);
    Serial.print(" | ");
    printCurrentMetric("Temp", "C", latest.temperatureC, now);
    Serial.print(" | ");
    printCurrentMetric("RH", "%", latest.humidityPct, now);
    Serial.println("");
    const StatisticsReport statistics = MeasurementStatistics::analyze(
        history, now, READING_STALE_AFTER_MS);
    printSourceStatistics("SIMULATED", statistics.simulated, statistics.historySnapshots);
    printSourceStatistics("HARDWARE", statistics.hardware, statistics.historySnapshots);
    Serial.println("Statistical deviations | CO2=insufficient baseline [SIMULATED EXAMPLE]");
    if (alert.level != previousAlertLevel || alert.sensor != previousAlertSensor) {
      Serial.printf("Alert: %s\n", alert.message);
      previousAlertLevel = alert.level;
      previousAlertSensor = alert.sensor;
    }
  }
  if ((uint32_t)(now - lastDisplay) >= DISPLAY_INTERVAL_MS) {
    lastDisplay = now;
    display.render(latest, alerts.evaluate(latest, now), now);
  }
}
