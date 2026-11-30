# KiCad projects

This folder contains the initial PCB study and the later working design. Use the working project for current electrical review. The initial `AulaViva_Custom_PCB` project and the dated backup folders are preserved as historical versions.

## Current working project

Open `AulaViva_Custom_PCB_WORKING/AulaViva_Custom_PCB.kicad_pro` in KiCad 10.0.8. It contains the native schematic and PCB, local footprints, engineering files, and an existing manufacturing-output folder.

The latest recorded read-only validation is in `../../04_Testing/Final_Validation_2026-11-24_185759/` and is summarized in the [digital handoff](../../FINAL_DIGITAL_HANDOFF.md): ERC 0 violations; DRC 0 violations, 0 unconnected items, and 0 schematic-parity issues. Zone refill for that DRC check was not saved to the PCB. These checks do not verify component-manufacturer compatibility, physical operation, or fabrication-service limits. No hardware tests have been performed.

## Initial PCB study

`AulaViva_Custom_PCB/` contains the first schematic and placement study. Its 2026-11-12 validation results are historical and do not describe the working project. The study's design notes and original ERC/DRC findings remain available in `design_validation.md`, `design_decisions.md`, and `unresolved_requirements.md`.

Do not run `generate_provisional_project.py` in either project folder as a way to update the current design; it regenerates and overwrites its folder's native CAD files from an early provisional design. The editable working files are the `.kicad_sch` and `.kicad_pcb` in the working-project folder.
