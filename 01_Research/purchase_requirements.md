# AulaViva preliminary purchasing requirements

Use this document to compare parts before ordering. This repository does not record confirmed ownership or procurement for the listed components. Prices and a project budget have not been set. No physical assembly or hardware tests are recorded.

The safest first build uses documented breakout modules rather than bare surface-mount sensor chips. Breakouts are not interchangeable: their regulators, pull-ups, level shifting, connectors and supply requirements vary. Unless a specific product is named and its documentation checked below, the board and module versions are unconfirmed. Voltage and current figures labeled as sensor or chip specifications apply to the component itself; they do not establish the complete breakout board requirements. Confirm the exact product page and schematic for every module before ordering.

**Session 11 update:** this purchasing guide predates the custom-electronics requirement. Do not treat its ESP32 development-board suggestion below as the current controller plan. The required direction is an AulaViva-designed ESP32 PCB; a soldered ESP32-WROOM module is only a candidate pending written Fallen approval. The acceptability of purchased sensor breakouts and complete peripherals must also be confirmed before this list becomes a purchase order.

## 1. ESP32 development board

Look for an ESP32 development board supported by the Arduino-ESP32 platform, with a USB programming interface, accessible headers and enough available GPIO/peripheral routing for one I2C bus, a hardware UART, and the eventual display and indicator. The exact chip/board revision matters; use its matching pinout and schematic before allocating pins. Espressif notes that not all chip pins are exposed, and some pins are boot-strapping, input-only or used by flash/PSRAM. No pin numbers are selected in this document.

The ESP32 chip uses 3.3 V GPIO. Do not buy or wire a development board on the assumption that its GPIO accepts 5 V. This is a chip-level logic fact, not a complete-board power specification. A board's USB/VIN/5V pin and 3V3 pin have different functions and current limits; verify those in the documentation for the still-unconfirmed board version. Prefer a board with a known USB connector and a documented USB-to-serial interface. The cable must carry data, not just power.

Candidate board family: an Espressif ESP32 DevKitC variant or a clearly documented compatible board. This is a requirement, not a final model choice. The currently linked DevKitC-1 documentation describes a particular board variant and should not be treated as the pinout for every product sold as “ESP32 DevKit.” [Espressif DevKitC-1 reference](https://docs.espressif.com/projects/arduino-esp32/en/latest/boards/ESP32-DevKitC-1.html), [ESP32 datasheet](https://documentation.espressif.com/esp32_datasheet_en.html).

## 2. Sensirion SCD41 CO2 sensor

The SCD41 sensor uses I2C at address `0x62`. Sensirion lists a sensor supply range of 2.4–5.5 V. In periodic mode, the datasheet lists about 15 mA average at 3.3 V and a peak current up to 205 mA; it recommends a low-noise supply. These are sensor-level figures, not the full current or voltage requirements of an unconfirmed breakout board. The breakout regulator, pull-ups and logic interface must be checked separately.

For a student breadboard build, prefer a breakout that identifies the genuine SCD41, documents its regulator and I2C pull-up rail, and is designed for 3.3 V microcontroller logic. Sensirion's 2.4–5.5 V supply range by itself does not establish the breakout's signal voltage. A bare SCD41 is a small LGA surface-mount component and needs a correctly designed PCB, including the VDD/VDDH connection and low-noise supply; it is not a breadboard part.

The official Sensirion Arduino library is `Sensirion I2C SCD4X` and requires `Sensirion Core`. The current examples use `SensirionI2cScd4x`, `begin(Wire, SCD41_I2C_ADDR_62)`, `startPeriodicMeasurement()`, `getDataReadyStatus(...)` and `readMeasurement(...)`. SCD4x periodic data updates every 5 seconds, so the firmware must not expect a new physical sample every second. [SCD41 product page and current datasheet](https://sensirion.com/products/catalog/SCD41), [Sensirion Arduino library](https://github.com/Sensirion/arduino-i2c-scd4x).

## 3. BME280 temperature and humidity sensor

The Bosch BME280 chip measures temperature, relative humidity and pressure. Its chip supply ranges are VDD 1.71–3.6 V and VDDIO 1.2–3.6 V; it supports I2C and SPI. These are chip specifications, not breakout-board input-voltage or current ratings. I2C addresses are commonly `0x76` or `0x77`, depending on SDO and the breakout. A breakout may add a regulator and level shifting, but these features and its supply requirements are product-specific and unconfirmed until a module is selected.

Prefer a breakout with a clear schematic, a genuine BME280 chip, and I2C logic suitable for 3.3 V. Check the module is not a BMP280: the BMP280 does not measure humidity. The bare BME280 is an LGA sensor and requires appropriate PCB wiring, decoupling and a vent path; it is not directly breadboardable.

The established Arduino option is `Adafruit BME280 Library`, which depends on `Adafruit Unified Sensor`. Its API includes `begin(address, &Wire)`, `readTemperature()` and `readHumidity()`. Adafruit's own breakout documents its specific regulator and level-shifting features; do not assume an unbranded breakout has the same design. [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf), [Adafruit BME280 breakout documentation](https://learn.adafruit.com/adafruit-bme280-humidity-barometric-pressure-temperature-sensor-breakout/pinouts), [Adafruit Arduino library](https://github.com/adafruit/Adafruit_BME280_Library).

## 4. Plantower PMS5003 particulate sensor

The Plantower PMS5003 V2.3 sensor manual specifies a 4.5–5.5 V supply (5 V typical), active current up to 100 mA, and 3.3 V TTL serial signals for the documented sensor. It describes a default active UART stream at 9600 baud, no parity and one stop bit, with 32-byte frames. These specifications do not certify an unconfirmed carrier or breakout board; verify that its power input and signal levels match the manual. TX can feed an ESP32 UART RX after confirming the selected module follows this manual. ESP32 TX is needed only if AulaViva will send commands, such as sleep/control requests. The manual lists a cable connector; its exact mating cable and pin orientation must be verified before purchase.

The documented PMS5003 sensor needs a 5 V rail for its fan; never power it from a GPIO. This does not specify the input requirements of any separate carrier board. Confirm supply capacity, any carrier-board circuitry and connector orientation from the exact module or seller documentation; the module version remains unconfirmed. The PMS5003 manual describes multiple particle data fields, including PM2.5 standard-data and atmospheric-environment fields. AulaViva's software parser is defined to report Data2 (CF=1 standard PM2.5); confirm that this remains appropriate for the chosen module and keep the field label consistent through display and storage. Avoid listings that call the device an “analog PM2.5 sensor”; this model communicates digitally over serial.

A matching cable may be included or sold separately. Do not order an 8-pin cable by appearance alone: verify pitch, keying, orientation and pin order against the exact module. The manufacturer manual says pins 7 and 8 are NC; leave them unconnected. [Plantower PMS5003 manual hosted by Adafruit](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf), [Plantower documentation portal](https://www.plantower.com/en/).

## 5. SSD1306 OLED display

Choose a complete SSD1306 display module, not a bare OLED glass panel. The listing must state the controller, pixel dimensions, interface (I2C or SPI), connector and power/logic details. The SSD1306 controller datasheet does not establish the power or logic requirements of an unconfirmed assembled display module; those depend on its board circuitry. A 128×64 I2C module is a reasonable candidate for the planned dashboard, but the existing interface sketch's dimensions are an assumption until a specific display is selected. Common I2C addresses include `0x3C` and `0x3D`; verify the module documentation.

Do not assume that every module with “SSD1306” in the title supports 5 V power or logic. Some older/small modules require 3.3 V only, while particular breakouts add regulation or level handling. Check the schematic and pull-up rail; with the ESP32, the display's I2C high level must be compatible with 3.3 V GPIO. Confirm the selected module can use I2C if it will share the sensor bus; some modules are SPI-only or have interface-selection solder jumpers.

The established Arduino option is `Adafruit SSD1306` plus `Adafruit GFX Library`. The library constructor needs the display width and height; `begin()` takes the charge-pump setting and I2C address and returns whether initialization succeeded. [SSD1306 controller datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf), [Adafruit OLED module guidance](https://learn.adafruit.com/monochrome-oled-breakouts), [Adafruit SSD1306 library](https://github.com/adafruit/Adafruit_SSD1306).

## 6. Accessories and prototyping supplies

Buy accessories only after checking the connector style of the selected parts:

- A USB data cable matching the ESP32 board's actual connector (USB-C, Micro-USB or other documented connector). Avoid charge-only cables.
- A breadboard suitable for low-voltage prototyping, plus jumper leads in the required ends (for example, male-to-male and male-to-female). Wire colors can help keep 3.3 V, 5 V, ground, I2C and UART distinct.
- Header pins if the chosen DevKit or breakout is shipped without soldered headers; confirm pitch and row spacing. A soldering iron, solder and basic soldering supplies are needed if those headers must be attached; first check whether the selected boards already have headers installed.
- A mating PMS5003 cable/connector only after verifying the exact connector, pin order and inclusion status.
- A multimeter for checking supply voltage, continuity and shorts before powering a prototype.
- Ground wiring for a shared reference: connect ESP32 GND and sensor/supply GND together when separate supplies are used and their signal lines connect. Confirm the supply arrangement and module instructions before wiring.
- A regulated 5 V supply/cable arrangement capable of supporting the ESP32 board and PMS5003 fan, plus whatever other modules the final wiring plan powers from it. Select its current rating only after adding the exact board and module requirements, including the SCD41 peak and ESP32 radio peaks. Do not assume the DevKit's 3.3 V regulator can power all sensors.
- If a selected bare-chip design is pursued instead of breakouts: a designed PCB, suitable decoupling and assembly capability. This is not the recommended first prototype path.
- A level shifter only if the exact module signals require it. Do not buy one by default: the cited PMS5003 manual specifies 3.3 V TTL, but a carrier board may differ. For I2C, prefer modules whose pull-ups are documented at 3.3 V rather than relying on an unspecified shifter board.

Breadboard power rails and jumper wires are not a substitute for checking current capacity and connection quality. Avoid powering motors/fans or sensor modules through ESP32 GPIO pins.

## 7. I2C sharing and compatibility checks

The planned I2C addresses are nominally distinct, subject to verification against the still-unconfirmed board and module versions: SCD41 `0x62`, BME280 commonly `0x76`/`0x77`, OLED commonly `0x3C`/`0x3D`. Addresses can differ on specific breakouts, so check product documentation and scan the bus after safe assembly. Multiple boards may each add pull-up resistors; confirm their combined effect and ensure no breakout pulls SDA/SCL up to 5 V.

Use the BME280 as the initial displayed temperature/humidity source. The SCD41 also reports T/RH, but the project's snapshot has only one field for each. Keep those SCD41 values as diagnostics unless the data model is deliberately changed.

## 8. Products/listings to avoid

- Bare SCD41 or BME280 LGA chips for a breadboard prototype, unless a custom PCB and proper assembly are planned.
- A BMP280 sold or described as a BME280, since it lacks humidity measurement.
- A PMS5003 listing with no clear model, manual, serial interface or connector/pinout information; analog-only outputs are not the documented PMS5003 interface.
- A generic “ESP32 DevKit” listing that does not state the ESP32 module/variant, board schematic, USB connector or pinout.
- An OLED listing that names only “0.96 inch OLED” without stating controller, resolution, interface and logic/supply compatibility.
- Any breakout that does not document I2C pull-up voltage or that ties bus pull-ups to 5 V for direct use with ESP32 GPIO.
- A power supply chosen only from a nominal voltage label without a verified current capacity, or a plan that uses a GPIO to power a fan/sensor.
- Connector cables chosen by color or resemblance without checking orientation and pin numbering.

## 9. Pre-order checklist

Before placing an order:

- [ ] Check whether any of these parts are already available; ownership has not been recorded here.
- [ ] Identify candidate ESP32 board model, chip/module variant, USB connector, schematic and Arduino-ESP32 support.
- [ ] Choose a documented SCD41 breakout; check its supply range, I2C pull-up level and peak-current handling.
- [ ] Choose a genuine BME280 breakout (not BMP280); check I2C address, regulator and level shifting.
- [ ] Choose a PMS5003 module whose manual matches its power, UART and connector; confirm whether a mating cable is included and that Data2 (CF=1 standard PM2.5) is the intended field for the project.
- [ ] Choose a complete SSD1306 display module with stated dimensions, interface, address and logic/power details.
- [ ] Check that the three prospective I2C addresses can coexist and that all pull-ups are compatible with 3.3 V logic.
- [ ] List the data USB cable, jumper leads, breadboard, headers, soldering supplies if needed, and multimeter for the selected connector styles.
- [ ] Plan a common ground between the ESP32 and externally powered sensors whenever they share signal lines.
- [ ] Calculate the supply requirement from the exact board and module documentation, including ESP32 radio use, PMS5003 fan and SCD41 peak current. Do not guess a current rating.
- [ ] Check seller documentation, product identity, return policy and whether the listed item is the sensor, breakout, cable or a bundle.
- [ ] Record the exact product links and revisions so the pin plan and software can be matched to what is actually ordered.
- [ ] Leave optional DS3231, microSD and batteries out of the first order unless the scope and power design are decided separately.

There is no budget or price target in this document. Select quantities and vendors after reviewing the product links and available funding.

## Sources

- [Espressif ESP32 DevKitC-1 documentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/boards/ESP32-DevKitC-1.html)
- [Espressif ESP32 datasheet](https://documentation.espressif.com/esp32_datasheet_en.html)
- [Sensirion SCD41 product page and datasheet](https://sensirion.com/products/catalog/SCD41)
- [Sensirion SCD4x Arduino library](https://github.com/Sensirion/arduino-i2c-scd4x)
- [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf)
- [Adafruit BME280 breakout pinout and voltage details](https://learn.adafruit.com/adafruit-bme280-humidity-barometric-pressure-temperature-sensor-breakout/pinouts)
- [Adafruit BME280 Arduino library](https://github.com/adafruit/Adafruit_BME280_Library)
- [Plantower PMS5003 V2.3 manual hosted by Adafruit](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf)
- [SSD1306 datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf)
- [Adafruit monochrome OLED module guidance](https://learn.adafruit.com/monochrome-oled-breakouts)
- [Adafruit SSD1306 Arduino library](https://github.com/adafruit/Adafruit_SSD1306)
- [Adafruit GFX library](https://github.com/adafruit/Adafruit-GFX-Library)
