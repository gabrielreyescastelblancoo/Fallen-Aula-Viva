#include "MeasurementStatistics.h"
#include "Config.h"
#include <math.h>

namespace {
enum class Metric : uint8_t { CO2, TEMPERATURE, HUMIDITY, PM25 };

const Reading& readingFor(const MeasurementSnapshot& snapshot, Metric metric) {
  switch (metric) {
    case Metric::CO2: return snapshot.co2Ppm;
    case Metric::TEMPERATURE: return snapshot.temperatureC;
    case Metric::HUMIDITY: return snapshot.humidityPct;
    case Metric::PM25: return snapshot.pm25UgM3;
  }
  return snapshot.co2Ppm;
}

void calculateTrend(MetricStatistics& result, const float* newestFirst,
                    float stableDelta) {
  const size_t samplesPerWindow = result.validSamples / 2;
  if (samplesPerWindow < TREND_MIN_SAMPLES_PER_WINDOW) return;

  double recentTotal = 0.0;
  double olderTotal = 0.0;
  for (size_t i = 0; i < samplesPerWindow; ++i) {
    recentTotal += newestFirst[i];
    olderTotal += newestFirst[result.validSamples - samplesPerWindow + i];
  }

  const double delta = (recentTotal - olderTotal) / samplesPerWindow;
  result.trendDelta = static_cast<float>(delta);
  if (delta > stableDelta) result.trend = TrendDirection::INCREASING;
  else if (delta < -stableDelta) result.trend = TrendDirection::DECREASING;
  else result.trend = TrendDirection::STABLE;
}

MetricStatistics calculateMetric(const MeasurementHistory& history, DataSource source,
                                 Metric metric, uint32_t nowMs, uint32_t staleAfterMs,
                                 float stableDelta) {
  MetricStatistics result;
  float acceptedValues[HISTORY_CAPACITY];
  uint32_t acceptedTimestamps[HISTORY_CAPACITY];
  double total = 0.0;

  for (size_t i = 0; i < history.size(); ++i) {
    MeasurementSnapshot sample;
    if (!history.getRecent(i, sample)) continue;

    const Reading& reading = readingFor(sample, metric);
    if (!isUsableReading(reading)) {
      ++result.unavailableSamples;
      continue;
    }
    if (reading.source != source ||
        static_cast<uint32_t>(nowMs - reading.updatedAtMs) > staleAfterMs) {
      ++result.excludedSamples;
      continue;
    }

    bool duplicateTimestamp = false;
    for (size_t accepted = 0; accepted < result.validSamples; ++accepted) {
      if (acceptedTimestamps[accepted] == reading.updatedAtMs) {
        duplicateTimestamp = true;
        break;
      }
    }
    if (duplicateTimestamp) {
      ++result.excludedSamples;
      continue;
    }

    if (result.validSamples == 0) {
      result.minimum = reading.value;
      result.maximum = reading.value;
    } else {
      if (reading.value < result.minimum) result.minimum = reading.value;
      if (reading.value > result.maximum) result.maximum = reading.value;
    }
    total += reading.value;
    acceptedValues[result.validSamples] = reading.value;
    acceptedTimestamps[result.validSamples] = reading.updatedAtMs;
    ++result.validSamples;
  }

  if (result.validSamples > 0) {
    result.average = static_cast<float>(total / result.validSamples);
    calculateTrend(result, acceptedValues, stableDelta);
  }
  return result;
}

SourceStatistics calculateSource(const MeasurementHistory& history, DataSource source,
                                 uint32_t nowMs, uint32_t staleAfterMs) {
  SourceStatistics result;
  result.co2Ppm = calculateMetric(history, source, Metric::CO2, nowMs, staleAfterMs,
                                  CO2_TREND_STABLE_DELTA_PPM);
  result.temperatureC = calculateMetric(history, source, Metric::TEMPERATURE, nowMs,
                                         staleAfterMs, TEMPERATURE_TREND_STABLE_DELTA_C);
  result.humidityPct = calculateMetric(history, source, Metric::HUMIDITY, nowMs,
                                       staleAfterMs, HUMIDITY_TREND_STABLE_DELTA_PCT);
  result.pm25UgM3 = calculateMetric(history, source, Metric::PM25, nowMs, staleAfterMs,
                                    PM25_TREND_STABLE_DELTA_UG_M3);
  return result;
}
}

StatisticsReport MeasurementStatistics::analyze(const MeasurementHistory& history,
                                                 uint32_t nowMs,
                                                 uint32_t staleAfterMs) {
  StatisticsReport report;
  report.historySnapshots = history.size();
  report.simulated = calculateSource(history, DataSource::SIMULATED, nowMs, staleAfterMs);
  report.hardware = calculateSource(history, DataSource::HARDWARE, nowMs, staleAfterMs);
  return report;
}

const char* trendName(TrendDirection trend) {
  switch (trend) {
    case TrendDirection::INCREASING: return "INCREASING";
    case TrendDirection::DECREASING: return "DECREASING";
    case TrendDirection::STABLE: return "STABLE";
    case TrendDirection::INSUFFICIENT_DATA: return "INSUFFICIENT DATA";
  }
  return "INSUFFICIENT DATA";
}
