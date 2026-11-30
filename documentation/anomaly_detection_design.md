# Anomaly detector: current design

`AnomalyDetector` is implemented in the legacy sketch at `03_Software/AulaViva/AnomalyDetector.cpp`. It runs separately from `AlertManager` and `MeasurementStatistics`. The active PlatformIO firmware does not include this detector. The host C++ tests exercise the legacy implementation with simulated data; no sensor noise or classroom sensitivity has been measured.

## Inputs and baseline

The detector evaluates CO₂, PM2.5, temperature, and relative humidity. Each metric has separate state for `SIMULATED` and `HARDWARE` sources. It accepts only usable, finite readings with a recognized source; CO₂ and PM2.5 must be nonnegative, and relative humidity must be between 0 and 100%. Unavailable, invalid, stale, or unsupported-sensitivity readings are reported as data-quality states, not anomalies.

For each current reading, the detector selects up to 60 prior snapshots from the same source and metric. It excludes the current timestamp, duplicate timestamps, invalid values, readings more than 55 seconds old, and— for PM2.5—values above 500 µg/m³. At least 10 distinct prior readings are required. The current reading is stale when its age exceeds the shared 10-second `READING_STALE_AFTER_MS` limit. Re-evaluating the same timestamp returns the previous state and does not advance the detector.

CO₂, temperature, and humidity use the baseline median and median absolute deviation (MAD). The reported modified score is `0.6745 × deviation / MAD` when MAD is nonzero. A candidate requires an absolute deviation greater than both the metric floor and the configured MAD-based threshold, effectively the larger of the floor and `3.0 × 1.4826 × MAD`.

PM2.5 uses the change between consecutive distinct readings. It compares that change with the median and MAD of prior same-source changes. The absolute change floor is the larger of 10 µg/m³ and 10% of the baseline median. A value above 500 µg/m³ returns `SENSITIVITY_UNCALIBRATED`, matching the configured standard-data range limit; it is not extrapolated.

## Settings

The current values are defined in `03_Software/AulaViva/Config.h`:

| Setting | Current value |
|---|---:|
| Minimum baseline | 10 distinct readings |
| Maximum age of a baseline reading | 55,000 ms |
| Current reading stale timeout | 10,000 ms |
| Candidate modified-score threshold | 3.0 |
| Recovery modified-score threshold | 1.0 |
| CO₂ deviation floor | 20 ppm |
| PM2.5 deviation floor | max(10 µg/m³, 10% of baseline median) |
| Temperature deviation floor | 0.5 °C |
| Relative-humidity deviation floor | 3 percentage points |
| Candidate confirmation | 3 distinct readings spanning at least 10 seconds |
| Recovery confirmation | 3 distinct readings spanning at least 10 seconds |

The per-metric floors were informed by component datasheets, but they are not calibrations of the selected breakout boards or the assembled monitor. The PMS5003 manual's consistency limits are not a measurement of temporal noise. Treat all settings as provisional software parameters, not health or safety limits.

## State behavior

- The first candidate sample is reported as `ISOLATED`. Three consecutive distinct candidates spanning at least 10 seconds are required for `SUSTAINED`.
- For level metrics, direction is `LOW_LEVEL` or `HIGH_LEVEL`. For PM2.5, the first-difference direction is `RAPID_DECREASE` or `RAPID_INCREASE`.
- While an event is active, the detector freezes its baseline so a sustained step is not immediately absorbed into the rolling reference. If a sustained event reverses direction, the new direction starts an isolated candidate with a fresh confirmation interval.
- A sustained event recovers after three distinct readings return within the inner recovery band and span at least 10 seconds. For PM2.5, recovery checks the level against the frozen baseline.
- A gap greater than the stale timeout clears unfinished candidate and recovery counts. Missing time does not count as confirmation or recovery. A sustained state remains recorded until fresh readings satisfy recovery.
- `reset()` clears all metric/source state. Anomaly results are reported separately from threshold alerts and do not imply a cause, sensor fault, prediction, or health classification.

## Limits and verification

The legacy sketch's normal simulation loop updates once per second, while the SCD41's documented normal periodic mode updates about every five seconds. Ten readings in a 55-second baseline can fit that cadence in generated tests. A roughly 30-second low-power SCD41 mode cannot supply ten readings within that window and also conflicts with the current 10-second stale timeout. Revisit history capacity, baseline age, and stale limits together if a slower mode is selected.

The latest recorded complete host suite passed 112 checks (`04_Testing/host_test_evidence_session_10.txt`). It includes anomaly baseline, age, duplicate timestamp, source separation, deviation floors, PM2.5 change, invalid/stale input, confirmation, reversal, recovery, gaps, and timer rollover cases. It verifies deterministic host logic only. The active PlatformIO build did not complete, and the detector's sensitivity, runtime, stack use, and behavior with actual sensors remain unverified.

The earlier [Session 08 implementation report](anomaly_detection_implementation_report.md) records the 91-check result and settings at that historical checkpoint. Current settings are in `Config.h`; historical test results are unchanged.

References: [NIST/SEMATECH outlier detection](https://itl.nist.gov/div898/handbook/eda/section3/eda35h.htm), [Sensirion SCD4x datasheet](https://sensirion.com/media/documents/E0F04247/631EF271/CD_DS_SCD40_SCD41_Datasheet_D1.pdf), [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf), and [Plantower PMS5003 V2.3 manual](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf).
