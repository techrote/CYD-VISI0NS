# Skyreef Run / Cloudreef Run: performance-minded voxel scene prototype

This is a standalone candidate for a new native-resolution voxel flight scene. It is kept under `experiments/` and is **not registered in the firmware**. It leaves the active COM28 horizon-control image and its source fingerprint untouched.

The camera flies through a clear central route between alternating stepped mesas. Version 002 broadens and flattens the mesa crowns, adds a bounded shadow/air gap beneath their overhangs, uses a coarser cloud deck, and captures each intended palette: Opal Archipelago / Mineral, Teal Cloudsea / Tidal, and Nightglass Reach / Ion. A warm sun, layered cliff materials and sparse opal shards give the route a distinct floating-archipelago silhouette. The display is rendered directly at 320×240; the native scene code does not scale a lower-resolution frame.

![Skyreef v002 native host contact sheet](native-evidence-002/contact-sheet.png)

Representative animated host renders: [Opal Archipelago](native-evidence-002/motion-p0.gif), [Teal Cloudsea](native-evidence-002/motion-p1.gif), [Nightglass Reach](native-evidence-002/motion-p2.gif). The earlier v001 images and records remain preserved in `native-evidence-001/`.

## Performance design

- One 128×128 height map, one packed 4-bit material map, and one 320×240 indexed image use exactly **101,376 bytes** of scene arena.
- The projection visits at most **44 depths × 320 columns = 14,080 map samples per update**. It stops each column as soon as the foreground reaches the top of the screen. Native work-count tests observed maxima of 14,080 / 14,080 / 13,750 across the three palettes. The full 320×240 output is still generated and sent; this prototype does not reduce image quality or use partial LCD updates.
- Depth division uses a bounded reciprocal lookup and a one-step exact correction. Material-specific color and fog are selected once per depth sample; the vertical span uses compact integer banding.
- The frame buffer is cleared and projected into disjoint columns. The scene advertises `supportsParallelUpdate()` and partitions the 320 columns through the existing `ComputeExecutor`; the serial path remains deterministic.
- `init()` builds the fixed world map once. `update()` performs no heap allocation. A horizon command immediately rebuilds the view without advancing the route.
- Maximum indexed output writes are 76,800 pixels. RGB565 expansion remains in `renderSpan` and still happens for all 76,800 pixels.

The owner-set **strictly-over-28-FPS goal is not yet demonstrated**. The native timing campaign below is x64 host evidence only. No CYD binary containing this scene has been built or installed, and no COM28 timing has been captured. At 40 MHz, a full 153,600-byte RGB565 frame has a 30.72 ms wire-only lower bound (32.55 FPS before driver and CPU work); measured frame timing must determine whether this scene can fit inside the remaining budget. The physical campaign should record every frame, not just an average, and report worst, p95 and deadline misses at the approved 240 MHz CPU / 40 MHz LCD clocks.

## Native checks

The self-contained Release harness executes three presets, 96-frame deterministic replay checks, immediate horizon-change/restore checks, and 180 measured frames per preset after a 16-frame warm-up. It captures RGB565 hashes, update/raster host time and native-resolution PPM samples. Four fixed RGB565 golden hashes per preset are checked on frames 0, 59, 119 and 179. `visual-regression-p{0,1,2}.csv` records preset, palette, frame and hash. Those host times are useful only for relative code changes on this same machine; they are not Xtensa or LCD measurements.

Build and run from the repository root:

```powershell
cmake -S experiments/voxel-worlds-003/prototype-skyreef-performance-001 `
  -B out/skyreef-performance-001 -G "Visual Studio 17 2022" -A x64
cmake --build out/skyreef-performance-001 --config Release --parallel
out/skyreef-performance-001/Release/skyreef_native.exe `
  experiments/voxel-worlds-003/prototype-skyreef-performance-001/native-evidence-002
python experiments/voxel-worlds-003/prototype-skyreef-performance-001/make_gallery.py `
  --evidence experiments/voxel-worlds-003/prototype-skyreef-performance-001/native-evidence-002
```

The v002 harness prints per-preset x64 update/raster p50, p95 and maximum. Raw 180-frame records for every preset are in `native-evidence-002/native-timing-p{0,1,2}.csv`; RGB565 PPM captures, visual golden records, the contact sheet and GIFs are alongside them. The reproducible final native run reported:

| Preset | Update p50 / p95 / max (µs) | Raster p50 / p95 / max (µs) | Combined p50 / p95 / max (µs) |
|---|---:|---:|---:|
| Opal Archipelago / Mineral | 122 / 265 / 277 | 196 / 289 / 427 | 314 / 551 / 564 |
| Teal Cloudsea / Tidal | 148 / 213 / 374 | 208 / 262 / 292 | 362 / 468 / 605 |
| Nightglass Reach / Ion | 135 / 210 / 295 | 203 / 262 / 325 | 335 / 462 / 569 |

All three runs used the native sample counter and remained under the 14,080 per-frame bound. The harness reports `PASS native serial/parallel replay, horizon endpoints, visual captures, and three-preset campaigns`, with 540 measured frames total and 101,376 arena bytes. These values must not be converted to CYD FPS or used as a guarantee; use the target benchmark plan above for actual qualification.

The standalone target-compiler check passed with Xtensa GCC 8.4 using `-O2 -Wall -Wextra -Wconversion -Werror=conversion -fsyntax-only`; its record is `native-evidence-002/xtensa-syntax.txt` and `xtensa-syntax-exit.txt`. That confirms compiler acceptance, not a linked firmware image or speed.

## Current limits and integration

This prototype deliberately does not edit the active firmware fingerprint inputs. To integrate it later:

1. Copy `skyreef_voxel.cpp` and `skyreef_voxel.h` into `src/population/`.
2. Append a `SkyreefIndex` and scene-factory declaration in `include/visions/population/common.h`.
3. Include the header in `src/population/population.cpp`, append matching `SceneInfo` metadata (state budget 101,376 bytes), and add the factory case. Keep it append-only so existing indices remain stable.
4. Rebuild the exact OTA environment, regenerate its source fingerprint/package, install through the resident updater, and qualify the first-frame self-test before physical benchmarking.

Physical comparison should first run all three presets with automatic horizon, serial projection and then the existing parallel compute path. Hold palette, seed, parameters, 16-row strip, transport mode and clocks fixed. Capture repeated 96-frame cohorts across speed/eye-height endpoints and both transport modes; report median/p95/worst frame interval, max scene-update time, max raster time, LCD ownership time, heap and largest free block, state/frame hashes, and deadline misses against 35.714 ms. Keep any reduced draw distance or reduced-detail preset separate and visibly optional.

## Evidence boundary

| Evidence | Result | Scope |
|---|---|---|
| MSVC Release harness | Passed | Three presets; 540 measured frames; 101,376-byte scene arena |
| Replay / horizon checks | Passed | Three presets, serial/four-thread state and pixel parity, immediate horizon reprojection and auto restore |
| Visual golden checks | Passed | 12 exact RGB565 hashes across the three intended palettes |
| Projection sample cap | Passed | Measured maxima 14,080 / 14,080 / 13,750; hard upper bound 14,080 |
| Xtensa GCC syntax check | Passed | Source acceptance with conversion warnings as errors |
| >28 FPS at all times | **Unverified** | Requires a linked firmware image and repeated physical COM28 measurement |
| LCD visual acceptance | **Unverified** | PPM renders are software output, not panel readbacks |
