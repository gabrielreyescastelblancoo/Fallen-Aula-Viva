# AulaViva hardware integration research

This report looks at how the planned ESP32, SCD41, BME280, PMS5003 and SSD1306 could connect to the software already in `03_Software/AulaViva/`. It is a desk review only. The parts have not been confirmed as purchased, and no wiring or hardware test has taken place. "ESP32 DevKit", BME280 boards, and SSD1306 modules refer to many different products; check labels and schematics before applying any of the details below.

**Session 11 update:** the DevKit references in this earlier integration study are not the current controller plan. AulaViva needs a participant-designed ESP32 PCB. Whether that PCB may use an ESP32-WROOM module, and whether sensor/display breakouts are acceptable peripherals, requires written Fallen confirmation.

## What the current software expects

`Scd41Sensor`, `Bme280Sensor` and `Pms5003Sensor` each expose `begin()` and `poll()` methods, but their `.cpp` files currently return `false`. `SensorManager` owns one instance of each adapter and has separate `SensorState` fields. In example mode it calls `SimulatedSensor` and returns. In hardware mode it currently leaves all readings unavailable; it does not call sensor adapters yet.

A future `begin()` should initialize each sensor independently and store its result in that sensor's state. One failure should not prevent other sensors from starting. In `update()`, each ready adapter should be polled independently. Successful values should be passed through `makeReading()` with limits supported by the exact sensor and marked `HARDWARE`; failed, non-finite or out-of-range values should remain invalid. Hardware mode must never fall back to example data.

The snapshot has only one temperature field and one humidity field, while both SCD41 and BME280 can report them. For the first integration, use the BME280 as AulaViva's displayed temperature/humidity source and use the SCD41 primarily for CO2. The SCD41's T/RH values can be retained for diagnostics but should not silently overwrite the BME280 values. If that policy changes, update the data model and interface deliberately.

## Interface and library findings

| Part | Interface and software path | Library/API notes |
|---|---|---|
| SCD41 | I2C, address 0x62. The sensor updates in periodic mode every 5 s; the adapter should check data-ready before reading. | Sensirion's Arduino library is `Sensirion I2C SCD4X`; it supports SCD41 and depends on Sensirion Core. The current API uses `SensirionI2cScd4x`, `begin(Wire, SCD41_I2C_ADDR_62)`, `startPeriodicMeasurement()`, `getDataReadyStatus(bool&)`, and `readMeasurement(...)`. The official examples include SCD43, so confirm the SCD41 methods and behavior against the matching API docs. |
| BME280 | I2C or SPI at chip level; I2C addresses commonly 0x76/0x77, selected through SDO. | Adafruit's `Adafruit BME280 Library` supports I2C via `begin(address, &Wire)`, with `readTemperature()` and `readHumidity()`. It requires `Adafruit Unified Sensor`. Confirm the actual chip is BME280, not BMP280. |
| PMS5003 | UART serial. The Plantower V2.3 manual lists active output by default, 9600 baud, no parity, one stop bit, a 32-byte frame starting `0x42 0x4D`, and a checksum. PM2.5 standard-data field is distinct from atmospheric-environment PM2.5 field. | No Arduino library is selected. A small parser can be written against the verified manual: synchronize on the header, check frame length and checksum, then select and name the intended PM2.5 field. The exact metric must be decided and documented. |
| SSD1306 OLED | Controller may be connected by I2C or SPI. The address, dimensions and module wiring depend on the board. | Adafruit `Adafruit SSD1306` with `Adafruit GFX` is a maintained option. Its constructor takes display width/height; `begin()` takes the power mode and I2C address and reports allocation/init success. Do not instantiate a physical display until the module's dimensions and interface are confirmed. |

## Power and logic-level review

| Part | Chip/module power facts from documentation | ESP32 compatibility notes |
|---|---|---|
| ESP32 DevKit | Exact board and regulator are unknown; use that board's schematic and pinout for supply limits. | ESP32 GPIO is a 3.3 V domain. Espressif's ESP32 datasheet gives input limits tied to VDD; do not connect a possible 5 V signal to GPIO. Board variants also differ in usable pins and USB-UART routing. |
| SCD41 | Sensor VDD is 2.4–5.5 V. At 3.3 V, periodic-mode average current is about 15 mA and peak supply current is about 175 mA typical / 205 mA maximum in the datasheet table. VDD and VDDH must be at the same voltage; Sensirion recommends a low-noise supply able to handle peaks. | Powering the bare sensor at 3.3 V and pulling I2C up to 3.3 V aligns with ESP32 logic in principle. A breakout may use a different regulator or pull-up rail; inspect its schematic. Do not infer I/O voltage from the supply range. |
| BME280 | Bare chip VDD 1.71–3.6 V and VDDIO 1.2–3.6 V. The breakout may regulate or shift levels. | Direct 3.3 V logic is compatible at chip level when supplied within limits. Verify breakout pull-ups; ensure SDA/SCL are not pulled to 5 V. |
| PMS5003 | The Plantower manual lists 4.5–5.5 V supply (5 V typical) and active current up to 100 mA. It specifies 3.3 V TTL UART pins. | The documented PMS5003 UART levels are suitable in principle for 3.3 V ESP32 GPIO, but confirm the exact module/revision and any carrier-board circuitry. Power the fan from an appropriately rated supply rail, never from a GPIO. |
| SSD1306 OLED | The controller IC is not the whole module. Supply and current depend on its display panel, regulator and breakout design. | Check the complete module's schematic and pull-up voltage. Do not connect a 5 V-pulled I2C module to the ESP32 until its level shifting is verified. |

The total supply cannot be selected from these chip figures alone. It must account for the specific ESP32 board and its radio current peaks, SCD41 peaks, PMS5003 fan, OLED, wiring loss and any regulator. Grounds must share a reference. Do not tie separate rails together unless the module documentation says to do so.

## Preliminary connection table

| Signal group | Proposed relationship | Details still to confirm |
|---|---|---|
| Shared I2C | ESP32 I2C SDA/SCL to SCD41, BME280 and an I2C OLED module | Actual board pins; module interfaces; 3.3 V pull-up rail and combined pull-up resistance; bus speed/capacitance; addresses. Candidate addresses are SCD41 `0x62`, BME280 `0x76` or `0x77`, and OLED often `0x3C` or `0x3D`. |
| PMS5003 UART | Sensor TX to ESP32 UART RX. ESP32 TX to sensor RX only if host commands/sleep control are needed. | Exact connector orientation and pin numbering; confirm module supply and 3.3 V serial levels; select an available hardware UART that does not conflict with USB/programming. No GPIO numbers are assigned. |
| PMS5003 supply | Verified regulated 5 V rail to sensor VCC; common ground | Supply transient/peak capacity, cable drop and exact module revision. The 5 V requirement applies to the PMS5003 sensor module described in its manual, not automatically to other breakouts. |
| OLED SPI alternative | If the chosen display is SPI, use its documented SCLK, MOSI, CS, D/C and reset connections | Module pinout, voltage, ESP32 pin availability and shared SPI arrangements. No pins selected. |

The listed I2C addresses appear distinct, but an address scan and each board's documentation are still needed once the exact units exist. Multiple breakouts may each add pull-ups. Check their voltage rail and total resistance; do not leave parallel pull-ups to 5 V.

## How adapters should work with SensorManager

`SensorManager::begin()` should, only in hardware mode, call `begin()` for each adapter and record `READY` or `ERROR`/`NOT_CONFIGURED` independently. Simulation mode remains unchanged. `SensorManager::update()` should call `poll()` only for adapters that initialized successfully, independently of the others. Pass each returned number through the central `makeReading()` path, using verified valid ranges and the current `millis()` time. The hardware source tag is assigned only on a successful reading.

`Scd41Sensor` owns the Sensirion driver and its periodic-measurement/data-ready sequence. `Bme280Sensor` owns the Adafruit BME280 object and selected I2C address. `Pms5003Sensor` owns the UART reference and frame parser; no pin or baud setting belongs in a generic adapter until the board and device are confirmed. `DisplayManager` stays separate from acquisition and consumes a snapshot. A display bus error must not mark sensor measurements invalid. `DataLogger` can consume the completed snapshot later; microSD remains optional.

## Safe sequence before wiring and testing

1. Read the markings on the available boards/modules and identify exact manufacturers, revisions and breakout products.
2. Obtain each exact schematic/manual. Confirm supply, logic levels, connector orientation, I2C/SPI/UART interface and current requirements.
3. Identify the ESP32 board variant and its pin restrictions; make a pin plan only then. Check that the selected pins leave programming and required peripherals available.
4. Check the power budget and whether level translation is needed. Inspect every I2C pull-up rail before sharing the bus.
5. Integrate one device at a time, starting with an ESP32-only build and then isolated bus checks. Never test all modules together first.
6. Initialize each sensor adapter independently, record errors, and check values/freshness before enabling combined display and alerts.
7. Integrate the OLED after confirming geometry/address/interface; then add logging only if a microSD module is selected.
8. Compare readings with suitable references and document conditions before drawing conclusions. No calibration or validation has been performed yet.

## Open questions

- Which ESP32 board and chip variant are available, and what pins are exposed?
- Are the planned parts owned, and what exact breakout revisions are they?
- Is the SCD41 bare or on a breakout, and what are its pull-up and regulator details?
- Which BME280 breakout/address is present?
- Which SSD1306 module dimensions, interface and voltage arrangement will be used?
- Does the PMS5003 match the referenced manual, and which PM2.5 frame field should AulaViva report?
- What power source will support the ESP32 and sensor peaks?
- Should the BME280 supply the canonical temperature/RH values while SCD41 T/RH is diagnostic only?
- Which UART and I2C pins can be used after the exact board is identified?

## Sources

- [Sensirion SCD4x datasheet](https://sensirion.com/media/documents/48C4B7FB/64C134E7/Sensirion_SCD4x_Datasheet.pdf)
- [Sensirion SCD4x Arduino library](https://github.com/Sensirion/arduino-i2c-scd4x)
- [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf)
- [Adafruit BME280 Arduino library](https://github.com/adafruit/Adafruit_BME280_Library)
- [Plantower PMS5003 V2.3 manual (Plantower document hosted by Adafruit)](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf)
- [Espressif ESP32 datasheet](https://documentation.espressif.com/esp32_datasheet_en.html)
- [Adafruit SSD1306 library and examples](https://github.com/adafruit/Adafruit_SSD1306)
- [Adafruit GFX library](https://github.com/adafruit/Adafruit-GFX-Library)
