# Software projects

The repository contains two separate firmware codebases. Use the PlatformIO project for the active ESP32 firmware. The Arduino sketch is a legacy, host-tested software model and is not the PlatformIO source tree.

## Active ESP32 firmware

The PlatformIO project is in `AulaViva/Firmware`, environment `esp32dev`. From the repository root:

```powershell
pio run -e esp32dev -d .\03_Software\AulaViva\Firmware
```

The source includes SCD41 and BME280 acquisition, PMS5003 UART parsing, environmental status and alerts, a display manager, an HTTP API, and BLE notifications. I2C is configured on GPIO 21/22; PMS5003 UART uses GPIO 17/16. These assignments and driver paths have not been tested on physical hardware.

The last recorded build stopped before compilation when Windows returned error 623 while launching the pinned Xtensa compiler. See [the digital handoff](../FINAL_DIGITAL_HANDOFF.md) and `../04_Testing/Final_Validation_2026-11-24_185759/` for the build log and diagnosis.

Wi-Fi is optional. To enable it, copy `AulaViva/Firmware/include/WifiSecrets.h.example` to `AulaViva/Firmware/include/WifiSecrets.h` and set credentials locally. The real file is excluded by `.gitignore`. Without it, the firmware disables Wi-Fi reconnection and logs that credentials are missing.

## Legacy Arduino sketch

`AulaViva/AulaViva.ino` and its supporting modules form a separate sketch. It defaults to labeled simulated readings and includes the host-tested history, statistics, threshold alerts, and anomaly detector. Its sensor adapters are placeholders; turning simulation off does not enable real sensors. The host C++ suite compiles these modules with an Arduino mock, not the active PlatformIO source tree.

The sketch's module boundaries and behavior are described in [software architecture](software_architecture.md). Run the host and Dashboard checks from the repository root with:

```powershell
.\tests\run_host_tests.ps1
node --test tests\dashboard_api.test.cjs
node --check .\03_Software\AulaViva\Dashboard\script.js
```

The recorded results and their limits are listed in `../FINAL_DIGITAL_HANDOFF.md`. No physical hardware validation has been performed.
