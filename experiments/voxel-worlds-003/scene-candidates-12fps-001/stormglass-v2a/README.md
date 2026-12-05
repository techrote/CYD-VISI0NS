# Stormglass v2a — Cobalt Runnel

An isolated native-resolution derivative of Stormglass Reach. It sends a low,
forward-facing camera through a breached basalt sea wall, with a bright cobalt
water slot, stepped headlands, a centered warm stormbreak and broad V-shaped
foam traces. The three available scene presets are Cobalt Break, Ember Breach
and Green Tempest.

**Target qualification update:** this scene is now registered as
`stormglass-v2a` in the installed O2 image. It completed 9 physical cohorts /
864 full-native-frame samples across all three presets, with a 49,034 µs worst
interval (20.39 FPS); every sample passed the active 12 FPS floor. See the
[exact-image physical report](../../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md).

![Cobalt Break, native 320×240 frame](native-evidence-001/preview-p0-cobalt-break.png)

![Six native-size Cobalt Break keyframes](native-evidence-001/motion-keyframes-p0.png)

The GIFs in `native-evidence-001/` show the captured route motion. Still frames
contain no HUD, test labels or overlays. Each scene render is 320×240; the
960×240 and 960×480 PNGs are contact sheets made by placing native captures
side by side, without scaling the render.

## What changed from the Stormglass Reach prototype

- Replaced the alternating island list with a pinched channel, transverse
  breached wall, stepped basalt headlands, sparse breach rubble and two broad
  world-anchored foam chevrons.
- Added a warm direct-RGB565 stormbreak and a clearer gap in the side cloud
  banks, while leaving the ocean palette controlled by the normal palette API.
- Moved the default horizon to row 82 and used a shorter maximum projection
  depth. The v2a ray work is capped at 48 samples per column instead of the v1
  cap of 80.
- Kept the 128×128 baked world, packed 4-bit material plane, indexed 320×240
  image, deterministic update path and optional parallel column projection.

The headlands deliberately loom around the gap. This is a stylized voxel sea
route rather than a physically simulated ocean or a continuous polygonal wall.

## Resource and work bounds

| Resource | Bound / observed host size |
|---|---:|
| Height map | 16,384 bytes |
| Packed material map | 8,192 bytes |
| Indexed native image | 76,800 bytes |
| Scene arena | 101,376 bytes (99 KiB) |
| Scene object | 1,600 bytes with host sample instrumentation; 1,280 without it in MSVC |
| Projection iterations | ≤48 per column; ≤15,360 per frame |
| Captured output | 320×240 RGB565 source, 76,800 pixels |

The arena is the exact scene allocation and includes the indexed image. Object
sizes are host compiler measurements, not an Xtensa linker-map result. The
host-only sample counter uses 320 bytes of per-column storage and reduces it
after all workers join, so enabling measurement does not introduce shared
counter writes during parallel projection. The 193-entry 16-bit reciprocal
table is read-only compiled data (386 bytes before linker placement).
Caller-owned RGB565 scanout buffers and framework memory are not included.
World synthesis runs during initialization; frame projection uses bounded
table-based fixed-point work. Physical runtime samples showed a 126,956-byte
minimum free heap and 86,004-byte minimum largest block. Median present time
was 35.123 ms; this benchmark did not read LCD GRAM or characterize long-term
fragmentation.

## Host build and checks

From the repository root, with CMake 3.20+ and a C++17 compiler:

```powershell
$scene = "experiments/voxel-worlds-003/scene-candidates-12fps-001/stormglass-v2a"
cmake -S $scene -B "$scene/build" -G "Visual Studio 17 2022" -A x64
cmake --build "$scene/build" --config Release
& "$scene/build/Release/stormglass_native.exe" "$scene/native-evidence-001"
python "$scene/analyze_native.py"
python "$scene/make_gallery.py"
python "$scene/make_checksums.py"
```

`native_preview.cpp` verifies deterministic replay for all three presets,
serial/parallel pixel parity through two simultaneous column ranges, horizon
restore and camera-height response. It captures 180 frames per preset and
records update, raster and combined host durations. The analysis script checks
frame order, visible frame variation and the hard 15,360-sample limit. Pillow
is required for the gallery script. `SHA256SUMS.txt` records the candidate
source, host executable, build inputs and generated evidence.

## Native host evidence

Measured on Windows 11 / AMD Ryzen 5 5600X with MSVC 19.38.33145, Release
optimization, CMake 3.31.6, 180 frames for each preset. These are desktop host
microseconds, not CYD estimates or FPS measurements.

| Preset / palette | Unique frame hashes | Projection samples, max | Update p50 / p95 / max µs | Raster p50 / p95 / max µs | Combined p50 / p95 / max µs |
|---|---:|---:|---:|---:|---:|
| Cobalt Break / Tidal | 180 | 15,360 | 184 / 288 / 393 | 91 / 190 / 227 | 274 / 467 / 567 |
| Ember Breach / Mineral | 180 | 15,360 | 178 / 279 / 421 | 90 / 157 / 202 | 267 / 449 / 572 |
| Green Tempest / Verdant | 180 | 15,360 | 178 / 287 / 431 | 90 / 150 / 171 | 272 / 437 / 582 |

These timings include the host-only sample counter. Target physical timing is
reported separately below; host microseconds are not CYD estimates or FPS
measurements.

## Physical target qualification

The installed O2 image was measured on mission COM28 (MAC
`b8:bb:11:82:b2:24`) at 240 MHz CPU and 40 MHz LCD. Each preset had three
repeated 96-frame cohorts at max scene parameters `(1,1)`, horizon row 32,
HUD off, 16-row window transfer, parallel raster and compute, and uncapped
full-frame output. Each sample generated and transmitted 76,800 pixels.

| Preset | Median | p95 | Max | Worst cadence | 12 FPS floor |
|---|---:|---:|---:|---:|---|
| Cobalt Break | 46,080 µs | 48,193 µs | 49,034 µs | 20.39 FPS | Pass |
| Ember Breach | 46,068 µs | 47,991 µs | 48,338 µs | 20.69 FPS | Pass |
| Green Tempest | 46,094 µs | 48,230 µs | 49,023 µs | 20.40 FPS | Pass |

Across 864 samples, pooled median/p95/max were 46,082 / 48,173 / 49,034 µs.
Minimum free internal heap was 126,956 B and the minimum largest block was
86,004 B. Telemetry-drop delta was zero for every cohort. The panel has no LCD
GRAM readback; no pixel-bus or long-duration endurance claim is made. See the
[combined v2 report](../../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md),
which retains exact image identity, raw UART and reproducible analysis.
The matched [window/stream A/B](../../evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md)
kept identical seed/frame/state hashes and raised mean cadence from 21.562 to
21.890 FPS; stream is selected on the mission CYD for the next audition.

## Provenance and qualification

- Repository starting revision: `1671aa12eabf3c48362a38bd02579a01575ad5e7`
  on `lab/voxel-worlds-001`; the shared working tree already contained other
  unrelated dirty work.
- v1 source used as a reference and left unchanged:
  `reef/stormglass_voxel.cpp`, SHA-256
  `bc7991adf5f351cc56bcec1e106e91b3436cab3599c9964e1014b0c388292850`;
  `reef/stormglass_voxel.h`, SHA-256
  `013afff0afcbbfeaca07cfe69f1a7a1a3495da4135ac9fafe2c0a2d99ce52b470`.
- v2a implementation started in `stormglass_v2a.cpp/.h`. The later target
  registration is in `src/population/population.cpp` and
  `include/visions/population/common.h`.
- Exact physical image SHA-256:
  `0d65a6a28662344d7052d944742bc15d22e73be358cf75c6ae69a24bf91ea132`; source
  tree SHA-256:
  `0ce3c10c0b5e04fa670dfd4504b71fa00b45d4f6a7b8e73fd951768e31bd7a51`.
- The timed campaign used COM28, 240/40 MHz clocks, horizon row 32, maximum
  scene parameters, parallel raster and compute, and three repeated 96-frame
  cohorts per preset. See the linked report for scope and raw evidence.

See `native-evidence-001/ANALYSIS.md`, `analysis.json`, the per-frame CSVs,
native PPM captures, GIF auditions and `SHA256SUMS.txt` for raw outputs.
