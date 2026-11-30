# Session 06 software integration readiness

## Session 06 record

This file records the Session 06 result. Session 07 adds a separate rolling statistics module; see `documentation/session_07_development_report.md` for the current follow-up.

## Current architecture

The Arduino sketch owns the measurement and display schedules. `SensorManager` selects clearly labeled simulation or hardware mode. Each measurement is represented by independent `Reading` values with validity, source, elapsed-time timestamp and optional epoch timestamp. The alert manager evaluates usable, fresh CO2, PM2.5 and humidity readings. Dashboard formatting and Serial output show source and sensor status. Recent snapshots are held in a fixed 60-entry RAM history; the data logger remains an unimplemented optional interface.

## Modules reviewed

The audit covered the main loop and configuration, shared reading types, SensorManager, SCD41/BME280/PMS5003 adapter interfaces and placeholders, changing simulated readings, alert logic, dashboard formatter, RAM history, optional logger, Arduino host mock, test harness and PowerShell runner. Findings are recorded in `documentation/session_06_software_audit.md`.

## Improvements made

- Added shared checks for finite readings and recognized sources, and used them in alert and display handling.
- Attached trusted wall-clock time only when a reading has a new elapsed-time stamp compared with its previous sample. A cached reading keeps its original sample time.
- Marked stale readings in both the dashboard preview and Serial status; the dashboard hides the old numeric value instead of making it look current.
- Added a runtime-selectable SensorManager simulation flag with the project setting as its default. The unconfigured hardware path returns unavailable readings and never falls back to simulation.
- Advanced a sequence number in that unconfigured path and kept empty snapshots out of RAM history and the logger.
- Kept the existing thresholds and sensor adapters unchanged in purpose. No sensor libraries, pin assignments or physical driver behavior were added.

## Tests added and result

The existing host test suite was preserved and expanded from 23 to 40 checks. New checks cover fresh versus cached timestamps, empty and partial snapshots, unconfigured hardware mode without simulated fallback, stale dashboard behavior, rejection of malformed sources, partial sensor alert behavior and recovery, alert freshness across `millis()` wraparound, measurement scheduling, Serial stale status and loop scheduling across wraparound.

The complete suite was run from the project root with GCC 16.2.0 (MSYS2), using the existing runner's C++11, `-Wall -Wextra -Werror` build. Result: **40 passed, 0 failed**. The full output is saved in `04_Testing/host_test_evidence_session_06.txt`.

These tests run on the host with an Arduino mock. They do not prove compatibility with an Arduino-ESP32 core or board, and they do not test any physical sensor, display, wire, power supply or enclosure.

## Known limitations

- The three hardware adapters still return failure; SensorManager does not initialize or poll actual sensors.
- No automated test can currently inject a failure from an implemented hardware driver because those drivers are still placeholders. The new unconfigured-hardware test checks only that unavailable hardware produces no simulated values.
- The display manager formats a Serial preview. There is no OLED library integration or physical layout check.
- The logger returns false and has no persistent storage implementation. RAM history is cleared on reset and contains up to 60 snapshots.
- Freshness still uses the current shared 10-second setting. It must be adjusted if a slower acquisition mode, such as the SCD41 low-power cadence, is selected.
- `getTrustedEpoch()` returns false because no clock is selected. Calendar timestamps are therefore not currently available.
- No native ESP32-targeted compilation was run. The exact board and Arduino-ESP32 build target are not confirmed.

## Work before physical integration

1. Identify the exact ESP32 board and each sensor/display breakout, including revisions, schematics, supply/logic levels, addresses and connectors.
2. Finalize power rails and safe common-ground/level-compatibility details from the actual module documentation before wiring.
3. Select board pins and configure I2C/UART only after the board and modules are identified.
4. Implement and independently test each hardware adapter, including initialization failure, fresh-data timing, invalid frames/values and stale behavior.
5. Align acquisition intervals, per-reading freshness windows, RAM history cadence and alert behavior with the selected modes.
6. Compile with the exact Arduino-ESP32 board package and required libraries, then follow the staged hardware integration plan. Record each physical result only after it is observed.

## Dependencies and assumptions

No new dependency was added. Future integration is expected to use the documented Sensirion SCD4X and Sensirion Core libraries, Adafruit BME280 with Adafruit Unified Sensor, and Adafruit SSD1306 with Adafruit GFX if the exact modules match those choices. No PMS5003 parser library has been selected. Verify library APIs against the installed versions during hardware integration.

Still unconfirmed: ownership and exact model of every board/module, ESP32 pinout and regulator capability, breakout pull-up/level-shifting circuits, OLED resolution/interface, PMS5003 connector and PM2.5 field selection, final supply, RTC/time source, microSD module, and whether wireless will be enabled.
