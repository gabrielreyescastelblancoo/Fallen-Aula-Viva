# AulaViva working PCB

Open `AulaViva_Custom_PCB.kicad_pro` in KiCad 10.0.8. The folder contains the native schematic and PCB, project-local footprints, BOM and connector map. `generate_provisional_project.py` is an early-draft generator and is not part of the public trimmed set.

## Latest recorded checks

The [manufacturing archive](Manufacturing_Output/AulaViva_Manufacturing_Package_2026-11-29.zip) contains KiCad ERC and DRC audit results dated 2026-11-22. Those reports list zero violations and unconnected items; five DRC checks and four ERC checks were ignored. This is CAD evidence only, not physical validation.

A separate read-only KiCad DRC run on the PMS5003 adapter on 2026-11-30 found 8 schematic/PCB parity issues, with 0 DRC violations and 0 unconnected items. See `PMS5003_Adapter/adapter_drc_2026-11-30.json`; the adapter is not fully validated.

The checks do not establish that component footprints and ratings match the final orderable parts, that the existing manufacturing exports match the latest board revision, or that the assembled board works. No physical hardware testing has been performed. Keep the board in engineering review until part compatibility and fabrication requirements are confirmed.

Earlier routing notes and intermediate reports remain in the local working copy and are excluded from the public file set.
