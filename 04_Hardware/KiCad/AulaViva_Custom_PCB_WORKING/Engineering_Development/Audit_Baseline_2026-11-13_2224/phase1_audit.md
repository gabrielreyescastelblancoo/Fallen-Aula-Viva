# AulaViva engineering audit — Phase 1 baseline

Date: 2026-11-13
KiCad CLI: 10.0.8
Scope: read-only audit of current working-copy design and project evidence

## Project copies and integrity

- Original project: `04_Hardware/KiCad/AulaViva_Custom_PCB`
- Preserved backup: `04_Hardware/KiCad/AulaViva_Custom_PCB_ORIGINAL_BACKUP_2026_11_13`
- Working project: `04_Hardware/KiCad/AulaViva_Custom_PCB_WORKING`
- The original and backup native schematic/PCB files had matching SHA-256 hashes at the previous verified checkpoint. The working schematic also matched the original.
- The working PCB differs from the original only in the U2 3D-model reference. The reference now resolves to a same-package-envelope WQFN-16 model, marked provisional; this does not verify the actual TPS62132 package.
- No electrical net, symbol, component placement, board outline, schematic, or original/backup file was changed during this audit.

The working project contains the native KiCad files, saved reports, a component schedule and 3D outputs. Firmware and broader engineering documents remain in the workspace-level `03_Software`, `01_Research`, `02_Design`, `04_Testing`, and `documentation` folders; they are not duplicated into the working KiCad folder.

## Fresh validation baseline

Reports were generated from the working-copy schematic and PCB. DRC was run with schematic parity enabled and without `--save-board` or zone-refill options.

| Check | Current result |
|---|---:|
| ERC | 10 findings: 1 error, 9 warnings |
| DRC rule violations | 18: 16 drill-size errors, 2 silkscreen warnings |
| DRC unconnected items | 75 |
| Schematic/PCB parity | 46 findings: 32 net conflicts, 14 symbol/footprint value mismatches |

Machine-readable evidence:

- `erc.json`
- `drc.json`
- `current.net`
- `schematic_netlist.xml`
- `board.ipc356`
- `board_stats.json`

The project's KiCad-folder README claims ERC 0 and DRC 19. Those figures are stale and do not match this fresh run. The separate pre-existing reports also do not include the current 46-item schematic-parity result.

## Cross-file inconsistencies requiring engineering review

The following are KiCad parity findings, not corrections already made:

- PCB U1 pads 10 and 28 have `/LED_R_N` and `/PMS_RX` swapped relative to the schematic-derived assignments.
- PCB J6 pad 4 is `/UART0_RX`, while the schematic-derived assignment is `/BOOT_N`. The schematic's `BOOT_N` and `UART0_RX` labels are reported by ERC as attached to the same electrical elements. PCB U1 pad 34 is `/UART0_RX`, but the schematic leaves RXD0/IO3 unconnected; this is also the single ERC error. The intended programming-header mapping cannot be inferred safely from the current files.
- Both PCB D3 pads are on distinct LED nets (`/LED_B_N` and `/LED_B_N_A`), while the exported schematic netlist places both D3 pins on `Net-(D3-A)`. This is a confirmed cross-file mismatch; the schematic-derived connection would short the LED pins and is not a valid basis for routing without correction.
- DRC reports J2 pads 7/8, multiple U1 pins, and U2 PG as schematic-side `unconnected-(...)` nets versus PCB pads with no net. The schematic netlist marks these pins `no_connect`; the IPC-D-356 export also identifies the board pads as `N/C`. These are likely intentional NCs, not missing routes. Confirm the exact PMS5003 pinout for J2 pads 7/8 before finalizing.
- Fourteen value-field mismatches compare footprint values to symbol values. The reported PCB values include reference-like strings (for example `J1`/`U1`) while the schematic values include descriptive text; this is metadata drift, not by itself evidence of a wrong electrical part. The actual component identities remain unconfirmed.

The 75 DRC `unconnected_items` are unrouted copper gaps between pads that already share a PCB net; they are not 75 missing schematic connections. Counts by PCB net are: GND 22; 3V3 17; VIN_5V 7; SCL/SDA 4 each; EN and SW 3 each; BOOT_N 2; and one gap each on LED_B_N, LED_B_N_A, LED_G_N, LED_G_N_A, LED_R_N, LED_R_N_A, PM_RESET_N, PM_SET, PMS_RX, PMS_TX, SS_CAP, UART0_RX, and UART0_TX. This confirms that the current board is an unrouted draft, not that any particular route or electrical correction is approved.

## ERC findings

The one ERC error is U1 pin 34, RXD0/IO3, reported not connected. The nine warnings include four unconnected wire ends, four LED labels attached to only one pin, and an ERC net-label conflict between BOOT_N and UART0_RX. The detailed descriptions, coordinates and UUIDs are in `erc.json`.

## Component and firmware verification status

- The PCB contains 27 footprints. The schematic netlist has 30 components. Reconcile the three-component difference before treating the schedule or BOM as final.
- `engineering_component_schedule.csv` lists no confirmed manufacturer part numbers; the stated parts/footprints are candidates, not an orderable or approved BOM.
- U2 needs final part/package verification. The schematic uses the `Regulator_Switching:TPS62130` family symbol with value `TPS62132`; the schedule's datasheet link ends in `tps62133.pdf`, but TI publishes a common TPS6213x family datasheet. TI's comparison table identifies TPS62130 as adjustable, TPS62132 as fixed 3.3 V, and TPS62133 as fixed 5.0 V. The working value and grounded FB pin are consistent with the fixed 3.3 V TPS62132 configuration; the link alone does not establish a 5 V part or a voltage mismatch. Confirm the exact orderable package, land pattern, passives, thermal path, and complete circuit against TI's datasheet before approval.
- The U2 VQFN footprint's library-linked model file is missing in the installed KiCad model library. The substitute WQFN-16 model is a provisional package-shape model with a matching named body size, pitch and exposed-pad dimensions; it is not an exact manufacturer model for the selected regulator.
- The firmware has `SIMULATED_DATA = true`, defines no hardware GPIO mapping in `Config.h`, and does not initialize physical sensors. `SensorManager` leaves hardware readings unavailable; SCD41 and PMS5003 adapters return false. No firmware-to-PCB pin map can currently be approved.
- The repository host-test runner was attempted with a process-only PowerShell execution-policy override. Compilation failed before tests ran: current firmware configuration lacks constants referenced by the test/build sources (including `HISTORY_CAPACITY`, `READING_STALE_AFTER_MS`, and threshold/anomaly settings), and the test source references a missing `printMetricAnomaly` function. No firmware files were changed.
- SCD41, BME280, PMS5003 and OLED are represented by connectors on the PCB, not the physical modules. Their exact breakout versions, electrical details, pinouts, dimensions and mounting arrangements remain unconfirmed.
- Power research is explicitly preliminary. No selected regulator part, source rating, complete rail budget, thermal verification, physical test or board validation is available.

## Physical design and validation limits

The board statistics confirm a 90 x 65 mm outline, 1.6 mm thickness, 27 front-side footprints, no vias, and no routed tracks. They show 16 plated 0.200 mm drill features in the U1/U2 footprints; the current board rule requires at least 0.300 mm. Verify whether these are intended thermal vias and whether the selected fabricator supports the drill/annular-ring geometry before changing the board rule or footprint. The two silkscreen warnings concern R7/R8 reference text overlapping copper/solder-mask geometry. The board has no completed external-module assembly or verified enclosure/mounting-hole dimensions. A 3D view is not evidence of electrical or mechanical readiness.

No manufacturing package is authorized by this baseline. Gerber/drill generation, component ordering, physical assembly and electrical testing remain unperformed.

## Gate before design changes

Do not alter regulator topology, component identities, signal nets, GPIO assignments, sensor supply, module-vs-bare-chip architecture, or board layout until the exact parts and required system constraints are confirmed. The next phase is to reconcile the candidate component identities and source documentation, then obtain approval for decisions that affect hardware architecture or electrical behavior.
