# KiCad projects

This folder contains the initial PCB study and the later working design. Use the working project for current electrical review. Earlier backups and intermediate notes remain local and are excluded from the public set.

## Current working project

Open `AulaViva_Custom_PCB_WORKING/AulaViva_Custom_PCB.kicad_pro` in KiCad 10.0.8. It contains the native schematic and PCB, local footprints, engineering files, and an existing manufacturing-output folder.

The [retained manufacturing archive](AulaViva_Custom_PCB_WORKING/Manufacturing_Output/AulaViva_Manufacturing_Package_2026-11-29.zip) contains ERC and DRC reports dated 2026-11-22. They report zero violations and unconnected items, with several checks ignored. These CAD reports do not verify component-manufacturer compatibility, physical operation, or fabrication-service limits. No hardware tests have been performed.

## Initial PCB study

An earlier placement study is documented in `design_validation.md`, `design_decisions.md`, and `unresolved_requirements.md`. Its KiCad source files remain local and are not included in this public release. Those historical results do not describe the current working project.
