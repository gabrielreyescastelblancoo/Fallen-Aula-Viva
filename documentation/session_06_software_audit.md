# Session 06 software audit

## Scope reviewed

Reviewed the complete current application sketch and its software modules: `AulaViva.ino`, `Config.h`, `AppTypes.h`, `SensorManager`, the SCD41/BME280/PMS5003 interfaces and placeholders, `SimulatedSensor`, `AlertManager`, `DisplayManager`, `DataLogger`, `MeasurementHistory`, and the host test harness and runner.

## Findings before changes

1. **Cached readings could receive a new wall-clock timestamp.** The main loop copied the trusted epoch onto every currently valid field on every measurement cycle. A future driver may retain a valid last reading while waiting for its next sample, so that behavior could make an old value look newly measured. Elapsed-time timestamps were already carried by each `Reading`, but the wall-clock timestamp update did not respect them.
2. **Stale values were visible without a stale label.** `AlertManager` detects readings older than `READING_STALE_AFTER_MS`, but dashboard formatting displayed any `valid` value normally. A stale CO2 or particle value could therefore look current even while the alert text reported a sensor error.
3. **Source validation was not equally defensive in all consumers.** `makeReading()` rejects unknown `DataSource` values, but `AlertManager` accepted any non-`NONE` enum if a `Reading` was constructed or modified directly. The display also relied on `valid` alone when printing a number. Centralizing the basic reading usability check will keep malformed records out of both paths.
4. **Hardware integration remains intentionally incomplete.** All three hardware adapters return failure, and `SensorManager` does not initialize or poll them. With simulation disabled, values are cleared and sensor states remain `NOT_CONFIGURED`; there is no false hardware fallback. This is an honest safe placeholder, but it cannot yet report individual driver failures or preserve cached values from real devices.
5. **The measurement and display schedules use wrap-safe elapsed-time subtraction.** The loop uses unsigned `now - last` comparisons, which is the appropriate pattern for `millis()` wraparound. It schedules from the current time, so a delayed loop skips missed intervals instead of replaying catch-up readings. This is a reasonable lightweight policy for the present software preview.
6. **History uses a fixed-size circular buffer and copies whole snapshots.** The overwrite and newest-first indexing are simple and bounded. The main loop currently adds a snapshot each measurement cycle even when no channel is available; this can fill history with empty records in future hardware mode. It also invokes the unimplemented logger on every cycle and ignores its expected false return.
7. **Alert evaluation handles threshold, invalid and stale cases, but transition coverage was thin.** High/warning candidates take precedence over unrelated stale readings. Current thresholds are centralized and have compile-time ordering checks. Existing tests cover basic boundaries and priority but do not cover recovery, wraparound, malformed sources, partial availability, or stale display formatting.
8. **Display output is a software formatter, not an OLED driver.** `begin()` returns false and `render()` writes the preview to Serial. Formatting safely checks output capacity and handles missing values, but the selected screen geometry and physical rendering remain unknown.
9. **The host harness includes the sketch directly.** This makes Serial formatting testable without an ESP32, but it is not a native Arduino-ESP32 build and cannot validate peripheral libraries, board pin mappings, real driver timing or electrical behavior.

## Changes justified by the audit

The implementation changes for this session preserve measurement-time timestamps, make stale values visibly unavailable in the dashboard, apply the same validity/source checks in alert and display code, avoid history/log writes for entirely empty snapshots, and add regression tests for those behaviors plus alert recovery and elapsed-time wraparound. The unconfigured hardware path is also exercised to confirm that it does not return simulated readings. No pinout, sensor driver, threshold, hardware behavior or dependency was invented.

The final host suite passed 40 checks with GCC 16.2.0 (MSYS2); see `04_Testing/host_test_evidence_session_06.txt`. This does not verify hardware.

All findings about physical modules, actual sensor data, OLED rendering, current draw and wiring remain unverified because the hardware has not been purchased or assembled.
