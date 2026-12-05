# Stormglass v2b — Low Squall Run

An isolated native-resolution voxel-ocean flight study. The camera skims a dark
center trough between close, crossed swell shoulders. The world contains no
land, seawall, sun, HUD, labels or render scaling. This makes the broad moving
water relief and the route through it the whole composition.

![Six keyframes across the three palette treatments](native-evidence-001/motion-presets-contact.png)

`motion-presets-contact.png` is a 960×1440 contact sheet: each tile is a native
320×240 capture; columns are the three presets and rows advance through time.
The individual PNG/PPM pairs and the six-frame `motion-p0.gif` are also
available in `native-evidence-001/`.

## Scene and controls

The route stays readable as a low, gently bending trough. Two taller water
shoulders supply strong near-field parallax; three world-anchored cross-swell
fields keep the surface coherent while sparse, bright foam traces mark their
crests. A dark, broken squall shelf leaves a narrow clear window on the route
ahead. Forward camera travel reveals motion without rebuilding the world map.

| Preset | Palette | Treatment |
|---|---|---|
| Black Squall | Tidal | Deep blue trough and pale cyan foam |
| Cross Swell | Mineral | Muted steel and sand-grey water |
| Blue Hour | Ion | Violet storm light with rose crests |

`FLIGHT PACE` controls forward travel. `WAVE CLEARANCE` raises or lowers the
camera from 20 to 42 height units. The shared horizon setting accepts rows
32–144, with `-1` selecting the native default at row 104. This scene began as
an isolated factory; it is now registered as `stormglass-v2b` in the installed
O2 image.

**Target qualification update:** it completed 9 physical cohorts / 864
full-native-frame samples across all three presets. The worst interval was
50,220 µs (19.91 FPS); every sample passed the active 12 FPS floor. See the
[exact-image physical report](../../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md).

## Work and memory bounds

| Resource | Bound |
|---|---:|
| Height map | 16,384 bytes |
| Packed 4-bit material map | 8,192 bytes |
| Indexed native image | 76,800 bytes |
| Scene arena | 101,376 bytes (99 KiB) |
| Host scene object | 1,592 bytes in the instrumented Clang host build |
| Projection visits | ≤80 per column; ≤25,600 per frame |
| Native frame | 320×240 indexed image expanded to RGB565 by the normal palette path |

The arena contains exactly the height, material and indexed image buffers. It
does not include the scene object, framework buffers, caller-owned RGB565
scanout buffer or LCD transfer. The scene object measurement is host ABI
specific. A standalone Xtensa O2 compile of the scene translation unit emitted
10,512 bytes of `.text`; this is not a linked firmware size or RAM/linker-map
measurement. The reciprocal table is read-only compiled data. Static world
synthesis runs once at initialization; frame updates use bounded integer
projection and never allocate.

The maximum projection work is a source-level loop bound of 80 map samples per
column, 320 columns, 25,600 visits per complete projection. The optional
instrumentation stores one byte per screen column and serially reduces those
counts after projection, so it remains race-free with parallel column work.

## Build and reproduce

From the repository root, with CMake 3.20+, a C++17 compiler and Pillow for the
PNG/GIF conversion:

```powershell
$scene = "experiments/voxel-worlds-003/scene-candidates-12fps-001/stormglass-v2b"
cmake -S $scene -B "$scene/build" -G "Visual Studio 17 2022" -A x64
cmake --build "$scene/build" --config Release
& "$scene/build/Release/stormglass_v2b_native.exe" "$scene/native-evidence-001"
python "$scene/analyze_native.py"
python "$scene/make_previews.py"
python "$scene/make_checksums.py"
```

`native_preview.cpp` verifies 96-frame deterministic replay for each preset,
exact arena allocation, horizon endpoint/restore behavior, and the flight pace
and clearance endpoints. It records 180 successive update/render timings per
preset, exact projection visit counts, state and pixel hashes, plus six native
PPM keyframes per preset. `analyze_native.py` checks order, unique frame hashes
and the work bound; `make_previews.py` converts the raw PPMs using Pillow.

The checked host run used Clang directly because CMake is not installed in this
operator environment. From this candidate folder, the exact source list and
compiler flags were:

```powershell
clang++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow `
  -DVISIONS_STORMGLASS_V2B_COUNT_WORK=1 -I ../../../../include `
  native_preview.cpp stormglass_v2b.cpp `
  ../../../../src/population/sine.cpp ../../../../src/app/palette.cpp `
  -o build/stormglass_v2b_native.exe
```

With PlatformIO's classic-ESP32 compiler installed, the standalone source-only
target check from the candidate folder is:

```powershell
& "C:/Users/_/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-g++.exe" `
  -std=gnu++17 -O2 -DVISIONS_ESP32=1 -I ../../../../include `
  -c stormglass_v2b.cpp -o build/target-stormglass_v2b.o
```

This is a translation-unit compile only; it does not pull the candidate into
the application, produce a firmware image or establish target FPS.

## Native-host evidence

The checked run used LLVM Clang 23.1.4 with the Visual Studio 2022 x64 C++
environment, C++17 and `-O2`. The capture harness was compiled with
`VISIONS_STORMGLASS_V2B_COUNT_WORK=1` to retain actual per-frame sample counts.
Timing percentiles and raw CSV data are in `native-evidence-001/ANALYSIS.md`,
`analysis.json` and `timing-p*.csv`.

The deterministic checks passed. Each palette run produced 180 distinct
RGB565 frame hashes. All 540 measured frames visited exactly 25,600 projection
samples, so this version receives no early-coverage skip. Combined host p50 is
296–464 µs and p95 is 482–709 µs; the largest observed frame, 1,927 µs, remains
in the CSV rather than being filtered. These host numbers include instrumentation
and omit LCD transfer/DMA. They help repeatability and host regressions but do
not predict classic ESP32 throughput.

These host times do not predict classic ESP32 throughput. Physical run-time
samples recorded a 126,964-byte minimum free heap, an 86,004-byte minimum
largest block, and a 34.504 ms median presentation time. LCD GRAM readback,
long-term fragmentation and sustained endurance remain unmeasured. The
standalone Xtensa compile checked source/code generation; the linked O2 image
and physical results are separately identified in the report.

## Physical target qualification

The installed O2 image was measured on mission COM28 (MAC
`b8:bb:11:82:b2:24`) at 240 MHz CPU and 40 MHz LCD. Each preset had three
repeated 96-frame cohorts at max scene parameters `(1,1)`, horizon row 32,
HUD off, 16-row window transfer, parallel raster and compute, and uncapped
full-frame output. Each sample generated and transmitted 76,800 pixels.

| Preset | Median | p95 | Max | Worst cadence | 12 FPS floor |
|---|---:|---:|---:|---:|---|
| Black Squall | 48,044 µs | 49,070 µs | 49,142 µs | 20.35 FPS | Pass |
| Cross Swell | 49,002 µs | 50,053 µs | 50,220 µs | 19.91 FPS | Pass |
| Blue Hour | 49,040 µs | 50,066 µs | 50,200 µs | 19.92 FPS | Pass |

Across 864 samples, pooled median/p95/max were 48,988 / 50,038 / 50,220 µs.
Minimum free internal heap was 126,964 B and the minimum largest block was
86,004 B. Telemetry-drop delta was zero for every cohort. The panel has no LCD
GRAM readback; no pixel-bus or long-duration endurance claim is made. See the
[combined v2 report](../../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md),
which retains exact image identity, raw UART and reproducible analysis.
The matched [window/stream A/B](../../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md)
kept identical seed/frame/state hashes and raised mean cadence from 20.443 to
20.682 FPS; stream is selected on the mission CYD for the next audition.

## Provenance and separation

- Repository base revision: `1671aa12eabf3c48362a38bd02579a01575ad5e7` on
  `lab/voxel-worlds-001`; the shared checkout already had unrelated dirty work.
- V1 source was read for the projection pattern and left byte-for-byte intact:
  `reef/stormglass_voxel.cpp` SHA-256
  `bc7991adf5f351cc56bcec1e106e91b3436cab3599c9964e1014b0c388292850` and
  `reef/stormglass_voxel.h` SHA-256
  `013afff0afcbbfeaca07cfe69f1a7a1a3495da4135ac9fafe2c0a2d99ce52b470`.
- V2b prototype files remain in this folder; target registration is in
  `src/population/population.cpp` and `include/visions/population/common.h`.
- Exact physical image SHA-256:
  `0d65a6a28662344d7052d944742bc15d22e73be358cf75c6ae69a24bf91ea132`; source
  tree SHA-256:
  `0ce3c10c0b5e04fa670dfd4504b71fa00b45d4f6a7b8e73fd951768e31bd7a51`.
- The timed campaign used COM28, 240/40 MHz clocks, horizon row 32, maximum
  scene parameters, parallel raster and compute, and three repeated 96-frame
  cohorts per preset. See the linked report for scope and raw evidence.
- `SHA256SUMS.txt` records the final candidate and evidence bytes.

V2b deliberately explores a different read: v2a’s Cobalt Runnel is a bright,
breached sea wall; this variant is an open-ocean channel whose close swells and
foam define the route. The owner praised the Stormglass look during the v2
campaign; direct per-scene comparison may still help select a default. Neither
derivative replaces the original Stormglass Reach candidate.
