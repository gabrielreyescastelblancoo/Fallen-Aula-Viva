# Software verification guide

Paths below are relative to the repository root unless stated otherwise. The host test setup is in `tests/README.md`; it needs desktop `g++` or `clang++`. The tests exercise legacy sketch modules with a small Arduino substitute. They do not compile the active PlatformIO firmware or validate physical hardware.

The latest host runner execution is recorded in `04_Testing/host_test_evidence_session_10.txt`: 112 checks passed and 0 failed. It uses GCC 16.2.0 (MSYS2), C++11, `-Wall -Wextra -Werror`, and an Arduino substitute. It verifies host-side software only; it is not an ESP32-targeted build or a physical hardware test. No hardware tests have been performed.

| Check | What it covers | Result here |
|---|---|---|
| Simulation and sensor mode | Changing, clearly sourced example readings; unconfigured hardware stays unavailable | Passed in host suite. |
| History | Stores 60 latest snapshots, retrieves newest first and rejects invalid indexes | Passed in host suite. |
| Statistics | Empty and one-sample histories; averages, minima, maxima, quality counts, source separation and duplicate sample handling | Passed in host suite. |
| Trend | Increasing, decreasing, stable and insufficient-data cases | Passed in host suite. |
| Validation and timestamps | Rejects invalid values/sources; fresh readings receive trusted time while cached readings keep their original timestamp | Passed in host suite. |
| Alerts | Exact warning/high boundaries, invalid/stale readings, priority, partial availability, recovery and `millis()` wraparound | Passed in host suite. |
| Dashboard | Units, missing values, stale label and source identification | Passed in host suite. |
| Main-loop timing and Serial output | Measurement interval, wraparound, sensor statuses and simulation label | Passed in host suite. |
| Anomaly detection | Baseline warm-up/age, source separation, robust deviation gates, PM2.5 changes, invalid/stale/missing inputs, confirmation, recovery, reversal and wraparound | Passed in the Session 10 host suite. |
| Session 10 corrections | Rejected-reading provenance, reversal restart, stale-direction clearing, generated cadence timestamps and PMS5003 Data2 frame parsing | See the Session 10 evidence transcript; cadence records are software fixtures only. |
| ESP32 compile | PlatformIO `esp32dev` build for `03_Software/AulaViva/Firmware` | Attempted with the pinned `espressif32@6.12.0` platform. Windows error 623 stopped the build while launching the Xtensa compiler, before compilation or linking. No RAM/Flash result is available. The host GCC run does not count as an ESP32 build. |
| Physical sensors and OLED | Electrical communication and actual measurements | Not performed; hardware is unconfirmed and unassembled. |

To repeat the host checks, run `tests\\run_host_tests.ps1` from PowerShell at the project root with `g++` or `clang++` available on PATH. They compile the legacy sketch modules, not the PlatformIO target. The saved result is in `04_Testing/host_test_evidence_session_10.txt`. The active PlatformIO build command and error details are in `../FINAL_DIGITAL_HANDOFF.md`. Physical checks remain pending until the parts and wiring are verified.
