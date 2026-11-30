# KiCad draft decisions

This note describes the initial `AulaViva_Custom_PCB` CAD draft, not the later working project. It separates documented constraints from the choices represented in that draft. Nothing here is Fallen approval or evidence of hardware testing. See `AulaViva_Custom_PCB_WORKING/README.md` for the current working-project status.

## Current draft architecture

- **Controller:** ESP32-WROOM-32E symbol and footprint from the installed KiCad library. The module is a candidate because its integrated RF section avoids a first-pass bare-chip RF design. Exact suffix, orderable part, antenna clearance in the final enclosure, and written Fallen approval remain pending.
- **Supply:** a provisional 5 V regulated input feeds a TI TPS62132 fixed 3.3 V buck-regulator candidate. TI documents 3.3 V output for TPS62132, 3 V to 17 V input, and a 3 A family rating. That rating does not prove the complete AulaViva supply design is adequate. The input source, protection, thermal design, current budget, layout, and component part numbers need review. The exposed pad and analog/power grounds follow the datasheet's connection requirements in the schematic.
- **Regulator external parts:** the schematic includes TI reference values for the input/output capacitors, AVIN bypass (100 nF), soft start (3.3 nF), and a 2.2 µH inductor. The KiCad Coilcraft XAL4040-XXX outline is a footprint candidate only. Inductor rating and exact part are not selected. Capacitor voltage, effective capacitance, package, and part numbers are not selected.
- **SCD41, BME280, OLED:** board-defined 4-pin I2C accessory headers provide 3V3, GND, SDA and SCL. This assumes future peripherals accept 3.3 V supply and logic. The exact breakout/display modules and their pull-ups, connectors, address settings and power circuits must be checked first. Headers are not a promise that an unselected commercial module can be plugged in directly.
- **PMS5003:** an 8-position board-defined header carries a 5 V supply, ground, control pins, and UART signals. Signal labels name the PMS5003 side: `PMS_RX` connects to ESP32 GPIO17 (module pin 28), and `PMS_TX` connects to GPIO16 (module pin 27). The Plantower manual documents the sensor assembly's 3.3 V TTL UART and 4.5–5.5 V supply. Exact connector and cable compatibility remain unknown; adapter wiring may be needed.
- **Programming:** a provisional 6-pin 3.3 V UART adapter header exposes ground, UART0, EN and BOOT. The interface is not a USB connector and requires a compatible external USB-to-UART adapter.
- **Indicator:** three discrete active-low LED channels and individual 1 kΩ resistor placeholders. Resistor values must be recalculated after LED part and GPIO drive conditions are selected.
- **Excluded:** RTC and microSD are not on the draft board; they remain optional and are not justified for Version 1 yet.

## Evidence behind the parts shown

- The WROOM-32E electrical and package references come from Espressif's [module datasheet](https://documentation.espressif.com/esp32-wroom-32e_esp32-wroom-32ue_datasheet_en.html). The installed KiCad library footprint is a CAD-library choice and still needs comparison against the exact orderable variant and Espressif land-pattern guidance.
- The buck-regulator candidate and application circuit are based on TI's [TPS6213x datasheet](https://www.ti.com/lit/ds/symlink/tps62133.pdf). Its recommended circuit and layout must be followed in the final placement and routing; the current board does not do this validation.
- The PMS5003 connector intent refers to the [Plantower PMS5003 V2.3 manual](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf). The header is not confirmed to match any cable.
- The [SCD4x datasheet](https://sensirion.com/media/documents/48C4B7FB/67FE0194/CD_DS_SCD4x_Datasheet_D1.pdf) requires a stable supply and documents a peak-current demand that must be considered. The [design-in guide](https://sensirion.com/media/documents/0D0C9129/623B1183/Sensirion_CO2_Sensors_SCD4x_design-in_guide.pdf) also makes airflow, heat and placement important.
- Bare BME280 supply and interface details are in Bosch's [BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf). A breakout module's regulator and logic behavior may differ.

## Why this remains preliminary

The project records Fallen approval as pending for the WROOM module and purchased sensor/display peripherals. Exact peripheral versions, connector pin order, power input, total load, enclosure and sensor placement are unresolved. The 90 × 65 mm outline is only a placement study. There is no routed copper, no final board outline, no complete bill of materials, and no manufacturing output.
