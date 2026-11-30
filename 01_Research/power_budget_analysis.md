# AulaViva preliminary power budget analysis

## Scope and status

This is a paper estimate for the planned ESP32, SCD41, BME280, PMS5003 and SSD1306 display. It uses manufacturer specifications where available and separates chip/sensor figures from complete-board requirements. No hardware is currently available, so none of the values below have been measured and no physical testing has taken place.

**Session 11 update:** AulaViva now requires its own ESP32-based PCB. The DevKitC figures and citations below are comparison/background only; they are not the selected board architecture. A custom PCB will have its own regulator, programming interface and power-entry loads, which must be added after Fallen confirms whether an ESP32-WROOM module is acceptable and the exact circuit is selected.

A complete supply rating cannot be selected yet. The exact ESP32 development board, sensor breakouts, OLED module, rail arrangement and operating modes are unconfirmed. The ESP32 board and OLED current are not included in the numerical sensor subtotal below. Breakout regulators, pull-ups, indicator circuits, wiring losses and conversion efficiency may add further demand.

## Source-backed current figures

| Component | Supply context | Average or typical current | Peak, maximum or stated active limit | What the figure applies to |
|---|---|---:|---:|---|
| SCD41 | Sensor VDD = 3.3 V, periodic measurement every 5 seconds | 15 mA typical; 18 mA maximum average | 175 mA typical; 205 mA maximum peak | SCD4x datasheet. The breakout's input current can differ due to regulator and other circuitry. |
| SCD41 | Sensor VDD = 5 V, periodic measurement every 5 seconds | 11 mA typical; 13 mA maximum average | 115 mA typical; 137 mA maximum peak | SCD4x datasheet. These are sensor-side values, not a promise that a particular 5 V breakout uses the same current. |
| BME280 | Bare chip, humidity + pressure + temperature enabled, 1 Hz | 3.6 µA typical | A directly comparable maximum is not established by the cited typical-current line | Bosch datasheet. This is a low-power chip figure, not the input current of an unspecified breakout. Other oversampling and measurement settings affect consumption. |
| PMS5003 | Sensor supply, active mode | The cited manual does not state an active-mode average | Up to 100 mA active; standby up to 200 µA | Plantower V2.3 manual. This is the documented PMS5003 sensor unit, not an unconfirmed carrier board. Use the active limit for preliminary rail planning. |
| ESP32-DevKitC V4 / DevKitC-1 references | USB or board rail; depends on exact variant | No complete-board average found in the cited Espressif board guides | No complete-board peak or startup current found in those guides | The project has only identified the DevKitC family and cited a DevKitC-1 reference; neither is confirmed as the board to be used. The V4 guide lists a power LED and USB-to-UART bridge in addition to its ESP32 module. Board-input current therefore includes more than the SoC and depends on the exact schematic and use. |
| ESP32 SoC, conditional on a classic ESP32 variant | SoC supply at 3.3 V, RF active modes | Espressif reports typical RF-mode current, not the complete board average | Typical transmit values vary by mode; see the Wi-Fi section below | SoC data only. It must not be treated as the DevKitC board input current. Other ESP32 families or module versions may differ. |
| SSD1306 Adafruit monochrome OLED example | Specific Adafruit OLED modules, 3.3 V supply | About 20 mA average; varies with how much of the display is lit | No module-level peak value established here | Applies only to the display modules described in Adafruit's guide. It is not a universal SSD1306 module specification. |
| SSD1306 controller IC | Controller logic and panel driver pins | Not a complete-module current figure | Datasheet lists up to 15 mA common sink current under its stated electrical conditions | Controller limits do not yield total module consumption; the panel, charge pump/regulator, brightness and breakout design contribute. |

Sensirion specifies a 2.4–5.5 V supply range for the SCD4x sensor and requires a low-noise supply able to tolerate short current peaks. The VDD and VDDH pins on the bare sensor must be supplied consistently as stated in its datasheet. Do not infer breakout logic levels from the sensor supply range.

### ESP32 DevKit references and board-versus-chip current

The project documents name an Espressif ESP32 DevKitC variant as a candidate family and link to a DevKitC-1 page; they do not confirm a board purchase or select a part number. Espressif's current DevKitC V4 guide describes V4 boards with different ESP32 modules, USB-to-UART circuitry, a 5 V power LED and alternative board supply inputs. The Arduino-ESP32 DevKitC-1 page describes a particular board based on ESP32-WROVER-E. These guides provide board features and supply paths, but do not publish a typical whole-board operating-current figure. As a result, there is no supported board-level average, peak or startup number to add to this budget.

Espressif's classic ESP32 SoC datasheet reports RF active-mode current at a 3.3 V supply and 25 °C: typical Wi-Fi transmit current is 240 mA for 802.11b DSSS 1 Mbps at +19.5 dBm, 190 mA for 802.11g OFDM 54 Mbps at +16 dBm, and 180 mA for 802.11n OFDM MCS7 at +14 dBm. Wi-Fi receive is reported as about 95–100 mA. The transmitter measurements use 50% duty cycle. These are classic ESP32 SoC RF-mode figures under the stated conditions, not complete-board currents, universal ESP32-family values, or the whole application's long-term average. Confirm the exact SoC/module and board before using them in calculations.

For comparison, the classic ESP32 chip RF figures can be materially larger than the listed average sensor loads. They are useful evidence that Wi-Fi can change the 3.3 V rail's short-term demand. They do not justify adding one RF-mode value directly to a USB input current: the board regulator, conversion losses, USB-to-UART bridge, LEDs, MCU workload and radio duty cycle all affect the source-side measurement.

### SSD1306 controller versus complete OLED module

The SSD1306 controller datasheet specifies logic and panel-driving electrical limits, including a maximum common sink current. That is a driver limit, not the current draw of a complete display. A documented Adafruit monochrome OLED module example reports about 20 mA average from 3.3 V and notes that demand changes with the amount of the display that is illuminated. Adafruit also documents differences between module revisions, including older 128×64 modules that require 3.3 V and later modules with onboard regulation. This 20 mA figure is a useful example for that product family only. It is not safe to assign it to an unknown generic SSD1306 display or to call it the OLED's worst-case current.

The BME280 figures above are for the sensor chip. A breakout can include a regulator, level shifting and pull-up resistors, so its input current and voltage must be taken from that product's schematic or datasheet. Similarly, check the complete OLED module rather than applying the SSD1306 controller's limits to it.

## Preliminary arithmetic

These calculations are useful for identifying known loads, but they are not a finished supply design.

### Periodic-measurement average, known sensor loads

If the bare SCD41 sensor is supplied at 3.3 V in normal periodic mode and the bare BME280 is configured for 1 Hz humidity, pressure and temperature measurements:

```text
SCD41 typical average: 15 mA
BME280 typical at 1 Hz: 0.0036 mA
Known sensor subtotal: 15.0036 mA at the 3.3 V sensor rail
```

The BME280 value is a typical chip figure, not a worst-case bound. This subtotal excludes the ESP32, PMS5003, OLED, breakout circuitry and any other loads. At a 5 V SCD41 sensor supply, Sensirion lists 11 mA typical periodic-mode average instead; do not combine that current with the 3.3 V subtotal as if it belonged to the same rail.

The PMS5003 manual provides a maximum active current, not an active-mode average. Its average contribution depends on its operating mode and active/standby time. AulaViva's initial PMS5003 duty cycle has not been selected, so a whole-system average cannot be calculated honestly yet.

### Average, peak and startup current

- **Average current** is the charge drawn over a stated observation interval divided by that interval. It depends on the operating pattern, such as radio duty cycle, display content and whether the PMS5003 stays active. It is useful for estimating energy use and battery runtime, but it does not guarantee the rail can handle brief bursts.
- **Peak current** is a short-duration high load during an operating state, such as a radio transmission or an SCD41 measurement. The supply, regulator, wiring and local capacitors must keep the rail within its permitted range during that event. A datasheet peak may specify a particular pulse or operating condition; check its timing and test setup before applying it.
- **Startup current** is the transient demand while power is first applied and capacitors, regulators, sensors and the ESP32 start. It can differ from both normal average and normal active peaks. The reviewed sources do not provide a complete startup-current figure for the planned full assembly, and the exact breakout circuits are unknown.

A handheld multimeter can help check steady rail voltage and some averaged current, but may miss brief peaks or startup transients. Capture fast changes with an appropriately rated current probe, shunt plus oscilloscope, or power analyzer. Instrument bandwidth, shunt voltage drop and measurement location should be recorded because they affect the result.

### Wi-Fi effect on the ESP32 power budget

Wi-Fi can increase current because transmission activates the RF power amplifier and receive/scan activity keeps radio circuitry active. The classic ESP32 datasheet's RF-mode figures above are state-specific chip measurements; actual application average depends on transmit power, data rate, signal conditions, scan/connect behavior, throughput, sleep configuration and time spent in each state. A low average over a long interval does not rule out short transmit peaks.

AulaViva's current architecture is local-first and does not require Wi-Fi for basic measurement and display. Its later wireless feature is optional. For initial budgeting, record a wired/offline baseline and a separate Wi-Fi-enabled workload if wireless is implemented. Exercise representative association, scanning and data transmission; measure both average current over a declared interval and short peaks. Do not assume the Wi-Fi load is zero merely because no cloud feature is currently implemented, or add SoC RF numbers to a complete-board measurement without accounting for the board's rail conversion.

### Sensor peak and active limits

For the sensor-side supply branches, the cited figures give these preliminary load limits:

- At a 3.3 V SCD41 sensor supply: allow for up to 205 mA peak for the SCD41, plus the other loads on that 3.3 V branch. This excludes the board and breakout overhead.
- At a 5 V SCD41 sensor supply: allow for up to 137 mA peak for the SCD41 sensor. If the PMS5003 is also powered from the same regulated 5 V source and active at the same time, its manual specifies up to 100 mA active. The arithmetic subtotal is `137 mA + 100 mA = 237 mA` on the 5 V sensor loads.
- If the SCD41 sensor is supplied at 3.3 V and the PMS5003 at 5 V, keep the rail budgets separate. Multiplying the sensor-side maxima by their stated voltages gives approximately `0.6765 W` for the SCD41 peak (`3.3 V × 205 mA`) and `0.5 W` for the PMS5003 active limit (`5 V × 100 mA`). Their sum, about `1.18 W`, is only an arithmetic estimate for those sensor loads; it excludes the ESP32 and OLED and does not account for regulator losses or transients.

The SCD41 peak and PMS5003 active ceiling are useful conservative inputs to later power planning. Their simultaneous occurrence has not been established here. The 237 mA figure is a sum of datasheet limits, not a measured operating current or a complete supply recommendation. Add the selected ESP32 board, display, conversion losses and appropriate design margin only after their exact specifications are known.

## Rail and regulator implications

- Do not assume all sensors should be powered from the ESP32 board's 3.3 V output. Its current capability depends on the exact DevKit regulator and input conditions.
- Do not assume a 5 V board input or pin can supply the PMS5003 plus every other module. Verify the board's connector, regulator path and current limits.
- The SCD41 peak means that a supply adequate for its average current alone may still be unsuitable. Check the datasheet's ripple and peak-current guidance and the selected breakout's circuitry.
- The PMS5003 has a 5 V sensor supply requirement in its cited V2.3 manual and can draw up to 100 mA when active. Do not power its fan from a GPIO or from an unverified low-current output.
- A 5 V supply label on a breakout does not establish 5 V logic tolerance. Check the voltage of I2C pull-ups and every digital signal. ESP32 GPIO is a 3.3 V logic domain.
- When separately powered devices exchange I2C or UART signals, their grounds need a common reference. This does not mean that separate positive rails should be joined; follow each board's power design.
- If the chosen modules have regulators, estimate their input current from the module documentation. Sensor-side current cannot be directly treated as the current drawn from a higher-voltage input without accounting for conversion efficiency and overhead.

## Information needed to complete the budget

Before choosing a supply, confirm and record:

1. Exact ESP32 board and chip/module variant, its input-voltage method, 3.3 V regulator rating, USB power path and current behavior during the intended radio use.
2. Whether the SCD41 is bare or on a breakout, the breakout's input voltage, regulator, peak-current capability and I2C pull-up rail.
3. The BME280 breakout design, input voltage, regulator/level shifter and selected measurement settings.
4. The PMS5003 revision or carrier board, its supply path and whether it will remain active continuously or use standby/sleep control.
5. OLED module geometry, interface, brightness setting, supply, logic circuit and current draw.
6. Whether the device is USB-powered, powered from an external regulated supply or battery-powered, and how the rails and grounds are routed.
7. Cable and connector lengths and the final voltage at each module under load.

Only after those details are known can the project calculate rail-by-rail average and peak demand, account for regulator losses and choose a source with suitable headroom. A current measurement under the actual display, sensor and radio workload should then be recorded during hardware verification; no such measurement exists yet.

After the parts arrive, record at minimum:

- Board-only current at the documented board input during boot, idle, active processing, serial output, Wi-Fi receive and representative Wi-Fi transmit/scan conditions. Note which peripherals and LEDs remain powered. Measure at the board input for the real source budget; if separately measuring the ESP32 module rail, use only a manufacturer-supported measurement point and record that it excludes board circuitry.
- Startup/inrush behavior and minimum rail voltage during boot and radio activity. Use an instrument that can capture transient events; do not infer startup current from a slow multimeter reading.
- OLED module current at idle/blank, the normal dashboard and a high-pixel/bright screen using the selected brightness and display-update rate. Record its actual input voltage and module revision.
- Each sensor's current in its intended mode, followed by a combined test: SCD41 periodic mode including measurement peaks; BME280 at the selected measurement settings; PMS5003 active and any planned standby/sleep intervals.
- Current and voltage on each supply rail with all modules connected, including any regulator temperature or reset/brownout symptoms. Record cable length and voltage at the load where practical.
- Both average over a stated time window and peak/startup capture, with firmware version, Wi-Fi state, display content, sensor mode, supply, meter/shunt and test conditions documented.

Do not cut traces or remove board components to isolate the ESP32 unless the exact board's manufacturer documentation explicitly provides a measurement procedure and the work is appropriate for the available equipment. A total-board measurement is enough for selecting the external source; chip-only measurements answer a different question.

## Current conclusion

The SCD41 is the most significant documented short-duration sensor load, while the PMS5003 adds a separate 5 V active load. The BME280 chip's typical current is small, but that does not remove the need to budget its breakout. The ESP32 board and OLED remain unquantified, and their contribution could change the supply choice. Therefore, the present numbers are preliminary component-level inputs only; AulaViva does not yet have a defensible whole-device current rating or final power-supply selection.

## Sources

- [Sensirion SCD4x datasheet](https://sensirion.com/media/documents/48C4B7FB/64C134E7/Sensirion_SCD4x_Datasheet.pdf) — voltage, average and peak current, timing and supply guidance.
- [Sensirion SCD41 product page](https://sensirion.com/products/catalog/SCD41) — current product specifications.
- [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf) — chip supply ranges and typical current at stated measurement settings.
- [Plantower PMS5003 V2.3 manual hosted by Adafruit](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf) — sensor supply, active and standby current, and UART signal levels.
- [Espressif ESP32 Series datasheet](https://documentation.espressif.com/esp32_datasheet_en.html) — classic ESP32 SoC electrical and RF-mode current figures. These are not development-board consumption values.
- [Espressif ESP32-DevKitC V4 guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html) — documented V4 board components and supply options; no whole-board current specification is published there.
- [Espressif ESP32-DevKitC-1 page](https://docs.espressif.com/projects/arduino-esp32/en/latest/boards/ESP32-DevKitC-1.html) — a specific WROVER-E-based board reference, not a confirmed AulaViva board.
- [Espressif development-board power measurement guidance](https://docs.espressif.com/projects/esp-techpedia/en/latest/esp-friends/advanced-development/performance/lowpower/lowpower-test.html) — notes that development-board current can exceed the module-only datasheet figure; its English page is marked as machine-translated.
- [Adafruit monochrome OLED module guidance](https://learn.adafruit.com/monochrome-oled-breakouts) — about 20 mA average for the modules described there and revision-dependent supply behavior; not a generic module rating.
- [SSD1306 controller datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf) — controller electrical limits, which do not specify a complete display module current.
- [Texas Instruments, Managing Inrush Current](https://www.ti.com/lit/an/slva670a/slva670a.pdf) — startup current caused by charging load capacitance.
- [Analog Devices, Inrush Current](https://www.analog.com/en/resources/glossary/inrush_current.html) — definition of momentary input current surge at turn-on.
