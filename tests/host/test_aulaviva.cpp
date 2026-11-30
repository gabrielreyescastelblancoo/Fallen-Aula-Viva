#include "AppTypes.h"
#include "AlertManager.h"
#include "Config.h"
#include "DisplayManager.h"
#include "MeasurementHistory.h"
#include "MeasurementStatistics.h"
#include "AnomalyDetector.h"
#include "Pms5003FrameParser.h"
#include "SensorManager.h"
#include "SimulatedSensor.h"
#include "Arduino.h"
#include "../../03_Software/AulaViva/AulaViva.ino"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

namespace {
int failures = 0;
void expect(bool condition, const char* name) {
  if (condition) std::cout << "PASS: " << name << '\n';
  else { std::cout << "FAIL: " << name << '\n'; ++failures; }
}

void setMetric(MeasurementSnapshot& sample, int metric, float value,
               DataSource source, uint32_t timestamp) {
  const Reading reading = metric == 0
      ? makeReading(value, source, timestamp, 0.0f, 5000.0f)
      : metric == 1
          ? makeReading(value, source, timestamp, 0.0f, 1000.0f)
          : metric == 2
              ? makeReading(value, source, timestamp, -40.0f, 85.0f)
              : makeReading(value, source, timestamp, 0.0f, 100.0f);
  if (metric == 0) sample.co2Ppm = reading;
  else if (metric == 1) sample.pm25UgM3 = reading;
  else if (metric == 2) sample.temperatureC = reading;
  else sample.humidityPct = reading;
}

void addFlatBaseline(MeasurementHistory& history, int metric, float value,
                     DataSource source, uint32_t firstTimestamp,
                     size_t samples = ANOMALY_MIN_BASELINE_SAMPLES) {
  for (size_t i = 0; i < samples; ++i) {
    MeasurementSnapshot sample;
    setMetric(sample, metric, value, source,
              firstTimestamp + static_cast<uint32_t>(i * 1000));
    history.add(sample);
  }
}

void finishPms5003Frame(uint8_t* frame) {
  frame[0] = 0x42;
  frame[1] = 0x4d;
  frame[2] = 0x00;
  frame[3] = static_cast<uint8_t>(PMS5003_PROTOCOL_DATA_LENGTH_BYTES);
  uint16_t checksum = 0;
  for (size_t i = 0; i < 30; ++i) checksum += frame[i];
  frame[30] = static_cast<uint8_t>(checksum >> 8);
  frame[31] = static_cast<uint8_t>(checksum & 0xff);
}
}

int main() {
  MeasurementSnapshot first, later;
  SimulatedSensor::fill(first, 0);
  SimulatedSensor::fill(later, 15000);
  expect(first.co2Ppm.valid && first.pm25UgM3.valid && first.temperatureC.valid && first.humidityPct.valid,
         "simulation produces four valid readings");
  expect(first.co2Ppm.source == DataSource::SIMULATED && first.pm25UgM3.source == DataSource::SIMULATED,
         "simulation marks readings as simulated");
  expect(first.co2Ppm.value != later.co2Ppm.value && first.pm25UgM3.value != later.pm25UgM3.value,
         "simulation values change over time");

  MeasurementHistory historyUnderTest;
  expect(historyUnderTest.size() == 0, "history starts empty");
  for (uint32_t i = 0; i < HISTORY_CAPACITY + 5; ++i) {
    MeasurementSnapshot sample;
    sample.sequence = i;
    sample.co2Ppm = makeReading((float)i, DataSource::SIMULATED, i, 0.0f, 1000.0f, 1000 + i, true);
    historyUnderTest.add(sample);
  }
  MeasurementSnapshot recent;
  expect(historyUnderTest.size() == HISTORY_CAPACITY, "history holds exactly the configured capacity");
  expect(historyUnderTest.getRecent(0, recent) && recent.sequence == HISTORY_CAPACITY + 4,
         "history returns newest sample at index zero");
  expect(historyUnderTest.getRecent(HISTORY_CAPACITY - 1, recent) && recent.sequence == 5,
         "history overwrites oldest entries after capacity");
  expect(!historyUnderTest.getRecent(HISTORY_CAPACITY, recent), "history rejects out-of-range lookup");
  expect(recent.co2Ppm.source == DataSource::SIMULATED,
         "history preserves the reading source");

  MeasurementHistory emptyStatisticsHistory;
  StatisticsReport emptyStatistics = MeasurementStatistics::analyze(
      emptyStatisticsHistory, 1000, READING_STALE_AFTER_MS);
  expect(emptyStatistics.historySnapshots == 0 &&
         emptyStatistics.hardware.co2Ppm.validSamples == 0 &&
         !isfinite(emptyStatistics.hardware.co2Ppm.average),
         "statistics handle empty history without inventing an average");

  MeasurementHistory oneSampleHistory;
  MeasurementSnapshot oneSample;
  oneSample.co2Ppm = makeReading(640.0f, DataSource::HARDWARE, 900, 0.0f, 5000.0f);
  oneSample.temperatureC = makeReading(21.5f, DataSource::HARDWARE, 900, -40.0f, 85.0f);
  oneSample.humidityPct = makeReading(45.0f, DataSource::HARDWARE, 900, 0.0f, 100.0f);
  oneSample.pm25UgM3 = makeReading(7.0f, DataSource::HARDWARE, 900, 0.0f, 1000.0f);
  oneSampleHistory.add(oneSample);
  StatisticsReport oneStats = MeasurementStatistics::analyze(oneSampleHistory, 1000, 500);
  expect(oneStats.hardware.co2Ppm.validSamples == 1 &&
         oneStats.hardware.co2Ppm.average == 640.0f &&
         oneStats.hardware.co2Ppm.minimum == 640.0f &&
         oneStats.hardware.co2Ppm.maximum == 640.0f &&
         oneStats.hardware.temperatureC.average == 21.5f &&
         oneStats.hardware.humidityPct.average == 45.0f &&
         oneStats.hardware.pm25UgM3.average == 7.0f,
         "one sample produces correct summaries for all four measurements");
  expect(oneStats.hardware.co2Ppm.trend == TrendDirection::INSUFFICIENT_DATA,
         "one sample does not produce a trend");

  MeasurementHistory trendHistory;
  const float co2Values[] = {100.0f, 200.0f, 300.0f, 400.0f};
  const float pmValues[] = {4.0f, 3.0f, 2.0f, 1.0f};
  const float temperatureValues[] = {20.0f, 20.05f, 20.10f, 20.15f};
  for (uint32_t i = 0; i < 4; ++i) {
    MeasurementSnapshot sample;
    const uint32_t timestamp = 100 + i * 100;
    sample.co2Ppm = makeReading(co2Values[i], DataSource::HARDWARE, timestamp, 0.0f, 5000.0f);
    sample.pm25UgM3 = makeReading(pmValues[i], DataSource::HARDWARE, timestamp, 0.0f, 1000.0f);
    sample.temperatureC = makeReading(temperatureValues[i], DataSource::HARDWARE, timestamp, -40.0f, 85.0f);
    sample.humidityPct = makeReading(50.0f, DataSource::HARDWARE, timestamp, 0.0f, 100.0f);
    trendHistory.add(sample);
  }
  StatisticsReport trendStats = MeasurementStatistics::analyze(trendHistory, 1000, 5000);
  expect(trendStats.hardware.co2Ppm.average == 250.0f &&
         trendStats.hardware.co2Ppm.minimum == 100.0f &&
         trendStats.hardware.co2Ppm.maximum == 400.0f &&
         trendStats.hardware.pm25UgM3.average == 2.5f &&
         trendStats.hardware.pm25UgM3.minimum == 1.0f &&
         trendStats.hardware.pm25UgM3.maximum == 4.0f &&
         fabsf(trendStats.hardware.temperatureC.average - 20.075f) < 0.001f &&
         trendStats.hardware.humidityPct.average == 50.0f,
         "multiple samples produce correct averages minima and maxima");
  expect(trendStats.hardware.co2Ppm.trend == TrendDirection::INCREASING &&
         trendStats.hardware.pm25UgM3.trend == TrendDirection::DECREASING &&
         trendStats.hardware.temperatureC.trend == TrendDirection::STABLE,
         "trend compares older and recent windows in both directions and stable range");

  MeasurementHistory qualityHistory;
  MeasurementSnapshot freshHardware;
  freshHardware.co2Ppm = makeReading(700.0f, DataSource::HARDWARE, 900, 0.0f, 5000.0f);
  qualityHistory.add(freshHardware);
  MeasurementSnapshot secondHardware;
  secondHardware.co2Ppm = makeReading(750.0f, DataSource::HARDWARE, 920, 0.0f, 5000.0f);
  qualityHistory.add(secondHardware);
  qualityHistory.add(freshHardware); // Same reading copied again after another sample.
  MeasurementSnapshot staleHardware;
  staleHardware.co2Ppm = makeReading(800.0f, DataSource::HARDWARE,
                                     1000 - READING_STALE_AFTER_MS - 1, 0.0f, 5000.0f);
  qualityHistory.add(staleHardware);
  MeasurementSnapshot simulated;
  simulated.co2Ppm = makeReading(1200.0f, DataSource::SIMULATED, 950, 0.0f, 5000.0f);
  qualityHistory.add(simulated);
  MeasurementSnapshot invalidSample;
  invalidSample.co2Ppm = makeReading(NAN, DataSource::HARDWARE, 980, 0.0f, 5000.0f);
  qualityHistory.add(invalidSample);
  qualityHistory.add(MeasurementSnapshot{});
  StatisticsReport qualityStats = MeasurementStatistics::analyze(
      qualityHistory, 1000, READING_STALE_AFTER_MS);
  expect(qualityStats.hardware.co2Ppm.validSamples == 2 &&
         qualityStats.hardware.co2Ppm.excludedSamples == 3 &&
         qualityStats.hardware.co2Ppm.unavailableSamples == 2,
         "statistics exclude stale other-source and duplicate samples and count unavailable data");
  expect(qualityStats.simulated.co2Ppm.validSamples == 1 &&
         qualityStats.simulated.co2Ppm.average == 1200.0f &&
         qualityStats.hardware.co2Ppm.average == 725.0f,
         "simulated and hardware statistics remain in separate groups");

  Reading good = makeReading(800.0f, DataSource::HARDWARE, 100, 0.0f, 5000.0f, 1700000000, true);
  Reading nanValue = makeReading(NAN, DataSource::HARDWARE, 100, 0.0f, 5000.0f);
  Reading infinity = makeReading(INFINITY, DataSource::HARDWARE, 100, 0.0f, 5000.0f);
  Reading badRange = makeReading(8.0f, DataSource::HARDWARE, 100, 10.0f, 5.0f);
  Reading noSource = makeReading(800.0f, DataSource::NONE, 100, 0.0f, 5000.0f);
  expect(good.valid && good.hasEpochTime && good.epochSeconds == 1700000000,
         "valid reading keeps trusted timestamp");
  expect(!nanValue.valid && !infinity.valid && !badRange.valid && !noSource.valid,
         "validation rejects NaN, infinity, reversed bounds and missing source");
  expect(nanValue.source == DataSource::HARDWARE &&
         badRange.source == DataSource::HARDWARE &&
         !isUsableReading(nanValue) && !isUsableReading(badRange) &&
         noSource.source == DataSource::NONE,
         "rejected readings preserve recognized provenance without becoming usable");
  const DataSource unknownSource = static_cast<DataSource>(99);
  const Reading unknownSourceReading = makeReading(NAN, unknownSource, 100,
                                                   0.0f, 5000.0f);
  expect(!unknownSourceReading.valid && unknownSourceReading.source == unknownSource &&
         !isUsableReading(unknownSourceReading),
         "rejected readings preserve an unrecognized source without becoming usable");
  expect(!makeReading(800.0f, DataSource::HARDWARE, 100, 0.0f, 5000.0f, -1, true).hasEpochTime,
         "validation rejects negative epoch time");

  Reading timestamped = makeReading(700.0f, DataSource::HARDWARE, 500, 0.0f, 5000.0f, 1700000000, true);
  Reading previousTimestamped = makeReading(690.0f, DataSource::HARDWARE, 400, 0.0f, 5000.0f);
  attachEpochToNewReading(timestamped, previousTimestamped, true, 1700000001);
  expect(timestamped.epochSeconds == 1700000001,
         "new reading receives its trusted wall-clock timestamp");
  attachEpochToNewReading(timestamped, timestamped, true, 1700000002);
  expect(timestamped.updatedAtMs == 500 && timestamped.epochSeconds == 1700000001,
         "cached reading keeps its original measurement timestamp");
  MeasurementSnapshot emptySnapshot;
  expect(!hasAnyUsableReading(emptySnapshot), "empty snapshot has no usable sensor data");
  emptySnapshot.temperatureC = makeReading(22.0f, DataSource::HARDWARE, 500, -40.0f, 85.0f);
  expect(hasAnyUsableReading(emptySnapshot), "partial snapshot retains an available sensor reading");

  SensorManager unconfiguredHardware(false);
  unconfiguredHardware.begin();
  MeasurementSnapshot unavailableSnapshot;
  unconfiguredHardware.update(unavailableSnapshot, 900);
  expect(!hasAnyUsableReading(unavailableSnapshot) &&
         unavailableSnapshot.co2Ppm.source == DataSource::NONE,
         "unconfigured hardware mode leaves sensor readings unavailable");
  expect(unavailableSnapshot.sequence == 1 &&
         unconfiguredHardware.scdState() == SensorState::NOT_CONFIGURED &&
         unconfiguredHardware.bmeState() == SensorState::NOT_CONFIGURED &&
         unconfiguredHardware.pmsState() == SensorState::NOT_CONFIGURED,
         "unconfigured sensor states advance safely without simulated fallback");

  AlertManager alerts;
  MeasurementSnapshot s;
  s.co2Ppm = makeReading(CO2_WARNING_PPM - 1, DataSource::HARDWARE, 1000, 0, 5000);
  expect(alerts.evaluate(s, 1000).level == AlertLevel::NORMAL, "CO2 just below warning stays normal");
  s.co2Ppm = makeReading(CO2_WARNING_PPM, DataSource::HARDWARE, 1000, 0, 5000);
  expect(alerts.evaluate(s, 1000).level == AlertLevel::WARNING, "CO2 warning threshold is inclusive");
  s.co2Ppm = makeReading(CO2_HIGH_PPM, DataSource::HARDWARE, 1000, 0, 5000);
  expect(alerts.evaluate(s, 1000).level == AlertLevel::HIGH, "CO2 high threshold is inclusive");
  s.co2Ppm = nanValue;
  expect(alerts.evaluate(s, 1000).level == AlertLevel::SENSOR_ERROR, "invalid-only input reports no valid data");
  s.co2Ppm = makeReading(CO2_HIGH_PPM, DataSource::HARDWARE, 0, 0, 5000);
  const uint32_t staleCheckNow = 1000 + READING_STALE_AFTER_MS + 1;
  expect(alerts.evaluate(s, staleCheckNow).level == AlertLevel::SENSOR_ERROR,
         "stale high value does not create a concentration alert");
  s.pm25UgM3 = makeReading(PM25_HIGH_UG_M3, DataSource::HARDWARE, staleCheckNow, 0, 1000);
  expect(alerts.evaluate(s, staleCheckNow).level == AlertLevel::HIGH &&
         alerts.evaluate(s, staleCheckNow).sensor == AlertSensor::PM25,
         "fresh high alert takes priority over unrelated stale data");
  s = MeasurementSnapshot{};
  s.temperatureC = makeReading(22.0f, DataSource::HARDWARE, 1000, -40, 85);
  expect(alerts.evaluate(s, 1000).level == AlertLevel::NORMAL,
         "temperature is informational and does not trigger an alert");
  s = MeasurementSnapshot{};
  s.co2Ppm = makeReading(500.0f, DataSource::HARDWARE, 1000, 0.0f, 5000.0f);
  expect(alerts.evaluate(s, 1000).level == AlertLevel::NORMAL,
         "available CO2 with other missing sensors remains usable");
  s.co2Ppm = makeReading(CO2_WARNING_PPM, DataSource::HARDWARE, 1000, 0.0f, 5000.0f);
  expect(alerts.evaluate(s, 1000).level == AlertLevel::WARNING,
         "warning alert appears when partial sensor data crosses threshold");
  s.co2Ppm = makeReading(500.0f, DataSource::HARDWARE, 1000, 0.0f, 5000.0f);
  expect(alerts.evaluate(s, 1000).level == AlertLevel::NORMAL,
         "alert recovers to normal after the reading falls below warning");
  s.co2Ppm.updatedAtMs = UINT32_MAX - 5;
  expect(alerts.evaluate(s, 3).level == AlertLevel::NORMAL,
         "freshness calculation remains correct across millis wraparound");
  s = MeasurementSnapshot{};
  s.co2Ppm = makeReading(CO2_HIGH_PPM, DataSource::HARDWARE, 1000, 0.0f, 5000.0f);
  s.co2Ppm.source = static_cast<DataSource>(99);
  expect(alerts.evaluate(s, 1000).level == AlertLevel::SENSOR_ERROR,
         "alert manager rejects an unrecognized reading source");

  AlertResult normal{AlertLevel::NORMAL, AlertSensor::NONE, "Normal"};
  char dashboard[256];
  MeasurementSnapshot displaySample;
  displaySample.co2Ppm = makeReading(700, DataSource::SIMULATED, 0, 0, 5000);
  DisplayManager::formatDashboard(displaySample, normal, dashboard, sizeof(dashboard), 0);
  const std::string shown(dashboard);
  expect(shown.find("EXAMPLE DATA - NOT SENSOR READINGS") != std::string::npos &&
         shown.find("CO2: 700 ppm") != std::string::npos && shown.find("PM2.5: -- ug/m3") != std::string::npos,
         "dashboard labels examples, units and missing values");
  displaySample = MeasurementSnapshot{};
  DisplayManager::formatDashboard(displaySample, normal, dashboard, sizeof(dashboard), 0);
  expect(std::string(dashboard).find("NO SENSOR DATA") != std::string::npos,
         "dashboard identifies when no sensor data is available");
  displaySample.co2Ppm = makeReading(700, DataSource::HARDWARE, 0, 0, 5000);
  DisplayManager::formatDashboard(displaySample, normal, dashboard, sizeof(dashboard),
                                  READING_STALE_AFTER_MS + 1);
  expect(std::string(dashboard).find("CO2: -- (STALE)") != std::string::npos &&
         std::string(dashboard).find("CO2: 700 ppm") == std::string::npos,
         "dashboard hides stale values and labels them stale");
  displaySample.co2Ppm.source = static_cast<DataSource>(99);
  DisplayManager::formatDashboard(displaySample, normal, dashboard, sizeof(dashboard), 0);
  expect(std::string(dashboard).find("NO SENSOR DATA") != std::string::npos &&
         std::string(dashboard).find("CO2: -- ppm") != std::string::npos,
         "dashboard rejects an unrecognized reading source");

  setup();
  Serial.clear();
  setMockMillis(MEASUREMENT_INTERVAL_MS);
  loop();
  expect(Serial.output.find("CO2 valid, PM2.5 valid, Temp valid, RH valid\n") != std::string::npos,
         "main-loop Serial.printf outputs all four sensor statuses");
  expect(Serial.output.find("source=SIMULATED") != std::string::npos &&
         Serial.output.find("EXAMPLE DATA - NOT SENSOR READINGS") != std::string::npos,
         "main-loop Serial output identifies simulated values");
  expect(Serial.output.find("Current | CO2=") != std::string::npos &&
         Serial.output.find("ppm [SIMULATED]") != std::string::npos &&
         Serial.output.find("Statistics SIMULATED") != std::string::npos &&
         Serial.output.find("trend=INSUFFICIENT DATA") != std::string::npos,
         "Serial report includes current values and source-separated statistics");
  expect(Serial.output.find("Statistical deviations | CO2=insufficient baseline [SIMULATED EXAMPLE]") !=
             std::string::npos,
         "Serial anomaly report distinguishes simulated data and insufficient baseline");
  Reading oldReading = makeReading(700, DataSource::HARDWARE, 0, 0, 5000);
  expect(std::string(readingStatus(oldReading, READING_STALE_AFTER_MS + 1)) == "STALE",
         "Serial status distinguishes outdated readings");
  const Reading rejectedReading = makeReading(NAN, DataSource::HARDWARE, 1000,
                                              0.0f, 5000.0f);
  expect(std::string(readingStatus(rejectedReading, 1000)) == "INVALID" &&
         std::string(readingSource(rejectedReading)) == "HARDWARE",
         "Serial status preserves invalid reading quality and source");
  Serial.clear();
  printCurrentMetric("CO2", "ppm", rejectedReading, 1000);
  expect(Serial.output == "CO2=-- ppm [HARDWARE, INVALID]",
         "Serial output labels a rejected known-source reading as invalid");
  expect(std::string(readingStatus(Reading{}, 1000)) == "UNAVAILABLE",
         "Serial status keeps an unavailable reading distinct from invalid");
  expect(std::string(readingStatus(unknownSourceReading, 1000)) == "INVALID" &&
         std::string(readingSource(unknownSourceReading)) == "UNKNOWN SOURCE",
         "Serial status distinguishes invalid unknown-source data from unavailable data");

  const size_t historyBeforeTimingChecks = ::history.size();
  setMockMillis(1500);
  loop();
  expect(::history.size() == historyBeforeTimingChecks,
         "main loop does not acquire before the measurement interval elapses");
  setMockMillis(2000);
  loop();
  expect(::history.size() == historyBeforeTimingChecks + 1,
         "main loop acquires when the measurement interval elapses");
  setMockMillis(UINT32_MAX - 500);
  loop();
  const size_t historyBeforeWrappedInterval = ::history.size();
  setMockMillis(749);
  loop();
  expect(::history.size() == historyBeforeWrappedInterval + 1,
         "main loop measurement timer remains correct across millis wraparound");

  AnomalyDetector anomalyDetector;
  MeasurementHistory anomalyEmptyHistory;
  MeasurementSnapshot anomalyCurrent;
  setMetric(anomalyCurrent, 0, 700.0f, DataSource::HARDWARE, 20000);
  expect(anomalyDetector.evaluate(anomalyCurrent, anomalyEmptyHistory, 20000).co2Ppm.status ==
             AnomalyStatus::INSUFFICIENT_BASELINE,
         "anomaly detector handles empty history without inventing a baseline");

  MeasurementHistory nineSampleHistory;
  addFlatBaseline(nineSampleHistory, 0, 500.0f, DataSource::HARDWARE, 1000, 9);
  anomalyCurrent.co2Ppm = makeReading(700.0f, DataSource::HARDWARE, 10000, 0.0f, 5000.0f);
  expect(anomalyDetector.evaluate(anomalyCurrent, nineSampleHistory, 10000).co2Ppm.status ==
             AnomalyStatus::INSUFFICIENT_BASELINE,
         "anomaly detector requires ten distinct baseline readings");

  anomalyDetector.reset();
  MeasurementHistory duplicateBaseline;
  MeasurementSnapshot duplicatePrior;
  setMetric(duplicatePrior, 0, 500.0f, DataSource::HARDWARE, 1000);
  duplicateBaseline.add(duplicatePrior);
  for (size_t i = 1; i < ANOMALY_MIN_BASELINE_SAMPLES; ++i)
    duplicateBaseline.add(duplicatePrior);
  setMetric(anomalyCurrent, 0, 700.0f, DataSource::HARDWARE, 11000);
  expect(anomalyDetector.evaluate(anomalyCurrent, duplicateBaseline, 11000).co2Ppm.status ==
             AnomalyStatus::INSUFFICIENT_BASELINE,
         "duplicate cached timestamps do not count toward the baseline minimum");

  anomalyDetector.reset();
  MeasurementHistory floorHistory;
  addFlatBaseline(floorHistory, 0, 500.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot floorBoundary;
  setMetric(floorBoundary, 0, 520.0f, DataSource::HARDWARE, 11000);
  floorHistory.add(floorBoundary);
  expect(anomalyDetector.evaluate(floorBoundary, floorHistory, 11000).co2Ppm.status ==
             AnomalyStatus::NORMAL,
         "zero MAD uses the absolute floor and equality is not an anomaly");
  anomalyDetector.reset();
  setMetric(floorBoundary, 0, 521.0f, DataSource::HARDWARE, 12000);
  floorHistory.add(floorBoundary);
  expect(anomalyDetector.evaluate(floorBoundary, floorHistory, 12000).co2Ppm.status ==
             AnomalyStatus::ISOLATED,
         "zero-MAD deviation above the absolute floor is classified without division");

  anomalyDetector.reset();
  MeasurementHistory temperatureFloorHistory;
  addFlatBaseline(temperatureFloorHistory, 2, 22.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot temperatureFloor;
  setMetric(temperatureFloor, 2, 22.5f, DataSource::HARDWARE, 11000);
  expect(anomalyDetector.evaluate(temperatureFloor, temperatureFloorHistory, 11000)
             .temperatureC.status == AnomalyStatus::NORMAL,
         "zero-MAD temperature change equal to its floor is not flagged");
  anomalyDetector.reset();
  setMetric(temperatureFloor, 2, 22.6f, DataSource::HARDWARE, 12000);
  expect(anomalyDetector.evaluate(temperatureFloor, temperatureFloorHistory, 12000)
             .temperatureC.status == AnomalyStatus::ISOLATED,
         "zero-MAD temperature change above its floor is flagged");

  anomalyDetector.reset();
  MeasurementHistory humidityFloorHistory;
  addFlatBaseline(humidityFloorHistory, 3, 50.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot humidityFloor;
  setMetric(humidityFloor, 3, 53.0f, DataSource::HARDWARE, 11000);
  expect(anomalyDetector.evaluate(humidityFloor, humidityFloorHistory, 11000)
             .humidityPct.status == AnomalyStatus::NORMAL,
         "zero-MAD humidity change equal to its floor is not flagged");
  anomalyDetector.reset();
  setMetric(humidityFloor, 3, 54.0f, DataSource::HARDWARE, 12000);
  expect(anomalyDetector.evaluate(humidityFloor, humidityFloorHistory, 12000)
             .humidityPct.status == AnomalyStatus::ISOLATED,
         "zero-MAD humidity change above its floor is flagged");

  anomalyDetector.reset();
  MeasurementHistory pmFloorHistory;
  addFlatBaseline(pmFloorHistory, 1, 20.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot pmFloor;
  setMetric(pmFloor, 1, 30.0f, DataSource::HARDWARE, 11000);
  expect(anomalyDetector.evaluate(pmFloor, pmFloorHistory, 11000).pm25UgM3.status ==
             AnomalyStatus::NORMAL,
         "zero-MAD PM2.5 change equal to its floor is not flagged");
  anomalyDetector.reset();
  setMetric(pmFloor, 1, 32.0f, DataSource::HARDWARE, 12000);
  expect(anomalyDetector.evaluate(pmFloor, pmFloorHistory, 12000).pm25UgM3.kind ==
             AnomalyKind::RAPID_INCREASE,
         "zero-MAD PM2.5 change above its floor is flagged");

  MeasurementHistory co2History;
  addFlatBaseline(co2History, 0, 500.0f, DataSource::HARDWARE, 1000);
  anomalyCurrent = MeasurementSnapshot{};
  setMetric(anomalyCurrent, 0, 700.0f, DataSource::HARDWARE, 11000);
  co2History.add(anomalyCurrent);
  AnomalyReport anomalyReport = anomalyDetector.evaluate(anomalyCurrent, co2History, 11000);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::ISOLATED &&
         anomalyReport.co2Ppm.kind == AnomalyKind::HIGH_LEVEL &&
         anomalyReport.co2Ppm.baselineMedian == 500.0f,
         "one high CO2 sample is reported as an isolated statistical deviation");
  MeasurementSnapshot repeatedHigh = anomalyCurrent;
  expect(anomalyDetector.evaluate(repeatedHigh, co2History, 12000).co2Ppm.status ==
             AnomalyStatus::ISOLATED,
         "repeated cached timestamp does not advance anomaly confirmation");
  MeasurementSnapshot highTwo;
  setMetric(highTwo, 0, 700.0f, DataSource::HARDWARE, 16000);
  co2History.add(highTwo);
  expect(anomalyDetector.evaluate(highTwo, co2History, 16000).co2Ppm.status ==
             AnomalyStatus::ISOLATED,
         "two candidate samples remain isolated before confirmation duration");
  MeasurementSnapshot highThree;
  setMetric(highThree, 0, 700.0f, DataSource::HARDWARE, 21000);
  co2History.add(highThree);
  expect(anomalyDetector.evaluate(highThree, co2History, 21000).co2Ppm.status ==
             AnomalyStatus::SUSTAINED,
         "three unique high samples spanning ten seconds become sustained");
  MeasurementSnapshot recoveryOne;
  setMetric(recoveryOne, 0, 500.0f, DataSource::HARDWARE, 26000);
  co2History.add(recoveryOne);
  expect(anomalyDetector.evaluate(recoveryOne, co2History, 26000).co2Ppm.status ==
             AnomalyStatus::SUSTAINED,
         "one in-band sample does not immediately clear sustained state");
  MeasurementSnapshot recoveryTwo;
  setMetric(recoveryTwo, 0, 500.0f, DataSource::HARDWARE, 31000);
  co2History.add(recoveryTwo);
  expect(anomalyDetector.evaluate(recoveryTwo, co2History, 31000).co2Ppm.status ==
             AnomalyStatus::SUSTAINED,
         "recovery requires the configured count and duration");
  MeasurementSnapshot recoveryThree;
  setMetric(recoveryThree, 0, 500.0f, DataSource::HARDWARE, 36000);
  co2History.add(recoveryThree);
  expect(anomalyDetector.evaluate(recoveryThree, co2History, 36000).co2Ppm.status ==
             AnomalyStatus::NORMAL,
         "three in-band samples spanning ten seconds recover to normal");

  anomalyDetector.reset();
  MeasurementHistory quickHistory;
  addFlatBaseline(quickHistory, 0, 500.0f, DataSource::HARDWARE, 1000);
  for (uint32_t timestamp = 11000; timestamp <= 13000; timestamp += 1000) {
    MeasurementSnapshot quickHigh;
    setMetric(quickHigh, 0, 700.0f, DataSource::HARDWARE, timestamp);
    quickHistory.add(quickHigh);
    anomalyReport = anomalyDetector.evaluate(quickHigh, quickHistory, timestamp);
  }
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::ISOLATED,
         "three fast candidate readings do not bypass the confirmation duration");
  MeasurementSnapshot delayedHigh;
  setMetric(delayedHigh, 0, 700.0f, DataSource::HARDWARE, 21000);
  quickHistory.add(delayedHigh);
  expect(anomalyDetector.evaluate(delayedHigh, quickHistory, 21000).co2Ppm.status ==
             AnomalyStatus::SUSTAINED,
         "a later candidate can satisfy confirmation count and elapsed time");
  MeasurementSnapshot recoveryStart;
  setMetric(recoveryStart, 0, 500.0f, DataSource::HARDWARE, 26000);
  quickHistory.add(recoveryStart);
  anomalyDetector.evaluate(recoveryStart, quickHistory, 26000);
  MeasurementSnapshot recoveryInterrupted;
  setMetric(recoveryInterrupted, 0, 700.0f, DataSource::HARDWARE, 31000);
  quickHistory.add(recoveryInterrupted);
  expect(anomalyDetector.evaluate(recoveryInterrupted, quickHistory, 31000).co2Ppm.status ==
             AnomalyStatus::SUSTAINED,
         "an out-of-band sample resets recovery without clearing sustained state");

  anomalyDetector.reset();
  MeasurementHistory highToLowHistory;
  addFlatBaseline(highToLowHistory, 0, 500.0f, DataSource::HARDWARE, 1000);
  const uint32_t highTimes[] = {11000, 16000, 21000};
  for (size_t i = 0; i < 3; ++i) {
    MeasurementSnapshot highSample;
    setMetric(highSample, 0, 700.0f, DataSource::HARDWARE, highTimes[i]);
    highToLowHistory.add(highSample);
    anomalyReport = anomalyDetector.evaluate(highSample, highToLowHistory, highTimes[i]);
  }
  MeasurementSnapshot reversedLow;
  setMetric(reversedLow, 0, 450.0f, DataSource::HARDWARE, 26000);
  highToLowHistory.add(reversedLow);
  anomalyReport = anomalyDetector.evaluate(reversedLow, highToLowHistory, 26000);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::ISOLATED &&
         anomalyReport.co2Ppm.kind == AnomalyKind::LOW_LEVEL &&
         anomalyReport.co2Ppm.consecutiveSamples == 1,
         "high-to-low reversal starts a fresh isolated candidate");

  anomalyDetector.reset();
  MeasurementHistory lowToHighHistory;
  addFlatBaseline(lowToHighHistory, 0, 500.0f, DataSource::HARDWARE, 1000);
  const uint32_t lowTimes[] = {11000, 16000, 21000};
  for (size_t i = 0; i < 3; ++i) {
    MeasurementSnapshot lowSample;
    setMetric(lowSample, 0, 300.0f, DataSource::HARDWARE, lowTimes[i]);
    lowToHighHistory.add(lowSample);
    anomalyReport = anomalyDetector.evaluate(lowSample, lowToHighHistory, lowTimes[i]);
  }
  MeasurementSnapshot reversedHigh;
  setMetric(reversedHigh, 0, 700.0f, DataSource::HARDWARE, 26000);
  lowToHighHistory.add(reversedHigh);
  anomalyReport = anomalyDetector.evaluate(reversedHigh, lowToHighHistory, 26000);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::ISOLATED &&
         anomalyReport.co2Ppm.kind == AnomalyKind::HIGH_LEVEL &&
         anomalyReport.co2Ppm.consecutiveSamples == 1,
         "low-to-high reversal starts a fresh isolated candidate");

  anomalyDetector.reset();
  MeasurementHistory lowCo2History;
  addFlatBaseline(lowCo2History, 0, 500.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot lowCo2;
  setMetric(lowCo2, 0, 450.0f, DataSource::HARDWARE, 11000);
  lowCo2History.add(lowCo2);
  anomalyReport = anomalyDetector.evaluate(lowCo2, lowCo2History, 11000);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::ISOLATED &&
         anomalyReport.co2Ppm.kind == AnomalyKind::LOW_LEVEL,
         "low CO2 deviation reports the correct direction");

  anomalyDetector.reset();
  MeasurementHistory tempHistory;
  addFlatBaseline(tempHistory, 2, 22.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot hot;
  setMetric(hot, 2, 23.0f, DataSource::HARDWARE, 11000);
  tempHistory.add(hot);
  anomalyReport = anomalyDetector.evaluate(hot, tempHistory, 11000);
  expect(anomalyReport.temperatureC.status == AnomalyStatus::ISOLATED &&
         anomalyReport.temperatureC.kind == AnomalyKind::HIGH_LEVEL,
         "temperature uses its own configurable deviation floor");

  anomalyDetector.reset();
  MeasurementHistory humidityHistory;
  addFlatBaseline(humidityHistory, 3, 50.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot humid;
  setMetric(humid, 3, 55.0f, DataSource::HARDWARE, 11000);
  humidityHistory.add(humid);
  anomalyReport = anomalyDetector.evaluate(humid, humidityHistory, 11000);
  expect(anomalyReport.humidityPct.status == AnomalyStatus::ISOLATED &&
         anomalyReport.humidityPct.kind == AnomalyKind::HIGH_LEVEL,
         "relative humidity uses its own configurable deviation floor");

  anomalyDetector.reset();
  MeasurementHistory lowTempHistory;
  addFlatBaseline(lowTempHistory, 2, 22.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot cold;
  setMetric(cold, 2, 21.0f, DataSource::HARDWARE, 11000);
  expect(anomalyDetector.evaluate(cold, lowTempHistory, 11000).temperatureC.kind ==
             AnomalyKind::LOW_LEVEL,
         "temperature reports a low-level deviation");
  anomalyDetector.reset();
  MeasurementHistory lowHumidityHistory;
  addFlatBaseline(lowHumidityHistory, 3, 50.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot dry;
  setMetric(dry, 3, 45.0f, DataSource::HARDWARE, 11000);
  expect(anomalyDetector.evaluate(dry, lowHumidityHistory, 11000).humidityPct.kind ==
             AnomalyKind::LOW_LEVEL,
         "relative humidity reports a low-level deviation");

  anomalyDetector.reset();
  MeasurementHistory varyingHistory;
  const float baselineValues[] = {490.0f, 490.0f, 490.0f, 490.0f, 490.0f,
                                  510.0f, 510.0f, 510.0f, 510.0f, 510.0f};
  for (size_t i = 0; i < 10; ++i) {
    MeasurementSnapshot sample;
    setMetric(sample, 0, baselineValues[i], DataSource::HARDWARE,
              1000 + static_cast<uint32_t>(i * 1000));
    varyingHistory.add(sample);
  }
  MeasurementSnapshot scoredHigh;
  setMetric(scoredHigh, 0, 560.0f, DataSource::HARDWARE, 11000);
  anomalyReport = anomalyDetector.evaluate(scoredHigh, varyingHistory, 11000);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::ISOLATED &&
         fabsf(anomalyReport.co2Ppm.baselineMedian - 500.0f) < 0.001f &&
         fabsf(anomalyReport.co2Ppm.deviationScore - 4.047f) < 0.01f,
         "nonzero MAD baseline produces the expected modified score");

  anomalyDetector.reset();
  MeasurementHistory pmHistory;
  addFlatBaseline(pmHistory, 1, 20.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot pmJump;
  setMetric(pmJump, 1, 40.0f, DataSource::HARDWARE, 11000);
  pmHistory.add(pmJump);
  anomalyReport = anomalyDetector.evaluate(pmJump, pmHistory, 11000);
  expect(anomalyReport.pm25UgM3.status == AnomalyStatus::ISOLATED &&
         anomalyReport.pm25UgM3.kind == AnomalyKind::RAPID_INCREASE,
         "PM2.5 first difference identifies a rapid increase");
  anomalyDetector.reset();
  MeasurementHistory pmDecreaseHistory;
  addFlatBaseline(pmDecreaseHistory, 1, 40.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot pmDrop;
  setMetric(pmDrop, 1, 20.0f, DataSource::HARDWARE, 11000);
  pmDecreaseHistory.add(pmDrop);
  expect(anomalyDetector.evaluate(pmDrop, pmDecreaseHistory, 11000).pm25UgM3.kind ==
             AnomalyKind::RAPID_DECREASE,
         "PM2.5 first difference identifies a rapid decrease");
  anomalyDetector.reset();
  anomalyDetector.evaluate(pmJump, pmHistory, 11000);
  MeasurementSnapshot pmHoldOne;
  setMetric(pmHoldOne, 1, 40.0f, DataSource::HARDWARE, 16000);
  pmHistory.add(pmHoldOne);
  anomalyDetector.evaluate(pmHoldOne, pmHistory, 16000);
  MeasurementSnapshot pmHoldTwo;
  setMetric(pmHoldTwo, 1, 40.0f, DataSource::HARDWARE, 21000);
  pmHistory.add(pmHoldTwo);
  expect(anomalyDetector.evaluate(pmHoldTwo, pmHistory, 21000).pm25UgM3.status ==
             AnomalyStatus::SUSTAINED,
         "PM2.5 step becomes sustained when the elevated level persists");
  MeasurementSnapshot pmReverse;
  setMetric(pmReverse, 1, 0.0f, DataSource::HARDWARE, 26000);
  pmHistory.add(pmReverse);
  anomalyReport = anomalyDetector.evaluate(pmReverse, pmHistory, 26000);
  expect(anomalyReport.pm25UgM3.status == AnomalyStatus::ISOLATED &&
         anomalyReport.pm25UgM3.kind == AnomalyKind::RAPID_DECREASE &&
         anomalyReport.pm25UgM3.consecutiveSamples == 1,
         "PM2.5 rapid reversal starts a fresh candidate without old confirmation");
  anomalyDetector.reset();
  MeasurementSnapshot pmOutOfRange;
  setMetric(pmOutOfRange, 1, 501.0f, DataSource::HARDWARE, 22000);
  expect(anomalyDetector.evaluate(pmOutOfRange, pmHistory, 22000).pm25UgM3.status ==
             AnomalyStatus::SENSITIVITY_UNCALIBRATED,
         "PM2.5 values above the documented standard-data range are not classified");

  anomalyDetector.reset();
  MeasurementHistory simulatedHistory;
  addFlatBaseline(simulatedHistory, 0, 500.0f, DataSource::SIMULATED, 1000);
  MeasurementSnapshot simulatedHigh;
  setMetric(simulatedHigh, 0, 700.0f, DataSource::SIMULATED, 11000);
  simulatedHistory.add(simulatedHigh);
  anomalyReport = anomalyDetector.evaluate(simulatedHigh, simulatedHistory, 11000);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::ISOLATED &&
         anomalyReport.co2Ppm.source == DataSource::SIMULATED,
         "simulated anomaly remains explicitly tagged as simulated");
  anomalyDetector.reset();
  expect(anomalyDetector.evaluate(simulatedHigh, co2History, 11000).co2Ppm.status ==
             AnomalyStatus::INSUFFICIENT_BASELINE,
         "hardware and simulated baselines are never mixed");

  anomalyDetector.reset();
  MeasurementSnapshot invalidAnomaly;
  invalidAnomaly.co2Ppm = makeReading(NAN, DataSource::HARDWARE, 11000, 0.0f, 5000.0f);
  anomalyReport = anomalyDetector.evaluate(invalidAnomaly, co2History, 11000);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::INVALID &&
         anomalyReport.co2Ppm.source == DataSource::HARDWARE &&
         !isUsableReading(invalidAnomaly.co2Ppm),
         "helper-rejected readings retain source but cannot enter anomaly analysis");
  invalidAnomaly = MeasurementSnapshot{};
  invalidAnomaly.co2Ppm = makeReading(700.0f, DataSource::HARDWARE, 1000, 0.0f, 5000.0f);
  anomalyReport = anomalyDetector.evaluate(invalidAnomaly, co2History, 12000);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::STALE,
         "stale current readings are excluded from anomaly detection");
  invalidAnomaly = MeasurementSnapshot{};
  invalidAnomaly.co2Ppm = makeReading(700.0f, DataSource::HARDWARE, 11000, 0.0f, 5000.0f);
  invalidAnomaly.co2Ppm.source = static_cast<DataSource>(99);
  expect(anomalyDetector.evaluate(invalidAnomaly, co2History, 11000).co2Ppm.status ==
             AnomalyStatus::INVALID,
         "unrecognized sources are rejected by the anomaly detector");
  expect(anomalyDetector.evaluate(MeasurementSnapshot{}, co2History, 12000).co2Ppm.status ==
             AnomalyStatus::UNAVAILABLE,
         "missing sensor values report unavailable without affecting other channels");
  MeasurementSnapshot partialAvailable;
  setMetric(partialAvailable, 0, 500.0f, DataSource::HARDWARE, 11000);
  anomalyReport = anomalyDetector.evaluate(partialAvailable, co2History, 11000);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::NORMAL &&
         anomalyReport.pm25UgM3.status == AnomalyStatus::UNAVAILABLE &&
         anomalyReport.temperatureC.status == AnomalyStatus::UNAVAILABLE,
         "partial sensor availability is evaluated independently per metric");

  anomalyDetector.reset();
  MeasurementHistory oldBaseline;
  for (size_t i = 0; i < ANOMALY_MIN_BASELINE_SAMPLES; ++i) {
    MeasurementSnapshot sample;
    setMetric(sample, 0, 500.0f, DataSource::HARDWARE,
              10000 + static_cast<uint32_t>(i * 1000));
    oldBaseline.add(sample);
  }
  MeasurementSnapshot boundaryReading;
  setMetric(boundaryReading, 0, 500.0f, DataSource::HARDWARE, 65000);
  expect(anomalyDetector.evaluate(boundaryReading, oldBaseline, 65000).co2Ppm.status ==
             AnomalyStatus::NORMAL,
         "baseline sample at the maximum age boundary is accepted");
  anomalyDetector.reset();
  MeasurementHistory currentTimestampOnly;
  addFlatBaseline(currentTimestampOnly, 0, 500.0f, DataSource::HARDWARE, 1000, 9);
  setMetric(boundaryReading, 0, 500.0f, DataSource::HARDWARE, 10000);
  currentTimestampOnly.add(boundaryReading);
  expect(anomalyDetector.evaluate(boundaryReading, currentTimestampOnly, 10000).co2Ppm.status ==
             AnomalyStatus::INSUFFICIENT_BASELINE,
         "current reading is excluded from its own baseline");

  anomalyDetector.reset();
  MeasurementHistory wrappedHistory;
  const uint32_t wrapStart = UINT32_MAX - 9000;
  addFlatBaseline(wrappedHistory, 0, 500.0f, DataSource::HARDWARE, wrapStart);
  MeasurementSnapshot wrappedCurrent;
  setMetric(wrappedCurrent, 0, 500.0f, DataSource::HARDWARE,
            wrapStart + static_cast<uint32_t>(ANOMALY_MIN_BASELINE_SAMPLES * 1000));
  wrappedHistory.add(wrappedCurrent);
  expect(anomalyDetector.evaluate(wrappedCurrent, wrappedHistory,
                                  wrappedCurrent.co2Ppm.updatedAtMs).co2Ppm.status ==
             AnomalyStatus::NORMAL,
         "anomaly baseline ages remain correct across millis rollover");

  anomalyDetector.reset();
  MeasurementHistory gapHistory;
  addFlatBaseline(gapHistory, 0, 500.0f, DataSource::HARDWARE, 1000);
  MeasurementSnapshot gapFirst;
  setMetric(gapFirst, 0, 700.0f, DataSource::HARDWARE, 11000);
  gapHistory.add(gapFirst);
  anomalyDetector.evaluate(gapFirst, gapHistory, 11000);
  MeasurementSnapshot gapSecond;
  setMetric(gapSecond, 0, 700.0f, DataSource::HARDWARE, 26000);
  gapHistory.add(gapSecond);
  expect(anomalyDetector.evaluate(gapSecond, gapHistory, 26000).co2Ppm.status ==
             AnomalyStatus::ISOLATED,
         "a freshness-sized data gap restarts candidate confirmation");
  MeasurementSnapshot normalAfterGap;
  setMetric(normalAfterGap, 0, 500.0f, DataSource::HARDWARE, 41001);
  gapHistory.add(normalAfterGap);
  anomalyReport = anomalyDetector.evaluate(normalAfterGap, gapHistory, 41001);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::NORMAL &&
         anomalyReport.co2Ppm.kind == AnomalyKind::NONE &&
         anomalyReport.co2Ppm.consecutiveSamples == 0,
         "normal reading after a gap has no stale candidate direction or status");
  Serial.clear();
  printMetricAnomaly("CO2", "ppm", anomalyReport.co2Ppm);
  expect(Serial.output.find("direction=") == std::string::npos &&
         Serial.output.find("sustained deviation") == std::string::npos,
         "normal anomaly Serial output does not retain an old direction");

  anomalyDetector.reset();
  MeasurementHistory fiveSecondCadence;
  for (uint32_t i = 0; i < ANOMALY_MIN_BASELINE_SAMPLES; ++i) {
    MeasurementSnapshot sample;
    const uint32_t timestamp = 1000 + i * 5000;
    setMetric(sample, 0, 500.0f, DataSource::HARDWARE, timestamp);
    setMetric(sample, 2, 22.0f, DataSource::HARDWARE, timestamp);
    setMetric(sample, 3, 50.0f, DataSource::HARDWARE, timestamp);
    fiveSecondCadence.add(sample);
  }
  MeasurementSnapshot fiveSecondCurrent;
  setMetric(fiveSecondCurrent, 0, 500.0f, DataSource::HARDWARE, 51000);
  setMetric(fiveSecondCurrent, 2, 22.0f, DataSource::HARDWARE, 51000);
  setMetric(fiveSecondCurrent, 3, 50.0f, DataSource::HARDWARE, 51000);
  anomalyReport = anomalyDetector.evaluate(fiveSecondCurrent, fiveSecondCadence, 51000);
  expect(anomalyReport.co2Ppm.status == AnomalyStatus::NORMAL &&
         anomalyReport.temperatureC.status == AnomalyStatus::NORMAL &&
         anomalyReport.humidityPct.status == AnomalyStatus::NORMAL,
         "simulated five-second SCD41 and BME280 timestamps satisfy baseline requirements");

  anomalyDetector.reset();
  MeasurementHistory thirtySecondCadence;
  for (uint32_t i = 0; i < 3; ++i) {
    MeasurementSnapshot sample;
    setMetric(sample, 0, 500.0f, DataSource::HARDWARE, 1000 + i * 30000);
    thirtySecondCadence.add(sample);
  }
  MeasurementSnapshot thirtySecondCurrent;
  setMetric(thirtySecondCurrent, 0, 500.0f, DataSource::HARDWARE, 91000);
  expect(anomalyDetector.evaluate(thirtySecondCurrent, thirtySecondCadence, 91000)
             .co2Ppm.status == AnomalyStatus::INSUFFICIENT_BASELINE,
         "simulated thirty-second samples cannot satisfy the 55-second baseline window");
  MeasurementSnapshot staleThirtySecond;
  setMetric(staleThirtySecond, 0, 500.0f, DataSource::HARDWARE, 31000);
  expect(anomalyDetector.evaluate(staleThirtySecond, thirtySecondCadence, 41001).co2Ppm.status ==
             AnomalyStatus::STALE,
         "simulated thirty-second sensor interval exceeds the ten-second stale timeout");

  anomalyDetector.reset();
  MeasurementHistory pmsActiveCadence;
  for (uint32_t i = 0; i < ANOMALY_MIN_BASELINE_SAMPLES; ++i) {
    MeasurementSnapshot sample;
    setMetric(sample, 1, 12.0f, DataSource::HARDWARE, 1000 + i * 2300);
    pmsActiveCadence.add(sample);
  }
  MeasurementSnapshot pmsActiveCurrent;
  setMetric(pmsActiveCurrent, 1, 12.0f, DataSource::HARDWARE, 24000);
  anomalyReport = anomalyDetector.evaluate(pmsActiveCurrent, pmsActiveCadence, 24000);
  expect(anomalyReport.pm25UgM3.status == AnomalyStatus::NORMAL,
         "simulated PMS5003 stable-frame timestamps satisfy the baseline window");

  uint8_t pmsFrame[PMS5003_FRAME_SIZE_BYTES] = {};
  pmsFrame[6] = 0x00;
  pmsFrame[7] = 42;       // Data2: PM2.5, standard-particle field.
  pmsFrame[12] = 0x03;
  pmsFrame[13] = 0xe7;    // Data5: PM2.5, atmospheric-environment field.
  finishPms5003Frame(pmsFrame);
  uint16_t parsedPm25 = 999;
  expect(parsePms5003Frame(pmsFrame, sizeof(pmsFrame), parsedPm25) && parsedPm25 == 42,
         "PMS5003 parser maps documented Data2 standard PM2.5, not Data5");
  expect(!parsePms5003Frame(pmsFrame, sizeof(pmsFrame) - 1, parsedPm25),
         "PMS5003 parser rejects incomplete frames");
  uint8_t invalidPmsFrame[PMS5003_FRAME_SIZE_BYTES];
  memcpy(invalidPmsFrame, pmsFrame, sizeof(pmsFrame));
  invalidPmsFrame[0] = 0x00;
  expect(!parsePms5003Frame(invalidPmsFrame, sizeof(invalidPmsFrame), parsedPm25),
         "PMS5003 parser rejects invalid frame headers");
  memcpy(invalidPmsFrame, pmsFrame, sizeof(pmsFrame));
  invalidPmsFrame[3] = 27;
  expect(!parsePms5003Frame(invalidPmsFrame, sizeof(invalidPmsFrame), parsedPm25),
         "PMS5003 parser rejects invalid declared data lengths");
  memcpy(invalidPmsFrame, pmsFrame, sizeof(pmsFrame));
  invalidPmsFrame[7] ^= 0x01;
  expect(!parsePms5003Frame(invalidPmsFrame, sizeof(invalidPmsFrame), parsedPm25),
         "PMS5003 parser rejects a checksum mismatch");
  expect(!parsePms5003Frame(0, PMS5003_FRAME_SIZE_BYTES, parsedPm25),
         "PMS5003 parser rejects a null input pointer");

  std::cout << "RESULT: " << (failures == 0 ? "ALL CHECKS PASSED" : "FAILURES FOUND")
            << " (" << failures << " failed)\n";
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
