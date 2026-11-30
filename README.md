# AulaViva

AulaViva is an indoor air-quality monitoring project built around an ESP32 and external sensor modules. Readings are intended to be available to a browser dashboard and other clients over Wi-Fi and Bluetooth. The repository includes the firmware, dashboard, and KiCad PCB design; the hardware has not been assembled or physically tested.

## Active ESP32 firmware

The active PlatformIO project is `03_Software/AulaViva/Firmware`, environment `esp32dev`. It contains SCD41 and BME280 acquisition, PMS5003 UART frame handling, environmental status and alert logic, a display manager, an HTTP API, and BLE notifications. Its configured I2C pins are GPIO 21/22; PMS5003 UART RX/TX use GPIO 17/16. These interfaces have not been validated on hardware.

Build from the repository root in PowerShell:

```powershell
pio run -e esp32dev -d .\03_Software\AulaViva\Firmware
```

The latest build attempt, on 2026-11-29, stopped before compilation because PlatformIO could not access its global lock and cache. A direct launch of the pinned compiler on 2026-11-24 had failed with Windows error 623. No firmware has compiled or linked successfully; see [the digital handoff](FINAL_DIGITAL_HANDOFF.md) for the recorded details.

Wi-Fi is optional. To enable it, copy `03_Software/AulaViva/Firmware/include/WifiSecrets.h.example` to `include/WifiSecrets.h` in that firmware folder and add credentials locally. The real file is ignored by Git. Without it, Wi-Fi reconnect attempts are disabled.

## Legacy sketch and host tests

`03_Software/AulaViva/AulaViva.ino` is a separate legacy sketch. It defaults to clearly labeled simulation and includes the host-tested measurement history, statistics, threshold alerts, anomaly detector, and PMS5003 frame parser. Its sensor adapters are placeholders; disabling simulation does not enable hardware acquisition. The host C++ suite compiles this legacy code with an Arduino mock, not the active PlatformIO tree.

Run the software checks from the repository root:

```powershell
.\tests\run_host_tests.ps1
node --test tests\dashboard_api.test.cjs
node --check .\03_Software\AulaViva\Dashboard\script.js
```

The software checks were run on 2026-11-29: 112 host checks and 9 API tests passed, and the Dashboard syntax check passed. They do not verify an ESP32 build, physical sensors, electrical behavior, display rendering, or measurement accuracy.

On Windows, clone into a short path such as `C:\src\AulaViva`. Some deeply nested manufacturing paths exceed the default Windows Git path limit. In this existing checkout, use `git -c core.longpaths=true add -n -A` to preview files for a commit.

## Project folders

- `01_Research/` — component and power research.
- `02_Design/` — target architecture, interfaces, acquisition, and enclosure plans.
- `03_Software/` — PlatformIO firmware, legacy sketch, Dashboard, and software notes.
- `04_Hardware/` — KiCad projects and existing manufacturing outputs.
- `04_Testing/` — verification procedures and recorded results.
- `tests/` — host C++ and Dashboard API test suites.
- `documentation/` — dated engineering reviews and implementation records.

See `03_Software/software_architecture.md` for the distinction between the firmware trees and `04_Hardware/KiCad/AulaViva_Custom_PCB_WORKING/README.md` for the current PCB validation status. No physical hardware tests have been performed.

## License

The AulaViva project is licensed under the MIT License; see [LICENSE](LICENSE). Third-party components and files remain subject to their respective licenses.
