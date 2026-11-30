# Session 05 summary: hardware integration research

## Work completed

This session focused on preparing AulaViva for future hardware integration and purchasing. The review was based on manufacturer documentation and the existing software architecture. It was desk research only; no hardware was purchased, assembled, wired or tested.

Research covered the planned ESP32 development board, Sensirion SCD41, Bosch BME280, Plantower PMS5003 and SSD1306 OLED. It documented their communication interfaces, relevant electrical requirements, library or software considerations, and details that depend on the exact board or breakout. The integration report also explains how the SCD41, BME280 and PMS5003 adapters are intended to report independently through `SensorManager`. Sensor adapters remain placeholders, and the software's simulation path is still separate from hardware readings.

A preliminary purchasing guide was created and then corrected in [`01_Research/purchase_requirements.md`](../01_Research/purchase_requirements.md). It now distinguishes sensor-chip specifications from breakout-board requirements, includes soldering supplies when headers need attachment, a multimeter and the common-ground requirement for connected devices on separate supplies, and keeps unconfirmed product versions explicit. The incorrect Plantower-hosted PMS1003 reference was removed. The PMS5003 specifications now point to the Plantower PMS5003 V2.3 manual hosted by Adafruit.

## Integration decisions and cautions

- Keep all ESP32 GPIO signals within the 3.3 V logic domain. A sensor's supply-voltage range does not establish the logic level or input-voltage range of its breakout board.
- Plan the SCD41, BME280 and an I2C OLED on a shared I2C bus only after checking addresses, pull-up voltage and combined pull-up resistance for the selected modules.
- The documented PMS5003 uses a 5 V supply and 3.3 V TTL UART. Its fan must not be powered from an ESP32 GPIO. Verify that the selected module follows the cited manual and check its connector and cable pinout.
- Connect grounds to provide a shared reference when separately powered devices exchange signals. Verify the actual supply arrangement before wiring.
- Do not choose a power supply from sensor-chip figures alone. The exact ESP32 board, breakouts, display and peak loads must be included in the power budget.
- No GPIO assignments were made because the ESP32 board has not been identified.

## What remains unknown

The exact ESP32 board and chip variant, sensor breakout versions, PMS5003 connector and cable, OLED module dimensions and interface, I2C pull-up arrangements, and power supply are all unconfirmed. It is also undecided which of the PMS5003's PM2.5 data fields AulaViva will display. The project does not yet establish that any planned component is owned.

## Current status and next steps

AulaViva has research, a software framework with simulated readings, and a preliminary connection and purchasing plan. Hardware-specific adapter integration and a final pinout are pending identification of the actual parts. No hardware tests or measurements have been made.

After purchasing, record each exact board/module version and obtain its schematic or manual. Check connector orientation, voltage levels, pull-ups and current requirements; then finalize the pin and power plans. Bring up the ESP32 by itself, add one device at a time, and record actual communication and sensor results before integrating all readings, the display and any optional storage.