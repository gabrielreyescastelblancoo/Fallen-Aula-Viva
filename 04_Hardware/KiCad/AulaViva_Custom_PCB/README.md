# AulaViva Custom PCB — KiCad project

This is the initial PCB study, not the later working project. Its measurements and ERC/DRC findings below describe this folder only. For current CAD results, see [the working PCB](../AulaViva_Custom_PCB_WORKING/README.md).

Open `AulaViva_Custom_PCB.kicad_pro` in KiCad 10.0.8. The folder contains the native project, schematic, board, KiCad-local preferences (`.kicad_prl`), exported netlist, reports, schematic preview and a non-orderable engineering component schedule. `generate_provisional_project.py` is the draft-generation script; running it overwrites the native CAD files.

The schematic captures a first-pass carrier-board concept: an ESP32-WROOM-32E candidate, provisional 5 V input and TPS62132 3.3 V buck supply, I2C accessory headers, a PMS5003 adapter header, a 3.3 V UART programming header, and discrete RGB LEDs. The PCB has a provisional 90 × 65 mm outline and 27 placed footprints; it is not routed.

The accessory headers are interface proposals only. Exact module versions, electrical compatibility, connector pin order and Fallen approval remain unresolved. The WROOM module and purchased peripheral modules are not yet approved. The board is a design study, not a purchase list or a manufacturing package.

Historical KiCad CLI results for this draft: ERC 0 violations; DRC 19 violations and 75 unconnected pads. See `../design_validation.md`. Do not manufacture this revision. No hardware has been assembled or physically tested.

For a quick read-only view, open `schematic_preview.svg`. The editable source remains `AulaViva_Custom_PCB.kicad_sch`.
