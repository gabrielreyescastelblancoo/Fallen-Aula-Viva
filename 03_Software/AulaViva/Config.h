#pragma once
#include <Arduino.h>

constexpr bool SIMULATED_DATA = true;
constexpr uint32_t MEASUREMENT_INTERVAL_MS = 1000;
constexpr uint32_t DISPLAY_INTERVAL_MS = 500;

constexpr uint32_t HISTORY_CAPACITY = 60;
constexpr uint32_t READING_STALE_AFTER_MS = 10000;

constexpr float CO2_WARNING_PPM = 1000.0f;
constexpr float CO2_HIGH_PPM = 2000.0f;
constexpr float PM25_WARNING_UG_M3 = 25.0f;
constexpr float PM25_HIGH_UG_M3 = 100.0f;
constexpr float HUMIDITY_WARNING_PCT = 70.0f;
constexpr float HUMIDITY_HIGH_PCT = 85.0f;

constexpr float CO2_TREND_STABLE_DELTA_PPM = 50.0f;
constexpr float PM25_TREND_STABLE_DELTA_UG_M3 = 1.0f;
constexpr float TEMPERATURE_TREND_STABLE_DELTA_C = 0.2f;
constexpr float HUMIDITY_TREND_STABLE_DELTA_PCT = 1.0f;
constexpr size_t TREND_MIN_SAMPLES_PER_WINDOW = 2;

constexpr size_t ANOMALY_MIN_BASELINE_SAMPLES = 10;
constexpr uint32_t ANOMALY_BASELINE_MAX_AGE_MS = 55000;
constexpr uint32_t ANOMALY_CONFIRMATION_MS = 10000;
constexpr uint32_t ANOMALY_RECOVERY_MS = 10000;
constexpr uint8_t ANOMALY_CONFIRMATION_SAMPLES = 3;
constexpr uint8_t ANOMALY_RECOVERY_SAMPLES = 3;

constexpr float ANOMALY_MODIFIED_SCORE_THRESHOLD = 3.0f;
constexpr float ANOMALY_RECOVERY_SCORE_THRESHOLD = 1.0f;
constexpr float ANOMALY_CO2_DEVIATION_FLOOR_PPM = 20.0f;
constexpr float ANOMALY_PM25_DEVIATION_FLOOR_UG_M3 = 10.0f;
constexpr float ANOMALY_PM25_RELATIVE_FLOOR = 0.10f;
constexpr float ANOMALY_TEMPERATURE_DEVIATION_FLOOR_C = 0.5f;
constexpr float ANOMALY_HUMIDITY_DEVIATION_FLOOR_PCT = 3.0f;
constexpr float ANOMALY_PM25_STANDARD_DATA_MAX_UG_M3 = 500.0f;

constexpr float CO2_HIGH_PPM_FOR_TEST = 2000.0f;
constexpr float PM25_HIGH_UG_M3_FOR_TEST = 100.0f;
constexpr float HUMIDITY_HIGH_PCT_FOR_TEST = 85.0f;
