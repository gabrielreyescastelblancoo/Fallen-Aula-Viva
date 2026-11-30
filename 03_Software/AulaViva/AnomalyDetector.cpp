#include "AnomalyDetector.h"
#include "Config.h"

namespace {
enum MetricIndex : uint8_t { CO2_INDEX, PM25_INDEX, TEMPERATURE_INDEX, HUMIDITY_INDEX };
enum SourceIndex : uint8_t { SIMULATED_INDEX, HARDWARE_INDEX };

const Reading& metricReading(const MeasurementSnapshot& snapshot, MetricIndex metric) {
  switch (metric) {
    case CO2_INDEX: return snapshot.co2Ppm;
    case PM25_INDEX: return snapshot.pm25UgM3;
    case TEMPERATURE_INDEX: return snapshot.temperatureC;
    case HUMIDITY_INDEX: return snapshot.humidityPct;
  }
  return snapshot.co2Ppm;
}

bool validMetricValue(float value, MetricIndex metric) {
  if (!isfinite(value)) return false;
  if (metric == CO2_INDEX || metric == PM25_INDEX) return value >= 0.0f;
  if (metric == HUMIDITY_INDEX) return value >= 0.0f && value <= 100.0f;
  return true;
}

bool sourceIndex(DataSource source, SourceIndex& index) {
  if (source == DataSource::SIMULATED) { index = SIMULATED_INDEX; return true; }
  if (source == DataSource::HARDWARE) { index = HARDWARE_INDEX; return true; }
  return false;
}

void insertionSort(float* values, size_t count) {
  for (size_t i = 1; i < count; ++i) {
    const float value = values[i];
    size_t j = i;
    while (j > 0 && values[j - 1] > value) {
      values[j] = values[j - 1];
      --j;
    }
    values[j] = value;
  }
}

float medianOfSorted(const float* values, size_t count) {
  if (count == 0) return NAN;
  const size_t middle = count / 2;
  if ((count % 2) != 0) return values[middle];
  return (values[middle - 1] + values[middle]) * 0.5f;
}

float median(float* values, size_t count) {
  insertionSort(values, count);
  return medianOfSorted(values, count);
}

float medianAbsoluteDeviation(const float* sortedValues, size_t count, float center,
                              float* scratch) {
  for (size_t i = 0; i < count; ++i) scratch[i] = fabsf(sortedValues[i] - center);
  return median(scratch, count);
}

float metricFloor(MetricIndex metric, float baselineMedian) {
  switch (metric) {
    case CO2_INDEX: return ANOMALY_CO2_DEVIATION_FLOOR_PPM;
    case PM25_INDEX:
      return fmaxf(ANOMALY_PM25_DEVIATION_FLOOR_UG_M3,
                   fabsf(baselineMedian) * ANOMALY_PM25_RELATIVE_FLOOR);
    case TEMPERATURE_INDEX: return ANOMALY_TEMPERATURE_DEVIATION_FLOOR_C;
    case HUMIDITY_INDEX: return ANOMALY_HUMIDITY_DEVIATION_FLOOR_PCT;
  }
  return NAN;
}

float scaledMad(float mad) { return 1.4826f * mad; }

MetricAnomaly qualityResult(const Reading& reading, AnomalyStatus status) {
  MetricAnomaly result;
  result.status = status;
  result.source = isRecognizedDataSource(reading.source) ? reading.source : DataSource::NONE;
  if (isfinite(reading.value)) result.observedValue = reading.value;
  return result;
}

}

AnomalyDetector::AnomalyDetector() { reset(); }

void AnomalyDetector::reset() {
  for (size_t metric = 0; metric < 4; ++metric) {
    for (size_t source = 0; source < 2; ++source) {
      ChannelState& state = states_[metric][source];
      state.hasLastTimestamp = false;
      state.lastTimestamp = 0;
      state.lastStatus = AnomalyStatus::NOT_EVALUATED;
      state.lastKind = AnomalyKind::NONE;
      state.lastBaselineMedian = NAN;
      state.active = false;
      state.sustained = false;
      state.kind = AnomalyKind::NONE;
      state.candidateCount = 0;
      state.candidateStartedAt = 0;
      state.recoveryCount = 0;
      state.recoveryStartedAt = 0;
      state.frozenMedian = NAN;
      state.frozenMad = NAN;
    }
  }
}

AnomalyReport AnomalyDetector::evaluate(const MeasurementSnapshot& current,
                                       const MeasurementHistory& history,
                                       uint32_t nowMs) {
  AnomalyReport report;
  const MetricIndex metrics[] = {CO2_INDEX, PM25_INDEX, TEMPERATURE_INDEX, HUMIDITY_INDEX};
  MetricAnomaly* results[] = {&report.co2Ppm, &report.pm25UgM3,
                              &report.temperatureC, &report.humidityPct};

  for (size_t m = 0; m < 4; ++m) {
    const MetricIndex metric = metrics[m];
    const Reading& reading = metricReading(current, metric);
    MetricAnomaly& result = *results[m];
    if (reading.source == DataSource::NONE && !reading.valid && !isfinite(reading.value)) {
      result = qualityResult(reading, AnomalyStatus::UNAVAILABLE);
      continue;
    }
    SourceIndex source;
    if (!reading.valid || !isfinite(reading.value) || !sourceIndex(reading.source, source) ||
        !validMetricValue(reading.value, metric)) {
      result = qualityResult(reading, AnomalyStatus::INVALID);
      continue;
    }
    result.source = reading.source;
    result.observedValue = reading.value;
    if ((uint32_t)(nowMs - reading.updatedAtMs) > READING_STALE_AFTER_MS) {
      result.status = AnomalyStatus::STALE;
      continue;
    }
    if (metric == PM25_INDEX && reading.value > ANOMALY_PM25_STANDARD_DATA_MAX_UG_M3) {
      result.status = AnomalyStatus::SENSITIVITY_UNCALIBRATED;
      continue;
    }

    ChannelState& state = states_[metric][source];
    if (state.hasLastTimestamp && reading.updatedAtMs == state.lastTimestamp) {
      result.status = state.lastStatus;
      result.kind = state.lastKind;
      result.consecutiveSamples = state.candidateCount;
      result.baselineMedian = state.lastBaselineMedian;
      continue;
    }
    if (state.hasLastTimestamp &&
        (uint32_t)(reading.updatedAtMs - state.lastTimestamp) > READING_STALE_AFTER_MS) {
      state.candidateCount = 0;
      state.recoveryCount = 0;
      state.active = state.sustained;
      if (!state.sustained) {
        state.kind = AnomalyKind::NONE;
        state.candidateStartedAt = 0;
        state.frozenMedian = NAN;
        state.frozenMad = NAN;
      }
    }

    float values[HISTORY_CAPACITY];
    uint32_t ages[HISTORY_CAPACITY];
    size_t count = 0;
    for (size_t i = 0; i < history.size() && count < HISTORY_CAPACITY; ++i) {
      MeasurementSnapshot sample;
      if (!history.getRecent(i, sample)) continue;
      const Reading& prior = metricReading(sample, metric);
      if (!isUsableReading(prior) || prior.source != reading.source ||
          !validMetricValue(prior.value, metric) || prior.updatedAtMs == reading.updatedAtMs) continue;
      const uint32_t age = (uint32_t)(reading.updatedAtMs - prior.updatedAtMs);
      if (age == 0 || age > ANOMALY_BASELINE_MAX_AGE_MS) continue;
      bool duplicate = false;
      for (size_t j = 0; j < count; ++j) {
        if (ages[j] == age) { duplicate = true; break; }
      }
      if (duplicate) continue;
      if (metric == PM25_INDEX && prior.value > ANOMALY_PM25_STANDARD_DATA_MAX_UG_M3) continue;
      values[count] = prior.value;
      ages[count] = age;
      ++count;
    }
    if (count < ANOMALY_MIN_BASELINE_SAMPLES) {
      result.status = AnomalyStatus::INSUFFICIENT_BASELINE;
      result.kind = state.active ? state.kind : AnomalyKind::NONE;
      result.consecutiveSamples = state.candidateCount;
      state.lastStatus = result.status;
      state.lastKind = result.kind;
      state.lastBaselineMedian = NAN;
      continue;
    }

    state.hasLastTimestamp = true;
    state.lastTimestamp = reading.updatedAtMs;

    // Sort pairs by age descending to place baseline observations oldest to newest.
    for (size_t i = 1; i < count; ++i) {
      const float value = values[i];
      const uint32_t age = ages[i];
      size_t j = i;
      while (j > 0 && ages[j - 1] < age) {
        values[j] = values[j - 1];
        ages[j] = ages[j - 1];
        --j;
      }
      values[j] = value;
      ages[j] = age;
    }

    float sortedValues[HISTORY_CAPACITY];
    float scratch[HISTORY_CAPACITY];
    for (size_t i = 0; i < count; ++i) sortedValues[i] = values[i];
    insertionSort(sortedValues, count);
    const float rollingMedian = medianOfSorted(sortedValues, count);
    const float rollingMad = medianAbsoluteDeviation(sortedValues, count, rollingMedian, scratch);
    float baselineMedian = state.active ? state.frozenMedian : rollingMedian;
    float baselineMad = state.active ? state.frozenMad : rollingMad;
    result.baselineMedian = baselineMedian;

    float observedDelta = 0.0f;
    float deltaMedian = 0.0f;
    float deltaMad = 0.0f;
    if (metric == PM25_INDEX) {
      // Values are ordered oldest to newest; the last entry is the latest prior sample.
      observedDelta = reading.value - values[count - 1];
      float deltas[HISTORY_CAPACITY];
      size_t deltaCount = 0;
      for (size_t i = 1; i < count; ++i) deltas[deltaCount++] = values[i] - values[i - 1];
      if (deltaCount == 0) {
        result.status = AnomalyStatus::INSUFFICIENT_BASELINE;
        state.lastStatus = result.status;
        state.lastKind = AnomalyKind::NONE;
        state.lastBaselineMedian = rollingMedian;
        continue;
      }
      deltaMedian = median(deltas, deltaCount);
      deltaMad = medianAbsoluteDeviation(deltas, deltaCount, deltaMedian, scratch);
    }

    const float valueDeviation = reading.value - baselineMedian;
    const float valueFloor = metricFloor(metric, baselineMedian);
    const float valueScale = scaledMad(baselineMad);
    const float outerValueThreshold = fmaxf(valueFloor,
        ANOMALY_MODIFIED_SCORE_THRESHOLD * valueScale);
    const float innerValueThreshold = fmaxf(valueFloor,
        ANOMALY_RECOVERY_SCORE_THRESHOLD * valueScale);
    const float scoreMad = metric == PM25_INDEX ? deltaMad : baselineMad;
    const float scoreDeviation = metric == PM25_INDEX ? observedDelta - deltaMedian : valueDeviation;
    const float scoreScale = scaledMad(scoreMad);
    result.deviationScore = scoreMad > 0.0f ? (0.6745f * scoreDeviation / scoreMad) : NAN;

    AnomalyKind candidateKind = AnomalyKind::NONE;
    if (metric == PM25_INDEX) {
      const float deltaFloor = valueFloor;
      const float deltaThreshold = fmaxf(deltaFloor,
          ANOMALY_MODIFIED_SCORE_THRESHOLD * scoreScale);
      if (fabsf(scoreDeviation) > deltaThreshold)
        candidateKind = scoreDeviation > 0.0f ? AnomalyKind::RAPID_INCREASE : AnomalyKind::RAPID_DECREASE;
    } else if (fabsf(valueDeviation) > outerValueThreshold) {
      candidateKind = valueDeviation > 0.0f ? AnomalyKind::HIGH_LEVEL : AnomalyKind::LOW_LEVEL;
    }

    if (state.sustained && candidateKind != AnomalyKind::NONE &&
        candidateKind != state.kind) {
      // A reversal starts from scratch; confirmation from the prior event is discarded.
      state.sustained = false;
      state.active = true;
      state.kind = candidateKind;
      state.candidateCount = 1;
      state.candidateStartedAt = reading.updatedAtMs;
      state.recoveryCount = 0;
      state.recoveryStartedAt = 0;
      state.frozenMedian = rollingMedian;
      state.frozenMad = rollingMad;
      baselineMedian = state.frozenMedian;
      result.baselineMedian = baselineMedian;
    } else if (state.sustained) {
      const bool recovered = metric == PM25_INDEX
          ? fabsf(valueDeviation) <= innerValueThreshold
          : fabsf(valueDeviation) <= innerValueThreshold;
      if (recovered) {
        if (state.recoveryCount == 0) state.recoveryStartedAt = reading.updatedAtMs;
        if (state.recoveryCount < 255) ++state.recoveryCount;
        if (state.recoveryCount >= ANOMALY_RECOVERY_SAMPLES &&
            (uint32_t)(reading.updatedAtMs - state.recoveryStartedAt) >= ANOMALY_RECOVERY_MS) {
          state.sustained = false;
          state.active = false;
          state.kind = AnomalyKind::NONE;
          state.candidateCount = 0;
          state.recoveryCount = 0;
        }
      } else {
        state.recoveryCount = 0;
      }
    } else if (!state.active) {
      if (candidateKind != AnomalyKind::NONE) {
        state.active = true;
        state.kind = candidateKind;
        state.candidateCount = 1;
        state.candidateStartedAt = reading.updatedAtMs;
        state.frozenMedian = rollingMedian;
        state.frozenMad = rollingMad;
        baselineMedian = state.frozenMedian;
        result.baselineMedian = baselineMedian;
      }
    } else {
      bool continues = false;
      if (metric == PM25_INDEX) {
        const float frozenDeviation = reading.value - state.frozenMedian;
        const float frozenThreshold = fmaxf(valueFloor,
            ANOMALY_MODIFIED_SCORE_THRESHOLD * scaledMad(state.frozenMad));
        continues = ((state.kind == AnomalyKind::RAPID_INCREASE && frozenDeviation > frozenThreshold) ||
                     (state.kind == AnomalyKind::RAPID_DECREASE && frozenDeviation < -frozenThreshold));
      } else {
        continues = candidateKind == state.kind;
      }
      if (continues) {
        if (state.candidateCount < 255) ++state.candidateCount;
        if (state.candidateCount >= ANOMALY_CONFIRMATION_SAMPLES &&
            (uint32_t)(reading.updatedAtMs - state.candidateStartedAt) >= ANOMALY_CONFIRMATION_MS)
          state.sustained = true;
      } else {
        state.recoveryCount = 0;
        if (candidateKind != AnomalyKind::NONE) {
          state.active = true;
          state.kind = candidateKind;
          state.candidateCount = 1;
          state.candidateStartedAt = reading.updatedAtMs;
          state.frozenMedian = rollingMedian;
          state.frozenMad = rollingMad;
        } else {
          state.active = false;
          state.kind = AnomalyKind::NONE;
          state.candidateCount = 0;
        }
      }
    }

    result.kind = state.kind;
    result.consecutiveSamples = state.candidateCount;
    result.status = state.sustained ? AnomalyStatus::SUSTAINED :
                    state.active ? AnomalyStatus::ISOLATED : AnomalyStatus::NORMAL;
    state.lastStatus = result.status;
    state.lastKind = result.kind;
    state.lastBaselineMedian = result.baselineMedian;
  }
  return report;
}

const char* anomalyStatusName(AnomalyStatus status) {
  switch (status) {
    case AnomalyStatus::NOT_EVALUATED: return "not evaluated";
    case AnomalyStatus::INSUFFICIENT_BASELINE: return "insufficient baseline";
    case AnomalyStatus::SENSITIVITY_UNCALIBRATED: return "sensitivity uncalibrated";
    case AnomalyStatus::NORMAL: return "normal";
    case AnomalyStatus::ISOLATED: return "isolated deviation";
    case AnomalyStatus::SUSTAINED: return "sustained deviation";
    case AnomalyStatus::INVALID: return "invalid reading";
    case AnomalyStatus::UNAVAILABLE: return "unavailable";
    case AnomalyStatus::STALE: return "stale";
  }
  return "unknown";
}

const char* anomalyKindName(AnomalyKind kind) {
  switch (kind) {
    case AnomalyKind::NONE: return "none";
    case AnomalyKind::LOW_LEVEL: return "low level";
    case AnomalyKind::HIGH_LEVEL: return "high level";
    case AnomalyKind::RAPID_DECREASE: return "rapid decrease";
    case AnomalyKind::RAPID_INCREASE: return "rapid increase";
  }
  return "unknown";
}

void printMetricAnomaly(const char* label, const char* unit, const MetricAnomaly& anomaly) {
  if (!label || !unit) return;
  Serial.printf("%s %s", label, anomalyStatusName(anomaly.status));
  if (anomaly.kind != AnomalyKind::NONE && anomaly.status != AnomalyStatus::NORMAL) {
    Serial.printf(" direction=%s", anomalyKindName(anomaly.kind));
  }
  if (anomaly.status != AnomalyStatus::NORMAL && anomaly.status != AnomalyStatus::UNAVAILABLE) {
    Serial.printf(" score=%.2f baseline=%.2f",
                  isfinite(anomaly.deviationScore) ? anomaly.deviationScore : 0.0f,
                  isfinite(anomaly.baselineMedian) ? anomaly.baselineMedian : 0.0f);
    Serial.printf(" observed=%0.1f %s", anomaly.observedValue, unit);
  }
  Serial.println("");
}
