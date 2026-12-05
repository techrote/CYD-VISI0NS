# Canopy projection optimization 001

This experiment removes the variable divide in Canopy's per-column, per-depth
terrain projection without changing any RGB565 output. It also wires Canopy to
the shared live horizon fields while preserving its accepted H54/depth32/tree
cutoff31 defaults.

## Optimization

The projection divides a bounded positive numerator by `depth * 256`, where
`depth` is 2..32. Ground height is Q3 in the closed range 4..20, so the maximum
projection numerator is `(4*256 - 4*32) * 188 = 168448`, below `2^18`.

For each depth, the source stores `floor(1024 / depth)`. Multiplication by this
Q18 reciprocal and a right shift gives a quotient that can undershoot the exact
quotient by less than one. A single product comparison increments it when
needed. A compile-time exhaustive check verifies every Q3 height 4..20 and
depth 2..32 against integer division. This is an exact-output substitution,
not an approximate visual tradeoff.

The depth loop therefore removes one variable projection divide per sample:
up to 9,920 samples/divides per 320×240 frame (320 columns × 31 depths).
It still performs the map lookup, projection multiply, correction comparison,
and other terrain/material work. No claim is made about instruction cycles or
full-frame timing from the native operation count.

## Live horizon

Canopy consumes `FrameContext.horizon_row` for projection and
`RenderContext.horizon_row` for sky rendering. `-1` selects the scene default;
explicit rows are clamped to 32..144. The default remains row 54. The active
row is included in `stateHash()` so external status/state checks can detect a
framing change. `setHorizonRow(int16_t,const Parameters&)` rebuilds the current
cached projection serially without advancing the route or frame counter; this
is used for view control while the app is paused. The app should pass the same
row to update and rendering for a coherent frame.

## Native proof

The isolated C++17 harness compares the pre-optimization source snapshot and
the current Canopy source at native 320×240 across 37 frames in all three
presets. It also renders optimized variants at rows 32, 54 and 144. The saved
report records full per-frame RGB565 SHA-256 values, source SHA-256 values,
state hashes, projection sample counts, compiler provenance and the evidence
boundary.

The exact-output result is 111/111 frame byte matches against the original
source. All three presets produce 37 unique frames. Auto/default is byte- and
state-hash-identical to explicit H54. Rows 32 and 144 change framing and active
horizon state as expected. The separate paused-callback test verifies that H32
changes pixels and state hash immediately, rows 31/145 clamp to rows 32/144,
and restoring H54 or auto returns exactly to the initial pixels and state hash
without an update. The contact sheets are visual inspection aids; the RGB565
byte comparison is the exactness evidence.

### Reproduce on Windows

Run these commands from the repository root. They use the Visual Studio 2022
Build Tools CMake executable available in the original lab environment; set
`$cmake` to your local CMake path if needed.

```powershell
$cmake = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
$project = "experiments/voxel-worlds-003/prototype-canopy-voxel-optimization-001/native-harness"
$build = "$project/build"
$evidence = "experiments/voxel-worlds-003/prototype-canopy-voxel-optimization-001/evidence-native-001"

& $cmake -S $project -B $build -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }
& $cmake --build $build --config Release --parallel 2
if ($LASTEXITCODE -ne 0) { throw "Native build failed" }
python experiments/voxel-worlds-003/prototype-canopy-voxel-optimization-001/compare_native.py --build $build --out $evidence
if ($LASTEXITCODE -ne 0) { throw "Exact-output comparison failed" }
```

The comparator removes its transient raw RGB565 captures after creating the
report and PNG previews. The previous source snapshot is retained at
`reference/canopy_voxel_reference.cpp`; the comparison harness and CMake
project are in `native-harness/`.

### Xtensa syntax-only check

The source was also checked with the classic ESP32 compiler
`xtensa-esp32-elf-g++` (crosstool-NG `esp-2021r2-patch5`, GCC 8.4.0) in C++17
syntax-only mode, with and without `VISIONS_CANOPY_COUNT_WORK`. This checks
target compiler syntax and warnings but does not link a firmware image or
measure target runtime. The command below uses the standard PlatformIO package
location; set `$xtensa` to your installed compiler path if it differs:

```powershell
$xtensa = "$env:USERPROFILE\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-g++.exe"
& $xtensa -std=gnu++17 -fsyntax-only -Wall -Wextra -Wpedantic `
  -Iinclude -Isrc/population src/population/canopy_voxel.cpp
& $xtensa -std=gnu++17 -fsyntax-only -Wall -Wextra -Wpedantic `
  -DVISIONS_CANOPY_COUNT_WORK=1 -Iinclude -Isrc/population `
  src/population/canopy_voxel.cpp
```

## Evidence boundary

No PlatformIO application image, CYD runtime, LCD capture, COM port, or physical
FPS result is part of this subtask. The ≤50,000 µs every-sample target remains
unqualified until the root agent builds and measures it on the mission CYD.

See `evidence-native-001/comparison-report.json` for raw per-frame metadata and
`evidence-native-001/contact-sheet.png` plus
`evidence-native-001/horizon-contact-sheet.png` for representative output.
`evidence-native-001/paused-horizon-contact-sheet.png` compares the default
initial frame with a paused H32 change across all presets.
