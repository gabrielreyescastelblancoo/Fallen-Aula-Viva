AULAVIVA - MANUFACTURING PACKAGE
Date: 2026-11-22

CONTENTS
- Main_PCB: main PCB Gerber/drill files, STEP/GLB models, KiCad source files, BOM and CAD audit reports.
- PMS5003_Adapter_A3: adapter A3 Gerber/drill files, STEP/GLB models, KiCad source files, BOM, pin map and CAD audit reports.

DESIGN STATUS
- Main PCB: revision A1 manufacturing export.
- PMS5003 adapter: revision A3 manufacturing export.
- Both designs use two copper layers.
- KiCad CAD reports show zero reported DRC/ERC violations and zero unconnected items in the supplied reports.
- Some KiCad checks are configured as ignored; consult the original JSON audit reports.

IMPORTANT PHYSICAL VERIFICATION
This package documents the digital design. No physical PCB assembly or hardware testing has been performed.
Before assembly, verify:
- PMS5003 cable conductor mapping; straight-through 1:1 mapping is an assumption.
- Molex 1.25 mm connector compatibility with the actual sensor cable.
- Mounting hole, screw and washer fit.
- Fabricator requirements, board thickness and component availability.

The adapter BOM identifies a 1.0 mm board thickness recommendation for the Molex footprint. Fabricator selection remains pending.
Do not treat CAD validation as proof of electrical operation or mechanical fit.
