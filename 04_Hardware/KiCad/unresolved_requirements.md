# Decisions still required

This list was written for the initial KiCad design study. Some items may have changed in the later working PCB; check `AulaViva_Custom_PCB_WORKING/README.md` and the latest validation reports before using this list. The unresolved component, approval, and fabrication questions still need to be closed before manufacture.

## Fallen approval

1. Is an ESP32-WROOM-32E mounted on an AulaViva-designed PCB accepted as the custom ESP32 board?
2. Are purchased SCD41 and BME280 breakout boards permitted, or must the bare ICs and support circuits be part of our PCB?
3. Is the complete Plantower PMS5003 assembly with fan, optics, and cable allowed?
4. May a separate OLED module be purchased and cabled to this custom PCB?
5. Are there restrictions on using a regulator IC, external USB-UART adapter, or other support peripherals?

No approval has been received or inferred.

## Exact part and interface information

- Confirm ESP32-WROOM variant, flash suffix, antenna option, library footprint against Espressif documentation, module availability, and final board-edge/antenna keep-out.
- Obtain exact SCD41 and BME280 parts or module names, module schematics, connector drawings, pull-up networks, address configuration, logic levels, and current requirements.
- Obtain exact OLED module name, dimensions, I2C/SPI selection, supply, logic voltage, pull-ups and connector pin order.
- Confirm the PMS5003 revision, cable assembly, connector family, pin order, UART requirements, and whether SET/RESET control signals will be used. The 2.54 mm header in this design is a proposed adapter, not an asserted direct fit.
- Select an input source and connector. The schematic assumes an externally regulated 5 V input; this is not a finalized power supply. Add appropriate reverse-polarity, overcurrent, ESD and transient protection after interface requirements are established.
- Confirm whole-system current needs under simultaneous ESP32 radio activity, SCD41 measurement, PMS5003 fan operation, display activity and LED use.
- Select exact regulator, inductor, capacitors and resistor/LED parts. Recheck TPS62132 stability and layout, inductor saturation/current, capacitor effective values, thermal performance and power integrity.
- Confirm USB-UART adapter voltage and auto-programming behavior. Decide whether a USB connector/interface should be designed onto the PCB.
- Confirm PCB dimensions, mounting holes, enclosure, port access, cable strain relief, airflow, sensor separation from heat sources, and antenna clearance.
- Confirm fabrication capability for the 0.20 mm drilled thermal-via pads currently present in the installed WROOM and regulator footprints.

## Work required before manufacturing

- Resolve the approvals and select exact orderable parts.
- Review each footprint against manufacturer land patterns; replace generic or candidate footprints where needed.
- Correct design-rule settings only after selecting a fabricator; do not waive the 0.20 mm drill alerts without capability evidence.
- Route and review the board, then run ERC, DRC, schematic/PCB parity, power integrity, antenna, and manufacturing checks.
- Create the final BOM with quantities and product links, Gerbers, drill files, 3D assembly screenshots, enclosure CAD, STEP exports and review evidence.
