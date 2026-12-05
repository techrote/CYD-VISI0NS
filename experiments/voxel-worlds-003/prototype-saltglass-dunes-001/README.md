# Saltglass Dunes voxel candidate

This scene began as an isolated candidate for the CYD 320×240 classic ESP32.
Its reviewed implementation is now integrated in `src/population/` as scene
ID `saltglass`. The prototype and native harness remain here as the reusable
source reference and independent visual/route qualification record.

## Scene

Saltglass Dunes flies a low route between broad, asymmetric shoulders over a
winding salt ribbon. Roseglass dawn, blue salt moon, and verdigris mirage each
shift the shoulder phases slightly. Three broad phase-shifted ridge fields
replace the former symmetric folded valley; only one shoulder rises strongly
at a time. Dune height/material data are generated once into a 128×128 map.
Every route, ridge and noise octave is periodic on that map. Each frame marches
320 columns through at most 36 depth samples (11,520 upper-bound projection
visits), expands column spans into an 8-bit indexed 320×240 cache, and expands
RGB565 only when the display requests a span.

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

![Updated native-resolution palette auditions](evidence/route-wrap-fix-001/current/saltglass-atlas.png)

The Release harness passed all three presets for 180 update/render frames and
then two complete route wraps at maximum pace per preset. Direct map-edge
checks found a maximum terrain-height difference of 8, 10 and 8 units across
the 127→0 row seam; the source test hook and native harness both validate the
actual 32760→160 Q8 camera step and 24-unit route delta. At both actual camera
crossings, pixel changes stayed below nearby ordinary route-step changes
(31,179/33,347, 31,874/34,145 and
32,112/35,328). Serial and four-thread state/pixel parity remained exact
through all 402 updates for every palette. The 11,520 projection cap was not
exceeded. Pre-wrap/post-wrap PPMs and raw CSVs are in
`evidence/route-wrap-fix-001/current/`.

The latest desktop run reported mean/max host frame times of 0.281/0.362 ms
(Roseglass), 0.296/0.555 ms (Blue Salt), and 0.299/0.421 ms (Verdigris).
Those figures describe an MSVC desktop only; they say nothing about ESP32 FPS.
The scene is integrated and physically measured on the mission CYD. One
corrected 96-frame smoke cohort (preset 0, parameters 0.5/0.5, window
transport, 16-row strips, parallel compute) measured median/p95/max intervals
of 38,032.5/38,099/38,132 µs; all 96 exceeded the 35,714 µs strict >28 FPS
limit. The completed 180-cohort matrix covers three presets, five parameter
points and both LCD transports with six repeats each (17,280 frames). All
17,280 samples miss >28 FPS, but none crosses the separate 20 FPS floor.
Overall median/p95/max are 37,014/38,081/38,192 µs. Stream median is 37,000 µs
versus 38,022 µs for window transport. Across the eye-height sweep, maximum
height 39 is 58 µs slower at median than minimum height 27. The [physical
report](../evidence/voxel-scene-29fps-001/physical-saltglass-analysis-001/PHYSICAL-RESULTS-001.md)
and [reproducible analyzer](../evidence/voxel-scene-29fps-001/analyze_saltglass_matrix.py)
preserve summaries and capture recovery details.

The installed O2 source contains the live `horizon ROW|auto` framing command
and uses `params Y` for eye height 27–39. The live horizon parameter was
physically exercised on Canopy in its earlier image; no physical Saltglass
horizon sweep has been captured yet. Saltglass render distance is compile-time
fixed at max depth 72 with 2-unit steps; there is no runtime distance command.
Steeper horizon rows and optional max-depth 56/48 comparisons remain future
physical auditions; retain the default quality until a visual comparison is
accepted. The physical image was installed at O2, with app SHA-256
`ffb3af56f7e594b4643d53b69488b45b03b1e3b43104cd4d36dca3abca7e9110` and source
tree SHA-256
`463d618337ee76dae45b0cf6e92d451705076c8563bbebf2bc2d3e7d6e73eb1d`.
Repeated preset, parameter and transport qualification is complete; see the
[physical campaign guide](../evidence/voxel-scene-29fps-001/README.md), the
[corrected smoke record](../evidence/voxel-scene-29fps-001/physical-saltglass-smoke-001/summary.json),
and the full [180-cohort physical report](../evidence/voxel-scene-29fps-001/physical-saltglass-analysis-001/PHYSICAL-RESULTS-001.md).
The updated shapes read more clearly as an asymmetric valley with a distinct
route; the cloud/salt texture is still dense and voxel-rough by design.

The original rendering and report remain under `evidence/native/`, and the
pre-fix source, harness, README, hashes and captures are snapshotted under
`evidence/route-wrap-fix-001/pre-fix/`.
The first route-wrap qualification is preserved in
`evidence/route-wrap-fix-001/historical/review-002-pre-supersede/`; the run
before the hook correction is in
`evidence/route-wrap-fix-001/historical/review-003-pre-hook-fix/`. The current
run verifies the 32760→160 Q8 route step and the strict neighboring-step pixel
bound.

The separate Xtensa ESP32 GCC 8.4 syntax pass succeeds at `-O2`, with
`-Wall -Wextra -Wconversion -Werror=conversion`. A standalone `-O2` object
contains 7,047 bytes of text after the route-periodic fields; it is not a
linked firmware size. Full-frame LCD traffic and the target frame-time
distribution remain unmeasured. The owner's strictly-over-28-FPS goal has not
been established. The per-sample acceptance limit is 35,714 µs or less.

The firmware registration is append-only and keeps earlier scene indices
stable. Integrated sources are `src/population/saltglass_dunes_voxel.cpp` and
`.h`; scene ID is `saltglass`. Do not treat this prototype README's build as
the installed image: target provenance and qualification belong to the
package and campaign records linked above.

## Validation

`native/` is a standalone CMake harness. It exercises all three presets for 180
timed updates, checks exact arena accounting, verifies animation advances and
horizon-change-and-restore hash/pixel parity, then runs 402 maximum-pace
updates to cross the map seam twice. For each palette it checks the direct
terrain height step between rows 127 and 0, the camera route delta across the
actual 32760→160 Q8 wrap step, screen pixel-difference counts against
neighboring route steps (the seam must be no larger than the largest ordinary
step in its comparison window), exact serial/four-thread state and pixel parity
on every wrap frame, and the
11,520-visit cap. It writes native-resolution PPM captures on both sides of
both wraps. Host timings are not evidence of CYD frame rate.

Build commands (PowerShell, from the repository root):

```powershell
$cmake = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$source = 'experiments/voxel-worlds-003/prototype-saltglass-dunes-001/native'
$build = Join-Path $env:TEMP 'saltglass-dunes-native'
& $cmake -S $source -B $build
& $cmake --build $build --config Release
$out = 'experiments/voxel-worlds-003/prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/current'
New-Item -ItemType Directory -Force -Path $out | Out-Null
& (Join-Path $build 'Release/saltglass_native.exe') $out
python experiments/voxel-worlds-003/prototype-saltglass-dunes-001/native/make_contact_sheet.py $out
python experiments/voxel-worlds-003/prototype-saltglass-dunes-001/native/make_wrap_gallery.py --evidence $out
```

**More than 28 FPS remains a target, not a result.** The first physical smoke
cohort misses the gate in all 96 samples. Full-frame transfer and one physical
cohort are measured; repeated performance across presets, parameter points and
transports remains open. Host timings are not evidence of CYD frame rate, and
there is no LCD GRAM readback or physical pixel-equality claim.
