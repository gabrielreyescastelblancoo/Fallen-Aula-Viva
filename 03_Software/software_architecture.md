# Software architecture

The repository contains two independent firmware implementations. `AulaViva/Firmware` is the active PlatformIO target. `AulaViva/AulaViva.ino` is a legacy Arduino sketch whose logic is exercised by the host C++ tests. Do not treat behavior in one tree as proof that the other has been built or tested.

## Active PlatformIO firmware

`Firmware/src/main.cpp` runs the PMS5003 UART parser and connectivity/server handlers in the main loop. Every five seconds it updates environmental sensors, processes the available data, and refreshes system status and display output.

`SensorManager.cpp` initializes and updates the SCD41 over I2C, the BME280 over I2C, and the PMS5003 over UART2. The configured I2C pins are GPIO 21/22; PMS5003 UART RX/TX use GPIO 17/16. Sensor states and per-measurement timestamps are stored in `EnvironmentalData`. The code validates finite values and sensor-specific ranges, expires stale readings, retries some failed devices, and keeps one sensor's failure separate from the others. These paths have not been verified on assembled hardware.

`AulaViva.cpp` builds the environmental JSON and serves `GET /api/environment`. It returns HTTP 200 when at least one measurement is valid, 503 when none is valid, and 404 for unknown paths. Missing measurement values are JSON `null`; `measurement_age_ms` reports age in milliseconds or `-1` when a value is unavailable. The payload includes sensor states and Wi-Fi connection state. `BLECommunication.cpp` publishes the same measurement, status, age, and Wi-Fi fields as JSON notifications when a client is connected and the payload fits the negotiated notification size.

`EnvironmentalAnalysis` currently flags temperature below 10 °C or above 35 °C. `EnvironmentalAlerts` counts nine configured data fields and reports no-data, partial-data, normal, or warning status. Gas and distance fields are part of that model but are not supplied by the current sensor manager, so the aggregate status can remain partial while supported sensors are working. These software thresholds are not health or safety limits.

Wi-Fi credentials are read from the local `WifiSecrets.h` file when present. If credentials are absent, Wi-Fi reconnect attempts remain disabled. The example file is `Firmware/include/WifiSecrets.h.example`; keep real credentials out of versioned files.

The active PlatformIO build has not completed: Windows error 623 prevents the pinned Xtensa compiler from launching. No compile, link, RAM, or Flash result is available. See the [digital handoff](../FINAL_DIGITAL_HANDOFF.md).

## Legacy Arduino sketch and host-tested modules

The legacy sketch in `AulaViva/` defaults to `SIMULATED_DATA = true`. `SensorManager` separates simulated readings from an unconfigured hardware mode, which returns unavailable values rather than substituting simulation. The legacy SCD41, BME280, and PMS5003 adapters remain placeholders.

The sketch stores up to 60 combined snapshots in RAM. `Reading` values keep validity, source, elapsed-time timestamps, and optional epoch time. The optional logger does not write persistent files. `MeasurementStatistics` reports source-separated summaries and descriptive trends. `AlertManager` applies project threshold settings and freshness rules. `AnomalyDetector` screens same-source readings with a rolling median/MAD baseline and PM2.5 first differences. It reports isolated and sustained statistical deviations separately from threshold alerts; it does not classify health or safety risk. `Pms5003FrameParser` validates complete 32-byte frames and extracts the Data2 standard PM2.5 field.

The host suite compiles these legacy modules with an Arduino mock using C++11. It does not compile the PlatformIO firmware or validate sensors, wiring, display hardware, power, or measurement accuracy. See `tests/README.md` and `04_Testing/host_test_evidence_session_10.txt`.
