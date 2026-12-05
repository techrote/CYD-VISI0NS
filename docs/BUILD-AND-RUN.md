# Build, preview and evaluate

Commands below start at the repository root unless a working directory is
specified. Python 3.12 and PlatformIO 6.1.18 match the existing CI setup. Native
checks require a C++17 compiler; Linux CI uses GCC, while Windows can use Clang
or MinGW GCC. Install dependencies in a virtual environment:

```powershell
python -m venv .venv
.venv\Scripts\Activate.ps1
python -m pip install platformio==6.1.18 pillow numpy pyserial
```

On Linux/macOS activate with `source .venv/bin/activate`. Target dependencies
are pinned by the relevant PlatformIO project. The physical laboratory uses
Espressif32 7.1.3, LovyanGFX 1.2.32, classic ESP32, 240 MHz CPU and 40 MHz LCD
writes. Compilation does not install firmware.

## Firmware lanes

Keep the independent implementations independently buildable. Scene IDs and
protocols belong to their firmware lane and can differ between applications.
The Foundation application uses the repository-root PlatformIO/CMake projects.
The optical audition uses its own nested firmware project; the other rows
use `experiments/physical-envelope-001/platformio.ini`.

| Laboratory lane | PlatformIO environments | Entry point |
|---|---|---|
| Foundation instrument: 20 scenes, 60 presets | `cyd` from repository root | [Foundation architecture](ARCHITECTURE.md), [specimens](SPECIMENS.md), [voxel worlds](../experiments/voxel-worlds-001/README.md) |
| Voxel-world OTA laboratory | `cyd-serial-ota-experimental` from repository root | [Resident-updater workflow and current physical handover](../experiments/voxel-worlds-003/serial-ota-prototype/LUNA-HANDOVER.md), [current voxel campaign](../experiments/voxel-worlds-003/README.md) |
| Optical illusions and shader textures: 18 scenes | `cyd-illusion-o2`, `cyd-illusion-o3` in the nested `optical-illusion-lab/firmware` project | [Optical source and qualification](../experiments/physical-envelope-001/optical-illusion-lab/README.md) |
| Original compute/compositing/bitplane lab | `cyd-lab-o2`, `cyd-lab-o3` | [Lab test suite](../experiments/physical-envelope-001/TEST-SUITE.md) |
| Preserved oil and three swirling auditions | `cyd-oil-o2`, `cyd-oil-o3` | [Oil qualification](../experiments/physical-envelope-001/OIL-FLOW-QUALIFICATION.md) |
| Materials, portrait vapour and flight experiments | `cyd-materials-o2`, `cyd-materials-o3` | [Materials](../experiments/physical-envelope-001/MATERIALS-001.md) |
| 140-scene retro catalog | `cyd-retro-catalog-o2`, `cyd-retro-catalog-o3` | [Transport evidence](../experiments/physical-envelope-001/evidence/retro-catalog-candidate-002/TRANSPORT-QUALIFICATION-001.md) |
| Retro plus 72 HQ scenes | `cyd-retro-hq-o2`, `cyd-retro-hq-o3` | [HQ guide](../experiments/physical-envelope-001/HQ-EFFECTS-002.md) |
| Parameterized PFX rig | `cyd-retro-pfx-o2/o3`, `cyd-retro-pfx-special-o2/o3` | [PFX controls](../experiments/physical-envelope-001/PARAM-CONTROL-RIG-001.md) |
| Richer 114-scene comparison | `cyd-richer-o2`, `cyd-richer-o3` | [Richer guide](../experiments/physical-envelope-001/RICHER-EFFECTS-001.md) |

`cyd-retro-pfx-cache-*` retains the rejected phase-cache experiment; its
existence is not a recommendation. Explicit block/detail approximations and
source alternatives keep their own evidence. Start with the richer image for
the current gallery rather than assuming all lanes have identical controls.

The mission CYD's current recorded image is the voxel-world experimental O2
application. For ordinary physical iterations, build and package from a fresh
output directory, then use the resident serial updater documented in the
handover; do not use the default single-slot `cyd` environment or ROM upload
for that board. The handover identifies the guarded COM28/MAC check, app-only
package, confirmation step, firmware/source hashes, slot-validity check and
known startup self-test evidence gap.

Build the richer targets from the laboratory directory:

```powershell
Set-Location experiments/physical-envelope-001
python -m platformio run -e cyd-richer-o2 -e cyd-richer-o3
```

The current source tree's embedded source digest may differ from archived
candidate images, even when changes are outside the active renderer. Keep
archived images and manifests unchanged and package new builds into a fresh
directory:

```powershell
python tools/package_richer.py --output .work/new-richer-package
python tools/richer_package_check.py .work/new-richer-package
```

## Independent Foundation application

From the repository root, build its native application and qualification tests:

```powershell
python -m pip install cmake==3.31.6 ninja==1.11.1.4 Pillow==11.1.0
cmake -S . -B build-foundation-native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-foundation-native --parallel 4
ctest --test-dir build-foundation-native --output-on-failure
python -m unittest discover -s tests/tools -v
```

A C++17 compiler must be configured for CMake. Windows builds include the GDI
viewer; the same source also supplies command-line rendering on Linux. Under
GCC/Clang, `-DVISIONS_SANITIZERS=ON` adds the numerical sanitizers used by the
[Foundation workflow](../.github/workflows/qualification.yml). The separate
root firmware build is:

```powershell
python -m platformio run -e cyd
```

Foundation supports independent scene models, presets and a different control
protocol. Its root `partitions.csv` and packaged installer must be checked
independently from the laboratory's `huge_app.csv` assumptions. Its optional
Windows viewer can be opened from the packaged `Open-Visions.cmd`; a local
native executable supports, for example:

```powershell
build-foundation-native/visions.exe list
build-foundation-native/visions.exe render --scene fluid --preset 1 --frames 240 --out build-foundation-native/fluid.bmp
python tools/gallery.py --exe build-foundation-native/visions.exe --out out/foundation-gallery
```

Use `visions` without `.exe` on Linux. These images are host renderings. The
[Foundation physical-evaluation guide](PHYSICAL-EVALUATION.md) covers its exact
delivery verifier and installer, including MAC binding, partition checks and
backups. Foundation's own physical evaluation remains pending; merging it does
not install it on the mission board.

## Recovered optical audition

The independently authored optical sources and evidence were recovered from
the earlier shared worktree during this mergedown. Their source-recovery
boundary is recorded in [the recovery manifest](optical-recovery-manifest.json).
The nested firmware adapts the geometric, motion, contrast and shader packs
to a separate serial protocol; its historical installation statements apply
to those earlier campaigns, not the current candidate-004 state.

From the repository root:

```powershell
python -m platformio run -d experiments/physical-envelope-001/optical-illusion-lab/firmware -e cyd-illusion-o2 -e cyd-illusion-o3
```

The [optical firmware guide](../experiments/physical-envelope-001/optical-illusion-lab/firmware/README.md)
lists the 18 scenes, native host oracles, presets and `SET,QUALITY`/
`SET,CORES` controls. Its `reference`, exact `smooth` and optional approximate
`fast` modes are distinct alternatives. Preserved optical frame timings and
readbacks remain attached to their original images. New compilation of the
recovered source does not establish current-image physical qualification.

## Native checks and image generation

From the repository root, run the offline Python tool tests:

```powershell
python -m unittest discover -s experiments/physical-envelope-001/tools -p "test_*.py" -v
```

The [richer CI workflow](../.github/workflows/richer.yml) contains the GCC O2/O3
ASan/UBSan commands for the 114-scene lineup, exact FLASH/SRAM equivalence and
allocation-failure fallback. It also checks archived source/image packages and
builds both ESP32 richer targets. Native outputs remain host evidence.

For a Windows native preview, from the laboratory directory:

```powershell
$richSources = @(
  'src/richer_dispatch.cpp', 'src/richer_fields.cpp', 'src/richer_surfaces.cpp',
  'src/richer_lut.cpp', 'src/hq_tables.cpp', 'src/hq30_pack.cpp',
  'src/hq16_pack.cpp', 'src/hq32_pack.cpp', 'src/richer_claude30_derivatives.cpp',
  'src/richer_claude16_derivatives.cpp', 'src/richer_claude32_derivatives.cpp'
)
New-Item -ItemType Directory -Force .work/native-preview
clang++ -std=c++17 -O2 -DVLAB_RICHER_EFFECTS=1 @richSources tools/richer_lineup_check.cpp -o .work/native-preview/lineup.exe
.work/native-preview/lineup.exe .work/native-preview/frames
python tools/richer_atlas.py .work/native-preview/frames
```

The result includes native 320×240 RGB565 dumps, PNGs, a manifest and an
explicitly labelled thumbnail contact sheet. Historical previews should stay
with their source receipts. The root FX atlas indexes the wider effect history;
the richer preview command covers this lane's 114 current scenes.

## Offline evidence replay

These operations open no serial ports. Image resolution supports relocated
checkouts by checking retained package paths against the receipt SHA-256; it
does not rewrite acquisition paths in the historical receipts.

From the laboratory directory, reproduce candidate 004 statistics and its six
LCD readbacks into a separate output directory:

```powershell
python tools/richer_package_check.py evidence/richer-effects-004
python -c "from pathlib import Path; import sys; sys.path.insert(0, 'tools'); from richer_report import verify_capture; print(verify_capture(Path('evidence/richer-effects-004/physical-derivatives-600-001'))['status'])"
python tools/richer_physical_atlas.py evidence/richer-effects-004/physical-derivatives-600-001 --host evidence/richer-effects-004/lineup-host --output .work/replayed-physical-atlas --scenes 108,109,110,111,112,113 --require-complete
```

`richer_report.py --evidence DIRECTORY` regenerates report files in that
directory. Use a copy for regeneration if preserving a clean historical
package. The retained [candidate-004 report](../experiments/physical-envelope-001/evidence/richer-effects-004/PHYSICAL-RESULTS-001.md)
already includes raw-sample reconstruction and evidence hashes.

## Physical use and installation

Read [current recorded state](CURRENT-STATE.md) before connecting. The mission
board is COM28 with MAC `b8:bb:11:82:b2:24`; the COM number alone is insufficient
identity. Keep other specimens untouched and close competing serial monitors.
The laboratory protocol runs at 115200 baud. `ID`, `RICH STATUS` and `MEM` give
identity, renderer state and memory information; `RICH GALLERY 12` starts the
full tour. Touch behavior is documented in [current state](CURRENT-STATE.md).

An offline plan for a new capture can be checked before opening the port:

```powershell
python tools/richer_campaign.py --firmware evidence/richer-effects-004/firmware-o3.bin --output .work/planned-derivatives --scenes derivatives --frames 600 --repeats 3 --tick 17 --lut 1 --snapshots --plan-only
```

Removing `--plan-only` opens only the guarded mission port, verifies the
running image, and records a fresh capture. It requires that exact image
already be running. `--cpu-only` selects isolated kernel work. Use a fresh
output directory for each physical campaign.

For an explicitly authorized firmware installation, the existing
[`tools/flash.py`](../experiments/physical-envelope-001/tools/flash.py) checks
the mission MAC before an application-only write at `0x10000`. It expects
manual BOOT/reset entry and preserves a flash log. Its `ESPTOOL_PYTHON`
constant is an absolute acquisition-machine Windows path, and esptool 5.6.0
was used by the retained candidate-004 flash. On a different computer, inspect
and adapt that interpreter path in a separately reviewed helper copy; the
script currently has no interpreter/port override. Its app-only path assumes
the existing matching `huge_app.csv` layout. Do not substitute unguarded
PlatformIO upload for positive identification and preserved provenance.

The current image can be measured without another flash. New source merges,
native tests and compilation do not establish hardware performance, optical
quality or owner touch acceptance.
