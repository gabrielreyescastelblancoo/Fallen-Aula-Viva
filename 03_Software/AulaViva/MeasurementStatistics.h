#pragma once

#include "AppTypes.h"
#include "MeasurementHistory.h"

enum class TrendDirection : uint8_t {
  INSUFFICIENT_DATA,
  INCREASING,
  DECREASING,
  STABLE
};

struct MetricStatistics {
  float average = NAN;
  float minimum = NAN;
  float maximum = NAN;
  float trendDelta = NAN;
  size_t validSamples = 0;
  size_t excludedSamples = 0;
  size_t unavailableSamples = 0;
  TrendDirection trend = TrendDirection::INSUFFICIENT_DATA;
};

struct SourceStatistics {
  MetricStatistics co2Ppm;
  MetricStatistics temperatureC;
  MetricStatistics humidityPct;
  MetricStatistics pm25UgM3;
};

struct StatisticsReport {
  size_t historySnapshots = 0;
  SourceStatistics simulated;
  SourceStatistics hardware;
};

class MeasurementStatistics {
 public:
  static StatisticsReport analyze(const MeasurementHistory& history, uint32_t nowMs,
                                  uint32_t staleAfterMs);
};

const char* trendName(TrendDirection trend);
