#pragma once

#include "MeasurementHistory.h"

enum class AnomalyStatus : uint8_t {
  NOT_EVALUATED,
  INSUFFICIENT_BASELINE,
  SENSITIVITY_UNCALIBRATED,
  NORMAL,
  ISOLATED,
  SUSTAINED,
  INVALID,
  UNAVAILABLE,
  STALE
};

enum class AnomalyKind : uint8_t {
  NONE,
  LOW_LEVEL,
  HIGH_LEVEL,
  RAPID_DECREASE,
  RAPID_INCREASE
};

struct MetricAnomaly {
  AnomalyStatus status = AnomalyStatus::NOT_EVALUATED;
  AnomalyKind kind = AnomalyKind::NONE;
  DataSource source = DataSource::NONE;
  float observedValue = NAN;
  float baselineMedian = NAN;
  float deviationScore = NAN;
  uint8_t consecutiveSamples = 0;
};

struct AnomalyReport {
  MetricAnomaly co2Ppm;
  MetricAnomaly pm25UgM3;
  MetricAnomaly temperatureC;
  MetricAnomaly humidityPct;
};

class AnomalyDetector {
 public:
  AnomalyDetector();

  AnomalyReport evaluate(const MeasurementSnapshot& current,
                         const MeasurementHistory& history,
                         uint32_t nowMs);
  void reset();

 private:
  struct ChannelState {
    bool hasLastTimestamp;
    uint32_t lastTimestamp;
    AnomalyStatus lastStatus;
    AnomalyKind lastKind;
    float lastBaselineMedian;
    bool active;
    bool sustained;
    AnomalyKind kind;
    uint8_t candidateCount;
    uint32_t candidateStartedAt;
    uint8_t recoveryCount;
    uint32_t recoveryStartedAt;
    float frozenMedian;
    float frozenMad;
  };

  ChannelState states_[4][2];
};

const char* anomalyStatusName(AnomalyStatus status);
const char* anomalyKindName(AnomalyKind kind);
void printMetricAnomaly(const char* label, const char* unit, const MetricAnomaly& anomaly);
