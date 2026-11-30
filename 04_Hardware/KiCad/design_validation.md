# Historical KiCad validation — initial PCB study

This record applies to `AulaViva_Custom_PCB/` and the files checked on 2026-11-12. It does not describe the later `AulaViva_Custom_PCB_WORKING` project. Current working-project results are in `../../04_Testing/Final_Validation_2026-11-24_185759/` and `../../FINAL_DIGITAL_HANDOFF.md`.

Date: 2026-11-12
Tool: KiCad 10.0.8, installed under `C:\Program Files\KiCad\10.0`

## Native file checks

The installed KiCad command-line application successfully read the project files:

- `kicad-cli sch export netlist` completed with exit code 0 and produced `AulaViva_Custom_PCB.net`.
- `kicad-cli sch erc --severity-all` completed and reported **0 errors and 0 warnings** in `AulaViva_Custom_PCB/erc.rpt`.
- `kicad-cli pcb drc --severity-all` read the board and wrote `AulaViva_Custom_PCB/drc.rpt` with exit code 0. A zero process exit code means the report was written; it does not mean the board passed DRC.

This verifies that KiCad 10.0.8 can parse and process the native schematic and PCB files. An interactive visual review of the pages in Eeschema and PCB Editor has not been completed. The Windows KiCad command-line emits a registry permission warning in this environment even when the requested export/check succeeds; it is recorded here rather than treated as an electrical warning.

The `.kicad_pro` file was also opened by KiCad's project manager. The editor views were not visually inspected in this session.

## Actual ERC and DRC results

- **ERC:** 0 violations. The report has no unconnected schematic pins or power-driver warnings after adding explicit no-connect markers and schematic-only power flags.
- **DRC:** **19 violations** remain: 16 `drill_out_of_range` errors for 0.20 mm plated holes in the WROOM and regulator thermal-pad footprints, plus 3 silkscreen warnings (1 board-edge clearance and 2 silkscreen-to-mask clearances).
- **Unconnected pads:** the DRC report lists **75 unconnected pads**. The current board has component placement and net assignments but no routed copper tracks or zones, so the open nets are expected and are not waived.
- **Schematic/PCB parity:** the separate parity run reports **26 footprint net mismatches**, all on schematic pins explicitly marked no-connect. The PCB leaves those pads without nets. Connected net assignments and footprint references have no reported mismatches in that check. The no-connect entries are expected but remain recorded in `AulaViva_Custom_PCB/drc_parity.rpt`.
- No Gerbers, drill export, orderable BOM, 3D assembly screenshots or STEP files were generated. `engineering_component_schedule.csv` is a clearly marked design schedule only; most manufacturer part numbers and product links are unselected.

The thermal-via drill alerts need a selected fabricator's confirmed capability and a review of the manufacturer-recommended land patterns. Do not suppress them by changing the design rules without that evidence. The silkscreen reference placements also need cleanup. The board still has no copper routing, so the unconnected-pad count is not a completed-board result.

## Review limits

The 90 × 65 mm outline is a placement-study dimension, not a final mechanical fit. The exact WROOM variant, accessory modules, connector/cable pinout, input power source and enclosure are unresolved. The board remains provisional, unrouted, and **not manufacturing-ready**. ERC does not validate current capacity, signal integrity, sensor performance, safety, RF behavior or Fallen acceptance. No physical assembly or test has taken place.
