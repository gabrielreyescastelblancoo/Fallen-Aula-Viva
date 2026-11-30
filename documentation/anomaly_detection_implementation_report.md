# AulaViva anomaly detection implementation report

**Historical checkpoint:** this report describes the Session 08 implementation and its recorded 91-check result. The current configuration has since changed; consult `anomaly_detection_design.md` and `03_Software/AulaViva/Config.h` for the current thresholds. The Session 08 result below remains unchanged.

## What changed

`AnomalyDetector` is implemented as a separate C++11 module. It scans the existing bounded history and returns a per-metric report for CO2, PM2.5, temperature, and relative humidity. It does not change `MeasurementStatistics`, `SensorManager`, `AlertManager`, or their existing alert thresholds.

The detector uses fixed-size local arrays bounded by `HISTORY_CAPACITY`. It filters out invalid, non-finite, unrecognized-source, stale, duplicate-timestamp, other-source, too-old, and current-sample entries from its baseline. The baseline uses a median and median absolute deviation (MAD). PM2.5 uses changes between consecutive distinct readings. Zero MAD uses the configured absolute floor without division or an artificial epsilon.

The state machine reports an isolated candidate after one sample and a sustained deviation only after three consecutive unique samples spanning at least ten seconds. Recovery requires three unique in-band samples spanning at least ten seconds. A long measurement gap resets confirmation/recovery streaks. Simulated and hardware channels have separate state and baselines. The main loop prints detector status separately from the existing threshold alerts and identifies simulated output as example data.

At that checkpoint, the report recorded ten baseline samples, a 55,000 ms maximum baseline age, modified-score thresholds of 3.5/2.5, per-metric absolute floors, and three-sample/10-second confirmation and recovery. These were provisional project settings, not experimentally validated sensitivity values or health and safety limits. The current settings are recorded in `03_Software/AulaViva/Config.h` and `documentation/anomaly_detection_design.md`.

For PM2.5, the implementation treats `pm25UgM3` as the PMS5003 standard-data field and returns `SENSITIVITY_UNCALIBRATED` above 500 µg/m³. The current data type does not carry a field identifier, and the PMS5003 adapter is still a placeholder. The future adapter must map the selected standard-data field into `pm25UgM3`; this assumption cannot yet be verified in hardware.

## Host verification

The complete suite was run from the project root with GCC 16.2.0 (MSYS2), C++11, `-Wall -Wextra -Werror`, and the project's Arduino mock. **91 checks passed; 0 failed.** The complete output is in `04_Testing/host_test_evidence_session_08.txt`.

The suite includes all existing checks plus anomaly tests for empty/short/duplicate baselines, the age boundary, current-sample exclusion, nonzero and zero MAD, metric floors and directions, PM2.5 increase/decrease and sustained step behavior, invalid/stale/missing/unrecognized readings, simulated/hardware separation, partial availability, confirmation and recovery timing, long-gap reset, Serial labeling, and timestamp rollover.

This verifies deterministic host-side logic only. It does not verify an Arduino-ESP32 build, stack use on the selected board, sensor noise, the selected PMS5003 field, electrical behavior, or the suitability of thresholds in a classroom. No hardware has been purchased, assembled, or tested in this work, and no real sensor readings were collected.

## Remaining limitations and next steps

- The 60-snapshot ring and 55-second baseline cannot produce ten unique samples for a sensor that updates every 30 seconds. Such a channel remains at insufficient baseline; do not lower the minimum silently.
- Exact board and module versions, acquisition modes, and sensor adapters remain unconfirmed. Confirm them before wiring and implement drivers without replacing the simulation source rules.
- Collect stable readings and compare against a suitable reference before changing anomaly sensitivity. The current floors are informed by component documentation but are not end-to-end module calibration.
- Compile the sketch for the exact Arduino-ESP32 board/package after it is identified; then run staged physical tests after safe wiring review.

## Files

The new module files are `03_Software/AulaViva/AnomalyDetector.h` and `AnomalyDetector.cpp`. Configuration, main-loop reporting, the host test source/runner, the architecture and verification documents, the root and software READMEs, and the test README were updated. The evidence transcript is new at `04_Testing/host_test_evidence_session_08.txt`.
