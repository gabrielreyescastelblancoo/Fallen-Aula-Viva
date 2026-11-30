# PART B session record

## Files in this session
The software notes are in `03_Software/software_architecture.md` and `03_Software/README.md`. The Arduino sketch and supporting modules are in `03_Software/AulaViva/`. The future verification procedures are in `04_Testing/software_verification_guide.md`.

## How the software is organized
Each reading carries its value, validity, update time and source. Demonstration values are enabled by default and marked as simulated. Each sensor has a separate adapter, but the adapters are placeholders until the actual board and module details are known. The main loop uses `millis()` for scheduling. Alert settings are configurable project values, not universal health thresholds. The display and microSD are not configured for physical modules yet.

## Library references
The official Sensirion Arduino example was checked for SCD4x method names. The Adafruit BME280 header was checked for `begin`, `readTemperature` and `readHumidity`; the SSD1306 example was checked for its display setup calls. No PMS5003 parser was selected because the exact serial protocol and electrical interface have not been confirmed.

## Current limits
The sketch has not been compiled. Sensor drivers are not implemented, and no hardware tests have been run. The exact ESP32 model and pins, breakout voltages, OLED geometry and interface, PMS5003 serial details, LED wiring, clock and microSD module are still open questions.

## How to read the code
Start with `AppTypes.h`. A `Reading` stores its value, whether it is valid, its source and update time. `SimulatedSensor.h` provides example values for interface work. `SensorManager` coordinates readings; `AlertManager` checks settings; `DisplayManager` prepares screen content; and `AulaViva.ino` schedules the loop. Change the example values only as examples. A future sensor adapter should mark data as hardware-derived only after successful initialization and reading. Add pin assignments only after checking the selected board.

## Next steps
Identify the board and modules, check their documentation and schematics, and select the matching Arduino board package. Compile the sketch for that target. Hardware checks can follow when the parts and safe connections are confirmed.
