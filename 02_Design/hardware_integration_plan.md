# AulaViva hardware integration plan

## Purpose and current status

This plan sets out how the planned ESP32, SCD41, BME280, PMS5003 and SSD1306 display can be introduced and checked one at a time, then together. It builds on `01_Research/hardware_integration_research.md`, `02_Design/system_architecture.md` and `02_Design/electronic_connections.md`.

**Status:** the project now has a working KiCad motherboard built around an ESP32-WROOM-32E candidate. The working schematic and firmware assign I2C to GPIO 21/22 and PMS5003 UART to GPIO 17/16. Formal Fallen approval of the WROOM-based board and the selected peripheral modules is not recorded. See `04_Hardware/KiCad/AulaViva_Custom_PCB_WORKING/README.md` for the current CAD check status.

This document records the integration checks still needed for the selected modules. No assembled hardware, wiring checks, or physical sensor measurements are recorded. Although the current schematic and PlatformIO source contain provisional pin assignments, they do not confirm that the chosen modules, cable assemblies, or electrical levels have been physically verified.

The active PlatformIO source implements SCD41 and BME280 acquisition and PMS5003 UART frame parsing. The separate legacy sketch keeps its hardware adapters as placeholders and is the target of the host C++ suite. Neither implementation has been physically tested. Hardware mode must report unavailable readings; it must not substitute simulated values.

## Intended data path

```mermaid
flowchart LR
    SCD[SCD41<br/>CO2 and diagnostic T/RH] -->|I2C| ESP[ESP32<br/>SensorManager and validation]
    BME[BME280<br/>temperature and RH] -->|I2C| ESP
    OLED[SSD1306 module<br/>dashboard and status] <-->|I2C, if module supports it| ESP
    PMS[PMS5003<br/>PM data frames] -->|UART TX to ESP32 RX| ESP
    ESP --> DATA[Validated measurement snapshot]
    DATA --> UI[Display and alert evaluation]
    DATA --> HISTORY[In-memory history]
```

The BME280 remains the planned source for the displayed temperature and relative humidity. The SCD41 is primarily used for CO2; its temperature and humidity can be kept as diagnostics without silently replacing BME280 values. The PMS5003 reports particle data, not CO2. The software parser selects Data2, the standard PM2.5 field, for the display data path; confirm that the selected module follows the cited manual and preserve the field name and units in later integration.

## Integration order

Do not start by connecting the complete system. Identify the exact parts and verify each power and interface detail first. Then add one device at a time so a fault can be traced to a small part of the system.

| Stage | Work and objective | Evidence to record before continuing |
|---|---|---|
| 0. Identify the hardware | Record markings, manufacturer, full board/module names and revisions. Obtain the matching schematics, pinouts and manuals. Check whether each sensor is a bare chip, breakout or carrier module. | A hardware inventory with exact identifiers, supply requirements, logic levels, interfaces, connector pinouts and document links. No wiring until this information is available. |
| 1. ESP32 alone | Confirm that the exact board can be powered and programmed using its documented input and a data-capable USB cable. Check its exposed pins, boot restrictions, regulator limits and available peripherals. | Successful upload and serial startup for a minimal board-only sketch, with board model and toolchain settings recorded. This is a future physical test, not yet done. |
| 2. Power plan | Calculate the supply budget using the selected board and module documentation. Include ESP32 radio activity, SCD41 peak demand, PMS5003 active demand, display load and regulator limits. Decide which rails will be used and how grounds are referenced. | A documented power arrangement with supply ratings supported by the exact module documents. Do not derive a complete-system rating from sensor-chip figures alone. |
| 3. I2C bus baseline | With the ESP32 and the first confirmed I2C device only, check the bus and run an address scan. Verify its pull-up voltage and address. Add other I2C devices one by one. | Expected device address appears reliably; no bus voltage exceeds the ESP32-compatible range; combined pull-ups and bus operation are acceptable. |
| 4. SCD41 | Initialize the SCD41 adapter independently. Start the supported measurement mode, respect the sensor's update interval, check data-ready status and retrieve CO2. Treat its T/RH as diagnostics unless the data model is deliberately changed. | Initialization result, address response, fresh measurement behavior, units and error behavior. Compare only with a suitable reference if validation is intended; do not treat a plausible reading alone as calibration. |
| 5. BME280 | Initialize the BME280 independently using the confirmed chip, interface and I2C address. Check temperature and humidity separately; pressure can be recorded for diagnostics or left unused. | Initialization result, identified address/chip, finite and plausible software values, and handling of communication errors. Confirm that the part is BME280 rather than BMP280 before expecting humidity. |
| 6. OLED | Confirm the complete display module's controller, geometry, interface, address, supply and logic circuitry. Initialize it independently and show a small known text/layout before adding live readings. | Successful initialization, readable text at the confirmed geometry, and a defined response if the display is absent. A controller datasheet alone does not confirm the assembled module's power requirements. |
| 7. PMS5003 | Verify the exact module and cable pinout. Supply the sensor from an appropriate documented rail, then receive UART frames with the confirmed serial configuration. Integrate the frame, length and checksum parser before using values. | Repeated valid frames, confirmation of Data2 standard PM2.5 mapping and units, freshness behavior, and graceful handling of corrupted or missing frames. Do not assume a carrier matches the sensor manual. |
| 8. Combined system | Combine the verified modules, run them concurrently and check for I2C or UART interference, power dips, stale values and independent error reporting. Exercise display and alert behavior with valid and missing readings. | Logs showing each module's independent state, timestamps/freshness, valid-source tags, combined power stability and clear error behavior. These results must be recorded only after tests are actually run. |

At every stage, power down before changing connections. Check for shorts and verify rail voltages before attaching ESP32 GPIO. Use the module's documentation to establish safe signal and supply levels. If an expected check fails, isolate the last device added and re-check its orientation, supply, ground, interface and configuration before proceeding.

## I2C bus plan

The SCD41, BME280 and OLED can share SDA and SCL only if the selected OLED is an I2C module, addresses do not conflict, and all bus electrical requirements are compatible.

- The SCD41 sensor uses I2C address `0x62` and provides periodic measurements. Its datasheet lists a 2.4–5.5 V sensor supply range, approximately 15 mA average current and up to 205 mA maximum supply current. These are sensor specifications; a breakout may have different input requirements or additional circuitry. Confirm its pull-up rail and power design separately.
- The BME280 chip supports I2C and SPI. Its chip-level VDD range is 1.71–3.6 V and VDDIO range is 1.2–3.6 V. Common I2C addresses are `0x76` or `0x77`, selected through SDO on the chip or module. A breakout may regulate or shift signals; verify the selected board.
- An SSD1306 controller can be used with several interfaces, including I2C and SPI. Its datasheet does not specify the power and logic behavior of a complete display breakout. The module's interface, resolution, address, pull-ups and voltage handling must be checked from its own documentation.
- The nominal addresses listed above are distinct, but the actual addresses depend on the modules. Scan the bus after each addition and verify the address against that module's documentation.
- I2C lines are open-drain and need pull-ups. Check whether each breakout has pull-ups, what voltage they connect to, and their combined resistance. Do not allow a module to pull SDA or SCL to 5 V when connected directly to ESP32 GPIO.
- Select an I2C clock rate supported by every selected device and module, after reviewing their documentation. Avoid treating the maximum speed of one chip as a guaranteed bus speed for the complete assembly.
- Decide which device supplies the canonical temperature and humidity fields. Current project planning uses the BME280 for those displayed fields and keeps SCD41 T/RH as separate diagnostics.

This plan does not allocate I2C pins. The current design uses GPIO 21/22, as recorded in the working KiCad project and `03_Software/AulaViva/Firmware/include/HardwareConfig.h`. Verify those assignments against the exact module and board revisions, including any boot, flash, or PSRAM restrictions.

## PMS5003 UART plan

The Plantower PMS5003 V2.3 manual describes an active serial stream at 9600 baud, no parity and one stop bit, using 32-byte frames. The documented sensor supply is 4.5–5.5 V with active current up to 100 mA, while its serial interface uses 3.3 V TTL levels. These values apply to the sensor described in that manual; confirm the exact module revision and any carrier-board circuitry before relying on them.

For receive-only operation, the conceptual data path is PMS5003 TX to an ESP32 UART RX. Connect ESP32 TX to sensor RX only if the firmware will send commands, such as control or sleep commands. Check the exact connector's keying, orientation and pin numbering rather than relying on wire colors. The sensor fan needs a suitable supply rail and must not be powered through a GPIO.

The active PlatformIO source synchronizes to the frame header, checks length and checksum, and extracts the manual's Data2 standard PM2.5 field. The legacy host-tested parser does the same. The current firmware assigns PMS5003 UART RX/TX to GPIO 17/16. Confirm that the actual module follows the cited V2.3 protocol and that its connector pinout and signal levels match before wiring. The UART mapping must also be checked against the final board and programming/debug interfaces.

## Power, logic and grounding

The ESP32 GPIO domain is 3.3 V. Never infer signal compatibility from a module's supply label. A breakout powered from 5 V may or may not shift its logic, and a bare sensor's supply range says nothing by itself about a carrier board's pull-ups or outputs. Check each exact schematic or datasheet for input/output logic levels and maximum pin ratings. Add level translation only where those documents show it is required.

The SCD41 peak-current requirement and PMS5003 fan load make the supply arrangement an important design item. Include the selected ESP32 module/chip and radio current, custom-board regulator losses, each breakout's conversion losses, the OLED and wiring drop in the final budget. Do not assume that any chosen regulator can supply all attached modules without checking its limits. Confirm that grounds are connected to provide a common signal reference whenever devices on separate supplies exchange I2C or UART signals. This does not mean that separate positive supply rails should be tied together; only make rail connections that the selected module documentation supports.

## Information to confirm from physical modules

Before wiring, record the following for each actual item:

- ESP32 board name, chip/module variant, revision, schematic, exposed pins, USB connector, power-input method, regulator limits and pin restrictions.
- SCD41 identity and whether it is bare or on a breakout; module supply input, regulator, I2C pull-up rail, current requirements and sensor orientation/air access.
- BME280 identity (not BMP280), breakout schematic, supply input, logic levels, I2C address selection and pull-up arrangement.
- PMS5003 model/revision, matching manual, connector pitch/key/orientation/pinout, cable inclusion, supply input, serial levels and confirmation that the selected Data2 standard PM2.5 field is suitable for the intended display.
- OLED controller, pixel dimensions, I2C or SPI interface, address or interface jumpers, connector/pinout, reset needs, supply and logic levels, and any I2C pull-ups.
- Power source and distribution method, available current, regulator capabilities, cable/connectors and whether devices share one rail or separate rails.
- Required jumper ends, soldered or unsoldered headers, breadboard fit and any need for soldering or level shifting.

All these details are currently unconfirmed. Do not create a final pinout or order a cable based only on a generic product name or appearance.

## Future test objectives

These are planned tests; none has been performed because the hardware is not available.

| Test | Objective | Pass evidence to collect |
|---|---|---|
| ESP32 board | Verify the exact board can boot, accept a firmware upload and provide serial output. | Board identity and settings recorded; upload and serial startup observed without unexpected resets. |
| Power and logic | Verify each rail and signal level against the exact board/module documentation before connecting all signals. | Measured rail voltages, confirmed common reference, and no out-of-range GPIO signal. Record instrument and conditions. |
| I2C scan | Confirm each attached I2C module acknowledges at its documented address without disrupting other devices. | Address scan result after every device addition; pull-up and bus configuration documented. |
| SCD41 | Verify driver initialization, measurement startup, data-ready handling and CO2 retrieval. | Successful communication, fresh result with units, and a repeatable error state when the sensor is absent or communication fails. |
| BME280 | Verify chip detection and temperature/humidity reads from the confirmed BME280. | Correct identity/address, finite values and error handling. Do not infer accuracy from this communication check. |
| OLED | Verify initialization and layout at the selected resolution/interface. | Text and dashboard fit and render; missing-display handling works. |
| PMS5003 UART | Verify serial configuration, frame synchronization, checksum and Data2 standard PM2.5 field mapping. | Multiple valid frames and deliberate rejection of corrupted/incomplete data. Confirm the selected module matches the manual and that Data2 units are carried through the hardware adapter. |
| Combined operation | Verify independent sensor polling, display updates, data freshness, alert logic and power stability with all selected modules. | Recorded per-device states and readings, no misleading fallback to simulation, no repeated bus/parser errors, and no unexpected resets. |

A successful communication test only confirms that the component responds. Sensor accuracy, environmental representativeness, calibration and classroom suitability require separate comparison and validation work.

## References

- [Espressif ESP32 Series datasheet](https://documentation.espressif.com/esp32_datasheet_en.html) — chip interfaces, GPIO and electrical limits; the exact ESP32 chip/module and custom-board circuit still need to be selected.
- [Sensirion SCD4x datasheet](https://sensirion.com/media/documents/48C4B7FB/64C134E7/Sensirion_SCD4x_Datasheet.pdf) and [SCD41 product page](https://sensirion.com/products/catalog/SCD41) — sensing interface, supply and current specifications.
- [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf) — chip supply, interface and address details.
- [Plantower PMS5003 V2.3 manual hosted by Adafruit](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf) — sensor supply, UART levels, frame format and connector pin definitions.
- [SSD1306 controller datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf) and [Adafruit monochrome OLED module guidance](https://learn.adafruit.com/monochrome-oled-breakouts) — controller interfaces and examples of how complete display modules vary.
