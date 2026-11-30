# KiCad projects

This folder contains the initial PCB study and the later working design. Use the working project for current electrical review. Earlier backups and intermediate notes remain local and are excluded from the public set.

## Current working project

Open `AulaViva_Custom_PCB_WORKING/AulaViva_Custom_PCB.kicad_pro` in KiCad 10.0.8. It contains the native schematic and PCB, local footprints, engineering files, and an existing manufacturing-output folder.

The [retained manufacturing archive](AulaViva_Custom_PCB_WORKING/Manufacturing_Output/AulaViva_Manufacturing_Package_2026-11-29.zip) contains ERC and DRC reports dated 2026-11-22. They report zero violations and unconnected items, with several checks ignored. These CAD reports do not verify component-manufacturer compatibility, physical operation, or fabrication-service limits. No hardware tests have been performed.

## Initial PCB study

`AulaViva_Custom_PCB/` contains the first schematic and placement study. Its 2026-11-12 validation results are historical and do not describe the working project. The study's design notes and original ERC/DRC findings remain available in `design_validation.md`, `design_decisions.md`, and `unresolved_requirements.md`.

Do not run `generate_provisional_project.py` in either project folder as a way to update the current design; it regenerates and overwrites its folder's native CAD files from an early provisional design. The editable working files are the `.kicad_sch` and `.kicad_pcb` in the working-project folder.
