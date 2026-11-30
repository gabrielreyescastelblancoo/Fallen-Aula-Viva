# Host-side software checks

The host harness in `tests/host/test_aulaviva.cpp` exercises the C++ helpers and modules in the legacy sketch at `03_Software/AulaViva/`. It uses a small `Arduino.h` substitute for time and Serial output. It does not compile the separate PlatformIO firmware in `03_Software/AulaViva/Firmware`, or test electrical behavior or sensor accuracy.

From PowerShell at the project root, run:

```powershell
.\tests\run_host_tests.ps1
```

The script looks for `g++` or `clang++`, compiles the application pieces and test harness as C++11 with `-Wall -Wextra -Werror`, then runs the resulting executable. It returns an explanatory error if neither compiler is installed. The executable is placed in the system temporary folder.

The suite covers:

- Simulated value changes and source labels, ring-buffer overwrite and lookup behavior, rolling statistics, and trends.
- Reading validation for source, range, epoch, age, and partial sensor availability; alert thresholds and recovery.
- Dashboard and Serial formatting, plus main-loop scheduling.
- Anomaly detection with source-separated baselines, PM2.5 change checks, quality exclusions, confirmation and recovery states, stale data, timer rollover, gaps, and reversals.
- Simulated cadence fixtures and PMS5003 frame validation, including PM field selection.

The Dashboard/API contract has a separate Node test suite. From the repository root, run `node --test tests/dashboard_api.test.cjs`. The 2026-11-29 run passed all 9 tests. Check Dashboard JavaScript syntax with `node --check .\03_Software\AulaViva\Dashboard\script.js`.

## Recorded host result

`../04_Testing/host_test_evidence_session_10.txt` is a saved Session 10 run, not the 2026-11-29 rerun. Current test results and the active PlatformIO build status are in `../FINAL_DIGITAL_HANDOFF.md`. Host checks use an Arduino mock and do not compile for ESP32 or test sensor communication, wiring, logic levels, power, the OLED, or measurement accuracy. Cadence cases use generated timestamps, not physical sensor measurements. No physical hardware was tested.
