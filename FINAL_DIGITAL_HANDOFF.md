# AulaViva — digital handoff

Updated 2026-11-29. Software and KiCad checks marked with this date were rerun during the public-release audit. Older toolchain diagnosis remains dated 2026-11-24. This handoff describes the main project copy.

## Verified checks

- Host C++ suite (2026-11-29): **112 passed, 0 failed** using `tests/run_host_tests.ps1`.
- Dashboard JavaScript syntax (2026-11-29): passed with `node --check`.
- API tests (2026-11-29): **9 passed, 0 failed** using `node --test tests/dashboard_api.test.cjs`. Coverage includes freshness/null/error handling and the HTTP/BLE JSON schema contract.
- No physical hardware tests have been performed.

## Firmware build

The build was retried on 2026-11-29 with `pio run -e esp32dev -d .\03_Software\AulaViva\Firmware`. It stopped before compiling when PlatformIO could not open `%USERPROFILE%\.platformio\platforms.lock` (`PermissionError: [Errno 13] Permission denied`). PlatformIO's shutdown handler also reported it could not write to its `.cache` because the directory owner did not match the current user. No lock or toolchain files were changed. No firmware object or link was produced in this attempt.

The required clean command, `pio run -e esp32dev -t clean`, succeeded. The subsequent `pio run -e esp32dev -v` failed at the first compile step: PlatformIO invoked `xtensa-esp32-elf-g++` from the pinned `toolchain-xtensa-esp32@8.4.0+2021r2-patch5` package, and Windows returned `ERROR_ILLEGAL_DLL_RELOCATION` (623) before compiling or linking. Direct launch checks reproduced the same error for that package's `g++`, `gcc`, `size`, `ld`, `as`, `ar`, `objdump`, and `objcopy`. A minimal PATH without MSYS2 entries did not resolve it. The error text leaves the conflicting DLL name as `%hs`, so that DLL could not be identified from Windows' reported message.

PlatformIO Core 6.2.0, Python 3.13.5, platform `espressif32@6.12.0`, and the project's required Xtensa 8.4.0 package were confirmed. A separate globally stored Xtensa 12.2 package is present, but the project resolves the versioned 8.4.0 package; both package versions' compiler launch checks fail with the same Windows error. The 8.4.0 package metadata matches the project's required version, and no package-specific corruption was established, so no package was replaced. PlatformIO, GCC, project configuration, and dependencies were not changed. **No fresh link completed; RAM and Flash usage are unavailable.**

Further read-only PE inspection found that the tested executables in the pinned package and the alternate 12.2 package's `g++` are valid x64 PE files whose headers mark relocations as stripped while also declaring `DYNAMIC_BASE`; the base-relocation table is absent. The directly listed imports checked resolve to Windows system or package DLLs, and launching the compiler with a minimal PATH still returns 623. These findings point to a Windows image-relocation/loading incompatibility. The original package archive was not cached, so the installed binaries could not be compared against it; the evidence does not establish whether the package was distributed with these headers or changed afterward. The full results are in `04_Testing/Final_Validation_2026-11-24_185759/toolchain_diagnostic_conclusion.txt`.

The dated validation folder contains the clean and verbose build logs, package/version data, and per-executable launch results. Local absolute path prefixes in those captures have been normalized to `%PROJECT_ROOT%` and `%USERPROFILE%`; the machine-specific `PATH_entries.txt` is retained locally but excluded from the public repository.

## KiCad validation

Main files checked: `04_Hardware/KiCad/AulaViva_Custom_PCB_WORKING/AulaViva_Custom_PCB.kicad_pro`, `AulaViva_Custom_PCB.kicad_sch`, and `AulaViva_Custom_PCB.kicad_pcb`. KiCad CLI reported version **10.0.8**; version and ERC/DRC help commands exited successfully. No KiCad editor process was running. Existing project lock files were left untouched.

The CLI initially reported missing global symbol and footprint libraries in a clean profile (115 ERC and 55 DRC library-configuration warnings). Validation was rerun using an isolated `KICAD_CONFIG_HOME` populated with KiCad's installed default symbol and footprint library tables. A fresh read-only check was run on 2026-11-29 with KiCad 10.0.8:

- ERC: **0 violations** — `04_Testing/Publication_Preflight_2026-11-29/erc.json`.
- DRC with `--schematic-parity --refill-zones`: **0 violations**, **0 unconnected items**, **0 schematic parity issues** — `04_Testing/Publication_Preflight_2026-11-29/drc.json`.

Zone refill was performed for the DRC run without `--save-board`; the PCB file was not saved or altered by validation. KiCad printed nonfatal registry access warnings in this restricted environment, but both reports completed successfully. The dated 2026-11-24 reports remain in their original folder as historical evidence.

## Readiness

- **Firmware:** the legacy sketch's C++ modules pass the host suite. The active PlatformIO firmware has not compiled. The 2026-11-29 build attempt stopped at a permissions error on PlatformIO's global lock/cache before the compiler ran; the earlier direct compiler launch also failed with Windows error 623 on 2026-11-24.
- **Dashboard:** API parsing, invalid/stale readings, disconnect/timeout behavior, HTTP 503 handling, and JavaScript syntax checks pass. Browser/hardware end-to-end behavior has not been physically verified.
- **PCB:** current KiCad 10.0.8 ERC/DRC checks pass with zero findings, zero unconnected items, and zero parity issues. This verifies the CAD rule checks only; component/manufacturer compatibility and physical board operation were not revalidated here. Existing manufacturing files were preserved.
- **Hardware:** sensor, Wi-Fi, BLE, UART, power, display, and mechanical bring-up remain pending physical assembly and testing.

## GitHub preflight

A dry-run first-add check included **465 files totaling about 132.67 MiB** after ignore rules. No individual file exceeded 50 MiB; the largest was a 28.78 MiB STEP model. Git's dry run required `core.longpaths=true` because the current Windows checkout path and nested manufacturing paths exceed the default path limit. Use the command in the README to preview, or the same option without `-n` when staging.

The working copy has no local commits. Its configured `origin/main` contains an earlier README-only commit; merge that history before pushing. The current README retains the original project description and adds the verified technical status. A root `LICENSE` now applies the MIT License to AulaViva. Third-party files remain subject to their own license terms.

Two manufacturing ZIPs were checked and both pass ZIP integrity checks. `AulaViva_Manufacturing_Package_2026-11-22.zip` contains a main-board PCB file whose SHA-256 matches the current saved motherboard PCB. `AulaViva_Manufacturing_Package.zip` contains an adapter package only and no main-board PCB; neither archive was regenerated during this audit. The adapter-only ZIP bundles 21 files from a `KiCad_Models` collection without its license file, so that ZIP and the duplicate model-library folders are excluded from the public first-add selection but remain unchanged locally. The PCB files reference the standard models through KiCad's installed library paths, and the exported STEP/GLB assemblies remain included. KiCad's model-library license and redistribution exception are described in the [upstream license](https://github.com/KiCad/kicad-packages3D/blob/master/LICENSE.md).

## Configuration and commands

Wi-Fi credentials are optional. To enable Wi-Fi, copy `03_Software/AulaViva/Firmware/include/WifiSecrets.h.example` to `03_Software/AulaViva/Firmware/include/WifiSecrets.h` and replace its placeholders locally. The real credentials file is ignored by Git. With no credentials file, the firmware logs that credentials are not configured and disables Wi-Fi reconnect attempts.

From PowerShell at the project root:

```powershell
pio run -e esp32dev -d .\03_Software\AulaViva\Firmware
pio run -e esp32dev -t clean -d .\03_Software\AulaViva\Firmware
pio run -e esp32dev -v -d .\03_Software\AulaViva\Firmware
.\tests\run_host_tests.ps1
node --test tests\dashboard_api.test.cjs
node --check .\03_Software\AulaViva\Dashboard\script.js
python -m http.server 8000 --directory .\03_Software\AulaViva\Dashboard
```

PlatformIO uses the platform and library dependencies declared in `03_Software/AulaViva/Firmware/platformio.ini`. After starting the static server, open `http://localhost:8000` and set the ESP32 API address in Dashboard settings when the device is available.

The KiCad checks were run with this isolated configuration and these commands from the project root:

```powershell
$env:KICAD_CONFIG_HOME = ".\04_Testing\Final_Validation_2026-11-24_185759\kicad_config"
$kicad = "C:\Program Files\KiCad\10.0\bin\kicad-cli.exe"
& $kicad version
& $kicad sch erc --help
& $kicad pcb drc --help
New-Item -ItemType Directory -Force .\04_Testing\Publication_Preflight_2026-11-29 | Out-Null
& $kicad sch erc --severity-all --format json --output .\04_Testing\Publication_Preflight_2026-11-29\erc.json .\04_Hardware\KiCad\AulaViva_Custom_PCB_WORKING\AulaViva_Custom_PCB.kicad_sch
& $kicad pcb drc --severity-all --schematic-parity --refill-zones --format json --output .\04_Testing\Publication_Preflight_2026-11-29\drc.json .\04_Hardware\KiCad\AulaViva_Custom_PCB_WORKING\AulaViva_Custom_PCB.kicad_pcb
```
