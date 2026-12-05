# Verdant Sink

Verdant Sink is a low-camera voxel jungle flyover with three palettes: Mosslight Gorge, Amberbreak Hollow, and Deep Cyan Basin. The native host prototype and its audition renders live here. The separately ported firmware implementation is registered as `verdantsink` in the target project.

## Current qualification

The corrected target implementation has passed a repeated physical stress run on the mission CYD. All **864 Verdant Sink frame samples** across nine cohorts met the 12 FPS deadline. The observed Verdant Sink median was **71,676 µs**, p95 **72,796 µs**, and maximum **73,323 µs** (slowest observed cadence **13.64 FPS**). At this tested operating point the scene has about **10.5 ms** of frame-time headroom beneath the 83,333 µs deadline.

The run used native 320×240 RGB565 rendering, O2, a 240 MHz CPU, 40 MHz LCD SPI, 16-row window transfers, dual-core raster and compute, normalized route pace and eye height 1.0, and horizon row 32. Minimum free heap was **127,020 bytes** and minimum largest free block was **86,004 bytes**. These are results for the documented setup, not a guarantee across different parameters or transport modes.

The exact application image has SHA-256 `cf365ff510855d192faa80e6621fcf589336c07c26123d485b7e1551ff33b16c`; the qualified source-tree fingerprint is `375f40b016d68a6b8d29dc678a981af4c82e43d144b4c187c0e6abff053d92b1`. See the [physical results](../../evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md) for the full cohort table and raw evidence pointers.

This campaign measured UART timing and firmware-rendered frame hashes. The CYD provides no LCD GRAM readback, so these measurements do not prove exact panel pixels or optical presentation quality. The campaign is a repeated stress qualification, not a multi-day endurance test.

## Host prototype and target port

[`jungle_scene.cpp`](jungle_scene.cpp) is an isolated native host prototype used for scene design, parameter comparisons, and preview generation. It is not the firmware translation unit. The separately ported target code is [`verdant_sink_voxel.cpp`](../../../../src/population/verdant_sink_voxel.cpp), registered under scene ID `verdantsink`. The two implementations have related rendering logic, but their sources are distinct and are tracked separately in the manifest.

The spatial-coherence correction keeps canopy geometry and terrain in a shared camera-space projection:

- Tree depth is carried in Q8 precision, reducing rounding jumps as trees move along the route.
- Tree candidates are positioned from the route center at their own world row, so foreground and distant trunks follow the same camera path as terrain.
- Terrain height uses a Q8 vertical projection derived from the same depth scale as the tree projection.
- Sprite bottoms are clipped against the terrain depth buffer, preserving ground occlusion as the route bends.

These changes address the previous impression that terrain, trunks, and canopy were sliding in separate dimensions, particularly when the camera approached geometry. The target implementation's corrected image was the one exercised in the physical report above.

## Native previews

The comparison panel contains the three scene palettes, three camera-height views, and three horizon settings. These are native-resolution host renders from the corrected candidate source.

![Verdant Sink native host comparisons](previews/jungle-comparison.png)

The animation sample is a short, palette-stable GIF assembled from 12 distinct native frames. The individual PPM frames are retained alongside it for reproducibility.

![Verdant Sink motion preview](previews/motion/verdant-sink-motion.gif)

The pre-correction and corrected audition images remain available in [`evidence/spatial-coherence-before-001/`](evidence/spatial-coherence-before-001/) and [`evidence/spatial-coherence-after-002/`](evidence/spatial-coherence-after-002/).

## Host timing and reproducibility

The latest native run is [`host-run-002.txt`](evidence/spatial-coherence-after-002/host-run-002.txt). On the recorded Windows x64 Release `/O2` host run, Mosslight Gorge measured 579 µs median / 857 µs p95 / 1,864 µs maximum across 200 samples; Amberbreak Hollow 659 / 887 / 1,110 µs; and Deep Cyan Basin 646 / 851 / 1,361 µs. These are host-kernel timings only. They must not be interpreted as ESP32 frame rates; use the physical report for target performance.

To rebuild the native preview executable with CMake, then generate and validate the canonical gallery and motion outputs:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
python .\make_gallery.py
python .\make_manifest.py
```

The preview executable's options and host workload are in [`preview.cpp`](preview.cpp). The manifest records SHA-256 provenance for both the host candidate and separately ported target source, canonical previews, and the physical qualification report. Its physical application and source-tree fingerprints identify the image exercised in that report.

