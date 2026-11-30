# AulaViva proposed system architecture

**Status: review only. Not approved or applied.** This proposal is based on the working-copy files and cited manufacturer/product documentation. It does not authorize changes to the schematic, PCB, firmware pin map, BOM, or board layout.

## 1. Design intent and current limits

Proposed product direction:

- ESP32-WROOM-32E controller on a custom carrier PCB.
- Regulated external 5 V input.
- External SCD41, BME280, PMS5003, and OLED modules.
- 3.3 V logic and a shared I2C bus for the environmental modules and display.
- PMS5003 powered from 5 V and connected over UART.

The working board is still an unrouted 90 x 65 mm draft with 27 footprints, no vias, no routed tracks, no verified mounting-hole pattern, and no selected physical accessory modules. The firmware remains in simulated mode. The proposed module products below are comparison candidates, not selected or purchased items. See the [baseline audit](Audit_Baseline_2026-11-13_2224/phase1_audit.md) and [pin-map review](Audit_Baseline_2026-11-13_2224/proposed_pin_map_review.md).

## 2. Recommended architecture for review

```text
Regulated 5 V source
        |
  keyed input connector
        |
protection / input filtering (design pending)
        +-------------------------------> PMS5003 5 V supply
        |
        +--> TPS62132 candidate buck --> 3V3 rail
                                      +--> ESP32-WROOM-32E
                                      +--> I2C accessory headers
                                      +--> RGB indicators

ESP32 GPIO21/22 <---- shared 3.3 V I2C ----> SCD41 / BME280 / OLED
ESP32 UART2     <---- 3.3 V logic UART ----> PMS5003
ESP32 UART0 / EN / GPIO0 <-----------------> programming connector
```

The 5 V input is intended to feed the PMS5003 and the 3.3 V buck separately. The 3.3 V rail must remain within the WROOM module's documented 3.0–3.6 V range. Do not connect 5 V logic to ESP32 pins. Final sensor-header supply pins must be chosen only after selecting the exact breakout revisions and checking their regulators, pull-ups, and logic-level circuits.

### Controller recommendation

| Candidate | Flash | GPIO16 implication | Assessment |
|---|---:|---|---|
| ESP32-WROOM-32E-N4 | 4 MB | GPIO16 available on the non-R2 family member | Lowest flash capacity; adequate only if the final partition, OTA and logging requirements fit. |
| **ESP32-WROOM-32E-N8** | **8 MB** | **GPIO16 available on the non-R2 family member** | **Preferred candidate** for firmware/OTA headroom while retaining the proposed PMS UART on GPIO16. Confirm the exact ordering code and sourcing before approval. |
| ESP32-WROOM-32E-N16 | 16 MB | GPIO16 available on the non-R2 family member | More flash than the current requirements establish; no documented need yet. |
| WROOM-32E R2/PSRAM variants | Varies | GPIO16 may be consumed by embedded PSRAM | Do not use with the proposed GPIO16 PMS UART until the exact datasheet variant proves the pin is available. |

This is a candidate recommendation, not an order authorization. The current module family has a PCB antenna; case material, spacing, antenna-end keepout, and any nearby cable or metal must be reviewed against the selected module's datasheet and enclosure.

### Power tree and regulator

The working schematic's netlist connects U2 pins 10–13 to `VIN_5V`, pin 14 (`VOS`) to `3V3`, pins 5/6/15/16/17 to ground, and leaves PG pin 4 not connected. Pins 7 (`FSW`) and 8 (`DEF`) are tied low. This is consistent at a functional level with the fixed-output TPS62132 configuration described by TI: nominal output, FB/AGND grounding, and the low-frequency-select state. It is not a substitute for checking every component value, layout, thermal path, and exact orderable package.

**Correction to the earlier audit wording:** TI's TPS6213x datasheet is shared across multiple variants, so a link ending in `tps62133.pdf` does not by itself mean the circuit uses TPS62133. The manufacturer's device comparison table identifies TPS62130 as adjustable, TPS62132 as fixed 3.3 V, and TPS62133 as fixed 5.0 V. The working schematic value is TPS62132, and its grounded FB connection is specifically recommended for fixed-output versions. The evidence therefore does **not** establish a 5 V-on-3V3 mismatch. TPS62132 is a coherent candidate; its exact package/orderable code and the physical implementation still need verification.

| Device | TI nominal output | Relevance to this design |
|---|---:|---|
| TPS62130 | Adjustable, 0.9–6 V | Requires the feedback network for a 3.3 V design. |
| **TPS62132** | **3.3 V fixed** | **Matches the stated 3V3 rail and the schematic's fixed-version FB-to-ground treatment.** |
| TPS62133 | 5.0 V fixed | Not the right selection for a 3V3 output rail. |

The TPS62132 family datasheet specifies 3–17 V input and up to 3 A output, but the complete board load, thermals, and switch-node layout—not the headline current rating—determine suitability. The component schedule's 2.2 uH inductor and capacitor values are provisional: select actual parts against TI's application guidance, effective capacitance under bias, ripple/current rating, saturation current, DCR, and thermal results. Verify the QFN land pattern, thermal-pad solder coverage, and 0.2 mm thermal-via capability with the intended fabricator. Do not change U2 or its surrounding circuit until the exact package and requirements are approved.

The ESP32 datasheet recommends a supply capable of at least 0.5 A for the module. Add the selected breakouts, display, indicators, conversion loss, startup/transient margin, and PMS5003 load to the board-level budget before choosing the external supply and protection ratings. Adafruit's PMS5003 kit specification lists 5 V operation and up to 100 mA active current. No final input-current rating is asserted here.

Recommended power design tasks, pending approval:

1. Select a polarized/keyed 5 V connector with current and insertion requirements appropriate to the enclosure.
2. Decide whether input reverse-polarity, overcurrent, and transient/ESD protection are required for the product environment; size these from the selected supply/cable and test conditions.
3. Keep the PMS5003's 5 V current path separate from the ESP32 3V3 path, with suitable local bypassing at both connectors.
4. Verify the buck's feedback/sense and ground/thermal-pad connections, input/output capacitor effective values, inductor limits, and hot-loop placement against TI's exact package data.
5. Add accessible 5 V, 3V3 and GND test points. Consider test points for EN, GPIO0, UART0, SDA and SCL after board space and probing access are reviewed.

## 3. Proposed controller pin map

This candidate reflects the existing PCB assignment where it gives a coherent function. It is not yet a corrected schematic or a firmware pin map.

| Function | Proposed connection | Approval/verification condition |
|---|---|---|
| I2C SDA | GPIO21, WROOM pad 33 | Confirm module selection, breakout pull-ups, bus loading and 3.3 V logic. |
| I2C SCL | GPIO22, WROOM pad 36 | Same I2C review as SDA. |
| PMS5003 TXD into ESP32 | GPIO16/U2RXD, WROOM pad 27 | Use only a verified non-R2 module variant; verify the selected PMS cable/header pin order. |
| PMS5003 RXD from ESP32 | GPIO17/U2TXD, WROOM pad 28 | Confirm whether the selected module requires this command input and its logic limits. |
| Red LED | GPIO25, pad 10 | Verify schematic polarity, resistor value and GPIO current. |
| Green LED | GPIO26, pad 11 | Verify resistor value and GPIO current. |
| Blue LED | GPIO27, pad 12 | Resolve the existing schematic/PCB D3 net mismatch before implementation. |
| Programming UART0 RX | GPIO3/RXD0, pad 34 | Existing schematic/PCB conflict at J6 pad 4 must be resolved. |
| Programming UART0 TX | GPIO1/TXD0, pad 35 | Existing PCB and schematic agree. |
| Boot mode | GPIO0, pad 25 | Preserve strap behavior; validate reset-time GPIO0/GPIO2 levels. |
| Enable/reset | EN, pad 3 | Verify the RC network and whether the programming adapter will control it. |

Confirmed parity conflicts are documented in the pin-map review: PCB pads 10/28 differ from the schematic, J6 pad 4/RXD0 is inconsistent, and D3's schematic nets do not match the PCB's LED path. None should be silently resolved by following the PCB or this proposal. A final reviewed schematic must be the source of truth for the PCB and firmware.

## 4. External module and interface candidates

These are specific comparison examples with published physical/electrical details; they are not approved BOM items. A product revision or supplier substitution can change the board, dimensions, pinout, or electrical behavior.

| Function | Candidate product | Verified published facts relevant to the carrier | Remaining gate |
|---|---|---|---|
| CO2 | Adafruit SCD-41 STEMMA QT/Qwiic, product 5190 | I2C address 0x62; 3.3–5 V input; onboard regulator and level shifting; listed dimensions 25.5 x 22.8 x 7.7 mm; 17 mA at a 5 s measurement rate. | Confirm exact revision, cable/connectors, airflow opening and mounting. |
| Temperature/humidity/pressure | Adafruit BME280 STEMMA QT, product 2652 | I2C/SPI-capable breakout; onboard regulator and level shifting; listed dimensions 25.2 x 18.0 x 4.6 mm. | Confirm address configuration, revision, connector/cable, and pull-up behavior. |
| Particulate matter | Adafruit PMS5003 kit, product 3686 | 5 V supply, 3.3 V logic, UART at 9600 baud, active current up to 100 mA; sensor box 50 x 38 x 21 mm; kit includes a 1.25 mm, 8-pin cable and 0.1 in adapter. | Verify the exact sensor/cable revision and map all eight conductors before changing J2. Provide airflow and access for the sensor body. |
| Display | Adafruit 0.96 in 128 x 64 OLED STEMMA QT, product 326 | I2C or SPI; 3/5 V-ready; default I2C following the published 2020 revision; I2C address 0x3C–0x3D; listed PCB 29.2 x 26.7 mm, thickness 6.2 mm and mounting-hole spacing 24 mm. | Confirm product/revision, selected interface/address, cable and enclosure window. |

If these candidates are accepted, their I2C addresses are distinct as listed for the SCD41 and OLED; the selected BME280 breakout's address must still be confirmed. Pull-ups on multiple breakouts can combine in parallel, so calculate effective pull-up resistance, sink current, rise time and total bus capacitance before populating the board's provisional R1/R2.

### Connector and programming conventions

- Keep connector pin order and orientation board-defined, silkscreened, and keyed where practical. Do not infer the PMS5003 pin order from wire colors.
- The current generic 2.54 mm J2 header is not proven to mate with the PMS5003's 1.25 mm cable. The included adapter board or an exact compatible connector/cable must be selected.
- The current J3/J4/J5 4-pin headers are proposals only. Confirm their power voltage and pin order against each selected breakout.
- The current J6 exposes 3V3, GND, UART0 TX/RX, EN and GPIO0. Confirm the programming adapter's pin order and avoid unintended back-powering through its 3V3 pin when the board is externally powered.
- Manual EN/GPIO0 control is a viable simple programming interface; automatic download circuitry using adapter modem-control signals is an optional design decision, not assumed.

## 5. Mechanical and visual design requirements

Current board geometry and assembly status: 90 x 65 mm outline; 1.6 mm board thickness; all 27 footprints on the front; no vias or routed tracks; no verified external-module mounts or enclosure. The existing ESP32 antenna keepout and U2 provisional 3D model require a separate package/layout review. The previous STEP/GLB/PDF/renders represent the current draft and do not show the off-board sensor/display modules as a verified assembly.

Recommended layout concept after module and enclosure selection:

1. Put the ESP32 module at a board edge with its antenna end facing a plastic enclosure/window and a datasheet-compliant copper/component keepout.
2. Keep the TPS62132, inductor and high-current switch loop compact and away from the SCD41/BME280 sensing area and the ESP32 antenna.
3. Place SCD41/BME280 near enclosure ventilation, away from regulator/ESP32 heat and without trapping either sensor in stagnant air.
4. Mount the PMS5003 as an off-board module in its own unobstructed airflow path. Its 50 x 38 x 21 mm body must not be hidden behind the carrier PCB or enclosure wall.
5. Position the OLED behind the enclosure opening and use its published mounting-hole pattern only if that exact display is approved.
6. Put power and programming connectors at accessible edges; provide cable strain relief and prevent incorrect orientation.
7. Define mounting holes, standoffs, board edge clearances and an enclosure before reducing the 90 x 65 mm outline. Do not add hole coordinates based on assumptions.
8. Rebuild the 3D assembly with exact component models, chosen breakout/connector geometry and enclosure. Keep any generic or provisional models explicitly identified.

Mechanical inputs still needed: enclosure external dimensions/material, mounting-hole and standoff pattern, wall/display opening, cable exit direction/length, sensor airflow placement, and expected installation orientation.

## 6. Firmware and verification plan

Firmware status is not hardware-ready: `SIMULATED_DATA` is true; `Config.h` has no finalized GPIO map; the physical sensor manager/adapters are not initialized; no tested board is available. Keep simulation mode explicit until the approved schematic, exact module identities and physical interface tests exist.

After architecture approval:

1. Resolve the host-test compile blockers and run the complete host suite with warnings-as-errors.
2. Implement the approved pin/config definitions and concrete I2C/UART drivers; do not silently fall back to simulated readings in hardware mode.
3. Add unit tests for the PMS5003 parser, invalid/stale data, thresholds and sensor-failure behavior.
4. Build the target firmware with the selected ESP32 platform and verify flash/partition requirements against the selected module.
5. On a prototype, test 5 V and 3V3 startup/transients, ESP32 radio peaks, PMS5003 current, I2C levels/rise times, UART framing, boot/reset/programming, and display operation.

## 7. Release gates

Before any electrical edits: approve the architecture and candidate pin map; identify exact module part numbers/revisions and connectors; confirm the regulator package; approve power-source and enclosure constraints. No changes to electrical nets, topology, pin assignments, or component placement are authorized by this document.

Before layout release: eliminate unapproved ERC findings, schematic/PCB parity conflicts and DRC violations; achieve zero unintended unrouted connections; verify fabricator drill/annular-ring capabilities; complete power/thermal and antenna reviews; check connector access, mounting and sensor airflow; inspect the assembled 3D model and all provisional models.

Before manufacturing approval: generate and independently inspect fabrication outputs, verify assembly/BOM substitutions, build and test at least one prototype, record measured rail and sensor behavior, and close the firmware/production-test plan. A complete-looking 3D model is not electrical or manufacturing validation.

## 8. Review decisions requested

Please approve or revise these decisions before implementation:

1. Controller candidate: ESP32-WROOM-32E-N8, specifically retaining GPIO16 for the PMS UART.
2. Breakout candidates: Adafruit product 5190 (SCD-41), 2652 (BME280), and 3686 (PMS5003 kit), or provide exact replacement products/revisions.
3. Display candidate: Adafruit product 326 (0.96 in, 128 x 64 OLED) or provide exact model/revision.
4. Regulator: keep TPS62132 as the 3.3 V fixed-output candidate; approve final orderable package only after the package/land-pattern and passive/thermal review.
5. Confirm the external 5 V source rating, intended enclosure/mounting constraints, and whether the board should provide automatic programming reset.
6. Review the proposed pin map and explicitly decide the known U1 pad 10/28, J6 pad 4/RXD0, and D3 schematic/PCB conflicts.

## Sources

- [Espressif ESP32-WROOM-32E/32UE datasheet](https://documentation.espressif.com/esp32-wroom-32e_esp32-wroom-32ue_datasheet_en.html).
- [Espressif hardware design guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/index.html).
- [TI TPS62130 product page](https://www.ti.com/product/TPS62130), [TPS62132 product page](https://www.ti.com/product/TPS62132), and [TPS62133 product page](https://www.ti.com/product/TPS62133).
- [TI TPS6213x datasheet, Rev. F](https://www.ti.com/document-viewer/TPS62132/datasheet), especially Table 5, Section 6, Section 9, and the RGT package drawings.
- [Adafruit SCD-41 product 5190](https://www.adafruit.com/product/5190).
- [Adafruit BME280 product 2652](https://www.adafruit.com/product/2652).
- [Adafruit PMS5003 kit product 3686](https://www.adafruit.com/product/3686).
- [Adafruit OLED product 326](https://www.adafruit.com/product/326).
