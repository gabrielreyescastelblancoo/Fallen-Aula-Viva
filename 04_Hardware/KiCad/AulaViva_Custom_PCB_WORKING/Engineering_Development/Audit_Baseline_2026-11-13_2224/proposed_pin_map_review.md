# AulaViva proposed pin map — review only

**Status: not approved and not applied.** This document records the current files, the manufacturer's ESP32-WROOM-32E pin definitions, and one candidate mapping for review. No schematic, PCB, firmware pin definition, net name or connection was changed.

## Confirmed project direction and remaining gates

The project owner has selected the ESP32-WROOM-32E custom-PCB architecture, external sensor/display modules, and a regulated external 5 V input as the intended direction. These remain provisional because formal project approval has not been obtained.

- Exact WROOM-32E orderable part number/revision is unselected.
- U2's `TPS62132` value is consistent with the intended fixed 3.3 V rail; its exact orderable package and full circuit/thermal suitability remain unverified. Keep U2 unchanged pending that review and approval.
- SCD41, BME280 and PMS5003 sensor models are intended, but exact breakout/module products and revisions are unselected.
- OLED manufacturer, model, dimensions, interface and revision are unselected.
- The user has explicitly held all disputed signal changes until the proposed map is reviewed.

## Manufacturer facts that constrain the map

The official [Espressif ESP32-WROOM-32E/32UE datasheet](https://documentation.espressif.com/esp32-wroom-32e_esp32-wroom-32ue_datasheet_en.html), version 2.1, identifies these module pads:

| Module pad | Datasheet function | Relevance |
|---:|---|---|
| 3 | EN | Chip enable/reset input |
| 10 | IO25 / GPIO25 | Candidate red LED control |
| 11 | IO26 / GPIO26 | Candidate green LED control |
| 12 | IO27 / GPIO27 | Candidate blue LED control |
| 25 | IO0 / GPIO0 | Boot-mode strapping pin |
| 27 | IO16 / U2RXD | Candidate PMS UART receive input |
| 28 | IO17 / U2TXD | Candidate PMS UART transmit output |
| 33 | IO21 | Candidate I2C SDA |
| 34 | RXD0 / GPIO3 / U0RXD | UART0 programming receive |
| 35 | TXD0 / GPIO1 / U0TXD | UART0 programming transmit |
| 36 | IO22 | Candidate I2C SCL |

Sections 3.2 and 5.2.3–5.2.4 describe the pin/peripheral assignments and GPIO matrix. UART and I2C signals can be routed through the GPIO matrix; the named UART functions above are a natural, but not mandatory, choice. Section 4 states that GPIO0 and GPIO2 control boot mode at reset; UART download requires GPIO0 low and GPIO2 low. Do not treat BOOT_N as an ordinary signal or remove its reset-time pull-up behavior without a reviewed design.

The WROOM-32E family includes multiple flash/PSRAM variants. The datasheet specifically says GPIO16 is connected to embedded PSRAM and unavailable on variants containing ESP32-D0WDR2-V3 (the R2 variants). Consequently, the candidate PMS UART mapping below is viable only after confirming that the selected module does **not** consume GPIO16, or selecting another reviewed UART pin mapping.

The datasheet gives a 3.0–3.6 V module supply range and recommends an external supply capable of at least 0.5 A for the module. This is not a complete AulaViva load budget: the PMS5003, breakouts, display and regulator losses still require a board-level analysis. The external 5 V proposal must feed a verified regulator; it must not be connected directly to the WROOM 3V3 pin.

Sections 9–11 describe the typical UART/programming circuit, dimensions, land pattern and antenna placement. The module is 18.0 x 25.5 x 3.1 mm. Its reference schematic includes a grounded P_GND/EPAD, and the datasheet says grounding the EPAD is optional but can improve thermal performance. The working PCB has the ESP32 footprint's EPAD/via pattern and a two-layer copper keepout polygon at the antenna end. The keepout's placement restriction is disabled; the top 3D render shows no components next to the antenna, but a 3D render does not prove RF keepout compliance. Recheck the selected module SKU and layout against the current datasheet before release.

## Existing connections read from the working files

### Conflicts between schematic and PCB

| Signal/pads | PCB assignment | Schematic-derived assignment | Finding |
|---|---|---|---|
| U1 pad 10, IO25; U1 pad 28, IO17 | Pad 10 `/LED_R_N`; pad 28 `/PMS_RX` | Pad 10 `/PMS_RX`; pad 28 `/LED_R_N` | Nets are swapped between these two module pads. |
| U1 pad 34, RXD0; J6 pad 4 | Both `/UART0_RX` | U1 pad 34 is unconnected; J6 pad 4 is `/BOOT_N` | The PCB joins RXD0 to J6 pad 4. The schematic leaves RXD0 open and the schematic labels `BOOT_N` and `UART0_RX` collide. ERC reports RXD0 unconnected. |
| J6 pad 6, GPIO0 path | `/BOOT_N` | `/BOOT_N` | This assignment agrees, but the adjacent pad-4 conflict must be resolved. |
| U1 pad 35, TXD0; J6 pad 3 | Both `/UART0_TX` | Both `/UART0_TX` | This assignment agrees. |
| D3 pads 1 (K) and 2 (A) | Pad 1 `/LED_B_N`; pad 2 `/LED_B_N_A`; pad 2 also joins R9 | Both pins on `Net-(D3-A)`; the blue labels are isolated from D3 | The schematic netlist shorts the LED pins and does not connect the LED to the intended labeled nets. The PCB's proposed current-limited path and the schematic are not equivalent. |

The board-side pad assignments above come from KiCad's PCB/IPC-D-356 export; the schematic-side assignments come from the KiCad XML netlist and DRC parity report. In particular, J6 pad 4 must not be connected to BOOT_N and UART0_RX simultaneously.

### Other current, provisional interfaces

| Interface | Current PCB pad proposal |
|---|---|
| J6 programming header | 1=3V3, 2=GND, 3=UART0_TX, 4=UART0_RX, 5=EN, 6=BOOT_N |
| J2 PMS5003 header | 1=VIN_5V, 2=GND, 3=PM_SET, 4=PMS_RX, 5=PMS_TX, 6=PM_RESET_N, 7/8=N/C |
| J3 SCD41 header | 1=3V3, 2=GND, 3=SDA, 4=SCL |
| J4 BME280 header | 1=3V3, 2=GND, 3=SDA, 4=SCL |
| J5 OLED header | 1=3V3, 2=GND, 3=SDA, 4=SCL |

These are CAD proposals, not verified cable or breakout pinouts. Confirm connector orientation, module schematics, rail voltage, pull-ups and logic levels against the exact breakout products before wiring or populating any module. In particular, the OLED interface cannot be finalized until its exact model is chosen. The SCD41 and BME280 IC datasheets do not establish the voltage or pull-up behavior of an unselected breakout. The Plantower V2.3 manual cited by the project likewise does not verify the revision, connector or cable of the unselected PMS5003 assembly.

## Candidate map for review

This candidate follows the current PCB assignment where it gives a coherent module function and does not conflict with Espressif's pin definitions. It is **not** a request to modify the CAD:

| Function | Candidate module/controller path | Basis and remaining condition |
|---|---|---|
| PMS UART receive | PMS5003 TXD -> J2 pad 5 (`PMS_TX`) -> U1 pad 27 / GPIO16 / U2RXD | Matches current PCB and named U2RXD. Confirm the WROOM SKU is not an R2/PSRAM variant and verify the actual sensor connector. |
| PMS UART transmit | U1 pad 28 / GPIO17 / U2TXD -> J2 pad 4 (`PMS_RX`) -> PMS5003 RXD | Matches current PCB and named U2TXD. Confirm exact sensor module and that labels are interpreted from the sensor side. |
| Red status LED | U1 pad 10 / GPIO25 -> D1 cathode; D1 anode -> R7 -> 3V3 | Matches current PCB, not current schematic. Resistor/LED current and polarity remain unverified. |
| Green status LED | U1 pad 11 / GPIO26 -> D2 cathode; D2 anode -> R8 -> 3V3 | PCB and schematic agree. Values remain placeholders. |
| Blue status LED | U1 pad 12 / GPIO27 -> D3 cathode; D3 anode -> R9 -> 3V3 | Matches current PCB intent, not the schematic netlist. Requires explicit approval of the D3 correction. |
| Programming UART0 | U1 pad 34 / U0RXD <- J6 pad 4; U1 pad 35 / U0TXD -> J6 pad 3 | Matches current PCB and Espressif's UART0 programming guidance; conflicts with the current schematic at RXD0/J6 pad 4. |
| Boot selection | U1 pad 25 / GPIO0 <-> J6 pad 6 (`BOOT_N`) | Existing connection. GPIO0 is a boot strap; download mode depends on its level at reset and also on GPIO2. |
| Reset/enable | U1 pad 3 / EN <-> J6 pad 5; existing R5/C5 network | Existing connection. Confirm timing and exact component values against the final module and reset circuit. |
| Shared I2C | U1 pad 33 / GPIO21 = SDA; U1 pad 36 / GPIO22 = SCL; J3/J4/J5 carry these bus nets | Existing assignment is consistent with the schematic and the module's available GPIOs. Confirm breakout voltage/pull-ups and bus loading. |

The proposed PMS net interpretation uses sensor-side names: `PMS_TX` means the sensor's transmit output, and `PMS_RX` means the sensor's receive input. If the project instead names nets from the ESP32 point of view, use `ESP_PMS_RX` and `ESP_PMS_TX` in a future, explicitly approved schematic revision to remove ambiguity. No labels have been renamed.

## Required confirmations before implementation

1. Provide the exact ESP32-WROOM-32E orderable part number (including N4/N8/N16, H or R2 suffix) and confirm whether GPIO16 is available.
2. Approve, reject or revise each candidate in the table above, especially U1 pads 10/28, RXD0/J6 pad 4, J6 pad 6, and the D3 polarity/net path.
3. Identify the exact SCD41, BME280 and PMS5003 breakouts/modules and the exact OLED. Provide manufacturer model/revision or source links so connector pinouts and electrical limits can be checked.
4. Confirm the exact TPS62132 orderable package, footprint/land pattern and reference application against TI's family datasheet. The `TPS62133` URL in the schedule is a family datasheet link, not proof that the selected value is TPS62133. Keep U2 unchanged until this review and project approval are complete.
5. Obtain the required written project approval before making design-affecting changes.

## Sources

- [Espressif ESP32-WROOM-32E/32UE datasheet, v2.1](https://documentation.espressif.com/esp32-wroom-32e_esp32-wroom-32ue_datasheet_en.html), especially Sections 1.2, 3.2, 4.1, 5.2.3–5.2.4, 9–11.
- [Espressif ESP32 hardware design guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/index.html).
- [Sensirion SCD4x datasheet](https://sensirion.com/media/documents/48C4B7FB/67FE0194/CD_DS_SCD4x_Datasheet_D1.pdf); confirms sensor-level interface/specifications, not an unselected breakout.
- [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf); confirms sensor-level interface/specifications, not an unselected breakout.
- [Plantower PMS5003 V2.3 manual](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf); cited manual does not identify the user's unselected module/cable revision.
- [TI TPS62130](https://www.ti.com/product/TPS62130), [TPS62132](https://www.ti.com/product/TPS62132), and [TPS62133](https://www.ti.com/product/TPS62133) product pages, plus the [TPS6213x family datasheet](https://www.ti.com/document-viewer/TPS62132/datasheet), confirm that TPS62132 is the 3.3 V fixed-output candidate and that the family datasheet is shared.
- Working-copy `schematic_netlist.xml`, `board.ipc356`, `drc.json`, `erc.json`, and `AulaViva_Custom_PCB.kicad_pcb` in this audit folder/project.
