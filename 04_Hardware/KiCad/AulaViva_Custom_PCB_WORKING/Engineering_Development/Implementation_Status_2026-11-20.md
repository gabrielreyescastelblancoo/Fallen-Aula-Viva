# AulaViva custom PCB implementation status — 2026-11-20

## Files changed in the working project
- `AulaViva_Custom_PCB.kicad_sch` and `AulaViva_Custom_PCB.kicad_pcb` now contain the repaired candidate source design.
- `AulaViva.pretty/` and `fp-lib-table` contain the project-local footprints used by that design.
- `AulaViva_Custom_PCB.net`, `AulaViva_BOM_implementation.csv`, and `AulaViva_connection_map_implementation.csv` were regenerated from the installed schematic.
- `erc_implementation.json` / `drc_implementation.json` are fresh KiCad CLI text reports for these installed files.
- The prior working project was copied in full to `AulaViva_Custom_PCB_WORKING_BACKUP_2026-11-20_preimplementation`; older revisions remain in the project history and were not altered.
- Firmware was inspected read-only and not changed.

## Implemented corrections
- Corrected the schematic pin-wire direction defect in the project’s provisional schematic-generation path. The old direction joined unrelated pad nets into BOOT_N and caused UART0_RX/BOOT_N and other apparent pin conflicts. The corrected schematic separates those nets; it also keeps I2C, PMS UART and UART0 distinct.
- Re-established the intended WROOM-32E-N8 pin use in the candidate: GPIO16/17 PMS UART, GPIO21/22 I2C, GPIO25/26/27 RGB, UART0 GPIO3/1, GPIO0 boot, EN reset. This assumes the N8 module (no PSRAM); verify module ordering code before procurement.
- Added input fuse and TVS, input and local bulk/decoupling capacitors, 3.3V test point, 5V and ground test points, reset/boot switches, LED channel resistors, and a keyed 5V input connector. Used a project-local WROOM footprint with through-via drill changed to 0.30 mm to meet the stated fabricator drill minimum.
- Selected TPS62132 as the candidate fixed 3.3V regulator design basis, not as a verified identification of any physically installed/previous part. Board BOM values still identify several passives as TBD; do not order or manufacture from this provisional BOM.
- Mapped PMS5003 V2.3 connector signals using that manual’s pin order. SCD41/BME280/OLED use 3.3V I2C headers with module pin order still revision-dependent and must be checked against the exact purchased boards.

## Fresh validation on the installed files
- KiCad 10.0.8 ERC: 0 findings.
- KiCad 10.0.8 PCB DRC: 0 rule violations and 0 schematic/PCB parity findings.
- Initial routing baseline: 63 airwire pairs. The VIN_5V route from C1.1 to the regulator input copper is now physically routed on the saved board. Current board DRC reports **1 remaining disconnected same-net island pair**, EN from U1 pad 3 to the established EN network. Original pair accounting: 62/63 rows resolved; EN row 37 remains. See `original_63_route_accounting.csv`. The board is not fabrication-ready. No Gerbers, drill outputs or final STEP package were generated.
- The connection export contains 48 named nets and 137 assigned symbol-pin/net entries across 36 BOM components. These counts are not a claim that all connector pins are physically routed; see the DRC airwires.
- KiCad CLI printed registry permission messages while running, but generated the reports; the board/schematic check results above are read from those reports.

## Required engineering blockers before manufacture
1. Route all 63 valid airwires and re-run DRC; inspect connectivity after zone refill.
2. Move/reorient the WROOM antenna at the board edge and verify its complete copper/component keepout against the module layout guide; the present candidate placement is not accepted as RF-final.
3. Confirm the exact WROOM ordering suffix (N8 versus PSRAM variants) and exact sensor/display breakout revisions; finalize header orientation/voltage notes from those board drawings.
4. Complete exact MPNs/ratings for all TBD BOM items; verify the TPS62132 feedback/inductor/capacitor implementation and the 5V source current budget against the final PMS5003 and SCD41 loads, fuse derating, and thermal conditions.
5. Confirm mounting-hole pattern, enclosure/cable access, OLED viewing position, board-edge spacing, and assembled height. No mechanical enclosure fit has been verified.
6. Inspect 3D model availability and run final manufacturing checks after routing. Only then generate Gerbers, drill, assembly outputs and final STEP.
7. Firmware currently contains placeholder/planned sensor integration (including BME280, PMS5003 and SCD40 text) and no matching final GPIO map was found. Hardware pin assignments need a separate firmware compatibility update after approval; firmware is unchanged.

This implementation is a substantial corrected working state, but it is explicitly an engineering-in-progress PCB, not a release candidate for fabrication.


## Routing continuation — 2026-11-20

- Routed copper in the working PCB has reduced the original 63 airwire pairs to two currently disconnected same-net islands. The only required remaining electrical connections are VIN_5V from C1.1 to the regulator/input VIN copper and EN from ESP32 U1 pad 3 to the established EN network. These are not intentional no-connect pins.
- Fresh KiCad 10 CLI checks on the actual saved working files: ERC 0 findings; PCB DRC 0 rule violations; schematic/PCB parity 0; unconnected groups 2. The fresh reports are `erc_implementation.json` and `drc_implementation.json`.
- Candidate VIN/EN routes were evaluated outside the working project. They created actual crossing, short, keepout or clearance findings and were discarded; none of those failed candidates were installed. The installed board remains the last verified state and still has the two open connections above.
- No USB bridge, extra monitoring circuit, or expansion hardware was added in this continuation. These additions should follow closure of the two electrical routes and confirmation of regulator and breakout revisions; adding them before revalidating the constrained routing would compound the existing board congestion.




## Follow-up implementation — 2026-11-20

- Installed a routed VIN_5V connection from C1.1 to U2 input-side VIN copper, including a two-via layer transition. The installed candidate passed project-context DRC without copper rule violations; the fresh schematic parity check remains clean.
- The only outstanding required connection is EN, U1 pad 3 to the existing EN/reset network. Candidate paths were rejected after DRC exposed real shorts/clearance problems against the current 3V3, SDA and RGB routing. Those candidates were not installed.
- Fresh checks on the actual saved files: ERC 0 findings; PCB DRC 0 rule violations; schematic/PCB parity 0; 1 unconnected group (EN). The report files were refreshed after routing.
- This continuation did not add USB programming hardware or expansion circuitry. The current two-layer layout is congested around the remaining EN corridor; adding hardware before completing a layout-level redesign would risk worsening routing and manufacturability. BOM and connection map remain schematic-derived and are unchanged because no schematic components or nets changed.


## Routing closure — 2026-11-20 (supersedes earlier open-net statements)

- The saved `AulaViva_Custom_PCB.kicad_pcb` now contains the VIN_5V track from C1.1 into the regulator input copper and the EN route from ESP32 U1 pad 3 into the existing reset/enable network. The EN route uses layer transitions to cross congested existing copper without shorting BOOT, UART0, or I2C.
- A GND stitching via ties the isolated top-layer GND copper around C5.2 into the back-layer GND pour.
- Fresh KiCad 10.0.8 checks on the actual working project at 13:52 UTC: ERC 0 violations; DRC 0 rule violations; 0 unconnected items; 0 schematic-parity issues. The 63-row original route accounting was regenerated from this DRC result: 63 resolved, 0 unresolved.
- New reports: `erc_final_current.json` and `drc_final_current.json`. Updated accounting: `original_63_route_accounting.csv`.
- The schematic was not changed in this routing continuation because no schematic components or nets were added. The BOM and connection map were regenerated from a fresh KiCad netlist export (`AulaViva_netlist_final.xml`): 36 BOM entries, 137 assigned pin/net entries, and 48 named nets. USB-C/CP2102N hardware, dedicated expansion headers, enclosure-derived mounting holes, and a verified mechanical redesign are still not implemented. Do not interpret the clean electrical reports as completion of those expansion features or as fabrication approval. No manufacturing outputs were generated.
