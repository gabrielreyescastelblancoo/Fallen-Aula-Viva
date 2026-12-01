# Historical KiCad validation — initial PCB study

This record documents the initial PCB study checked on 2026-11-12. Its KiCad source files are retained locally but are not included in this public release. The results do not describe the later `AulaViva_Custom_PCB_WORKING` project, whose manufacturing archive contains separate CAD reports dated 2026-11-22.

Date: 2026-11-12
Tool: KiCad 10.0.8, installed under `C:\Program Files\KiCad\10.0`

## Native file checks

The installed KiCad command-line application successfully read the project files:

- `kicad-cli sch export netlist` completed with exit code 0 and produced a netlist. The generated netlist is excluded from the public set.
- `kicad-cli sch erc --severity-all` completed and reported **0 errors and 0 warnings**. The raw report is excluded from the public set; this record preserves the result.
- `kicad-cli pcb drc --severity-all` read the board and wrote a report with exit code 0. A zero process exit code means the report was written; it does not mean the board passed DRC. The raw report is excluded from the public set; the findings are recorded below.

This verifies that KiCad 10.0.8 can parse and process the native schematic and PCB files. An interactive visual review of the pages in Eeschema and PCB Editor has not been completed. The Windows KiCad command-line emits a registry permission warning in this environment even when the requested export/check succeeds; it is recorded here rather than treated as an electrical warning.

The `.kicad_pro` file was also opened by KiCad's project manager. The editor views were not visually inspected in this session.

## Actual ERC and DRC results

- **ERC:** 0 violations. The report has no unconnected schematic pins or power-driver warnings after adding explicit no-connect markers and schematic-only power flags.
- **DRC:** **19 violations** remain: 16 `drill_out_of_range` errors for 0.20 mm plated holes in the WROOM and regulator thermal-pad footprints, plus 3 silkscreen warnings (1 board-edge clearance and 2 silkscreen-to-mask clearances).
- **Unconnected pads:** the DRC report lists **75 unconnected pads**. The initial study board has component placement and net assignments but no routed copper tracks or zones, so the open nets are expected and are not waived.
- **Schematic/PCB parity:** the separate parity run reports **26 footprint net mismatches**, all on schematic pins explicitly marked no-connect. The PCB leaves those pads without nets. Connected net assignments and footprint references have no reported mismatches in that check. The no-connect entries are expected; the detailed report remains local and is excluded from the public set.
- No Gerbers, drill export, orderable BOM, 3D assembly screenshots or STEP files were generated for this initial study. Its `engineering_component_schedule.csv` was a clearly marked design schedule only; most manufacturer part numbers and product links were unselected. The schedule file is excluded from the public set.

The thermal-via drill alerts need a selected fabricator's confirmed capability and a review of the manufacturer-recommended land patterns. Do not suppress them by changing the design rules without that evidence. The silkscreen reference placements also need cleanup. The board still has no copper routing, so the unconnected-pad count is not a completed-board result.

## Review limits

The 90 × 65 mm outline is a placement-study dimension, not a final mechanical fit. The exact WROOM variant, accessory modules, connector/cable pinout, input power source and enclosure are unresolved. The board remains provisional, unrouted, and **not manufacturing-ready**. ERC does not validate current capacity, signal integrity, sensor performance, safety, RF behavior or Fallen acceptance. No physical assembly or test has taken place.
