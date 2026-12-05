# Saltglass Dunes voxel candidate

This is an isolated voxel-scene candidate for the CYD 320×240 classic ESP32.
The root agent owns eventual registry integration. The prototype intentionally
lives under `experiments/` so it does not change the already packaged firmware's
source-tree fingerprint.

## Scene

Saltglass Dunes flies a low route over wind-folded desert ridges and a wandering
salt ribbon. Three palettes provide roseglass dawn, blue salt moon, and
verdigis mirage. Dune height/material data are generated once into a 128×128
map. Each frame marches 320 columns through at most 36 depth samples (11,520
upper-bound projection visits), expands column spans into an 8-bit indexed
320×240 cache, and expands RGB565 only when the display requests a span.

The state arena is 101,376 bytes: 16,384 height bytes, 8,192 packed material
bytes and 76,800 indexed frame bytes. Projection-row values and ray directions
are small scene-object scratch state (about 2.1 KiB: 1,369 projection bytes,
640 ray bytes, 128 route-center bytes and scalar state). There are no per-frame
heap allocations or floating-point operations in the projection loop. The
route-center curve is precomputed once; no trigonometric work occurs per sample.
The horizon setter reprojects the existing camera pose without advancing route
time.

`supportsParallelUpdate()` is enabled. When an executor is supplied, projection
splits disjoint screen columns across workers behind the existing synchronous
`ComputeExecutor::forRows` interface. The native harness compared 12 serial
and four-thread updates for every palette and got identical state hashes and
pixels. Single-core operation remains the normal fallback.

## Current audition and native evidence

![Three native-resolution palette auditions](evidence/native/saltglass-atlas.png)

The isolated Release harness passed all three presets for 180 update/render
frames each. It verified the exact 101,376-byte arena use, a maximum of 11,520
column-depth visits, and horizon change/restore state-hash parity. The latest
desktop run reported mean/max host frame times of 0.185/0.472 ms (Roseglass),
0.148/0.239 ms (Blue Salt), and 0.118/0.231 ms (Verdigris). Those figures
describe an MSVC desktop only; they say nothing about ESP32 FPS. The scene has
not been integrated or physically measured. Visual review shows an appealing
terraced salt valley, though it reads more like a dune draw/corridor than open
rolling dunes; refine that composition before integration if the other scene
workstreams cover similar valleys.

The separate Xtensa ESP32 GCC 8.4 syntax pass succeeds at `-O2`, with
`-Wall -Wextra -Wconversion -Werror=conversion`. A standalone `-O2` object
contains 5,075 bytes of text; it is not a linked firmware size. Full-frame LCD
traffic and the target frame-time distribution remain unmeasured. The >29 FPS
goal has not been established.

The implementation is deliberately not registered yet. Root integration needs
to add one append-only population entry, a factory dispatch arm, the source
declaration and a scene-level qualification test after visual/performance review.
The smallest source integration is to move the two C++ files into
`src/population/`, append a `SaltglassDunesVoxelIndex` without shifting current
indices, append the factory/info in the population declarations and dispatch,
then add all three presets to scene qualification.

## Validation

`native/` is a standalone CMake harness. It exercises all three presets for 180
updates, checks exact arena accounting, verifies animation advances and
horizon-change-and-restore hash/pixel parity, compares 12 four-thread updates
with their serial counterparts for each palette, enforces the 11,520
projection-visit bound, and writes native-resolution PPM auditions. Its
wall-clock timings are desktop measurements and are not evidence of CYD frame
rate.

Build commands (PowerShell, from the repository root):

```powershell
$cmake = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$source = 'experiments/voxel-worlds-003/prototype-saltglass-dunes-001/native'
$build = Join-Path $env:TEMP 'saltglass-dunes-native'
& $cmake -S $source -B $build
& $cmake --build $build --config Release
New-Item -ItemType Directory -Force -Path 'experiments/voxel-worlds-003/prototype-saltglass-dunes-001/evidence/native' | Out-Null
& (Join-Path $build 'Release/saltglass_native.exe') 'experiments/voxel-worlds-003/prototype-saltglass-dunes-001/evidence/native'
```

**29 FPS is a target, not a result.** The worst-case projection visit count is
bounded statically, but full-frame transfer cost, target compile cost and
sustained CYD frame-time distributions have not been measured. The scene is
not physically qualified.
