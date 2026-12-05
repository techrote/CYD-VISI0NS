# Citadel Pass: voxel scene candidate

**Status: host prototype complete; ESP32 integration and physical qualification pending.**

Citadel Pass is a native 320×240, low-camera flight through a stepped city canyon. It uses one deterministic 128×128 height field, a clear central avenue, paired gate towers, tiered masonry blocks, ramparts, material seams and three local colorways. The center lane bends slightly as the camera advances so the passage reads as a route rather than a static corridor. No text, HUD or test-pattern elements are drawn.

This module is standalone and is **not registered in the firmware scene list**. No firmware was flashed and no serial port was opened for this candidate. The timing values below come from Windows host rendering and must not be interpreted as CYD FPS.

## Native previews

All source captures are native 320×240 RGB565-derived images; PNG files are convenient lossless viewing copies.

![Brass Sepulchre, default framing](gallery/brass-default.png)

![Brass Sepulchre, lower horizon and higher camera](gallery/brass-steeper-high-eye.png)

![Cyan Ossuary palette](gallery/cyan-default.png)

The full view set includes the three presets, default and altered framing, maximum camera height, horizon-row endpoints, consecutive motion frames and draw-depth variants in `gallery/`. `gallery/visual-differences.json` contains the reproducible pairwise image comparisons and image hashes.

## Controls and visual trials

| Control | Implementation | Tested values |
| --- | --- | --- |
| Horizon row | Live view-only row, clamped to 32–144; default 76 | 32, 54, 76, 96, 144 |
| Camera height (`params.y`) | Maps 0.0–1.0 to eye height 27–55 map units | 0.0, 0.5, 1.0 |
| Route pace (`params.x`) | Maps 0.0–1.0 to 0.25–1.5 map units/update | 0.0, 0.55, 1.0 |
| Maximum draw depth | Compile-time experiment switch; default 84, allowed even values 24–84 | 84, 56, 48 |

The lower horizon row of 54 changes 49.65% of pixels against the default row 76 at the tested camera height. Raising the camera from `y=0.5` to `y=1.0` at row 54 changes 46.31% of pixels. A single camera update at `x=0.55` changes 35.26% of the default view’s pixels. These are host-image differences, not panel readbacks.

Reducing max depth from 84 to 56 cuts the maximum projection visits from 13,440 to 8,960 per frame (−33.3%); depth 48 cuts them to 7,680 (−42.9%). The default-84 and depth-56 previews remain visually legible, with 56 shortening the skyline and exposing more haze. Depth 48 removes additional distant structure and made the central passage less convincing in the host preview. Keep 56/48 optional pending physical acceptance.

## Resource and work budget

| Resource | Bound |
| --- | ---: |
| Arena allocation | 93,184 bytes (16,384-byte height map + 76,800-byte 8-bit indexed frame) |
| Local RGB565 palette | 512 bytes in the small scene object, outside the arena allocation |
| Existing 101,376-byte scene arena headroom | 8,192 bytes |
| Projection visits, depth 84 | 13,440 samples/frame |
| Projection visits, depth 56 | 8,960 samples/frame |
| Projection visits, depth 48 | 7,680 samples/frame |
| Silhouette span writes | At most 76,800 pixels/frame; the per-column top bound only moves upward |
| Background writes | 76,800 pixels/frame |
| Road-plane map checks | At most 66,240/frame at the minimum horizon row 32 |
| Road-plane writes | At most the road-check bound, and only for low cells inside the avenue |

The 12 FPS target permits 83,333 µs/frame (20 million CPU cycles at 240 MHz), including generation, RGB565 expansion, presentation and transfer. The host harness times generation plus conversion only; it does not prove that the ESP32 work stays within that limit. It also omits the LCD bus and task scheduling. Only physical 96-frame cohorts on the integrated candidate can establish whether the 12 FPS floor holds continuously.

## Host timing evidence

The harness was built Release/O2 with MSVC 19.38.33145.0 and ran 3,000 consecutive native-size update/render iterations per depth. In the retained run, median/p95 host times were 202/371 µs at depth 84, 136/262 µs at depth 56 and 121/226 µs at depth 48. These numbers are useful for checking the depth-bound work trend on this x64 host, not for extrapolating ESP32 throughput. Windows scheduling produced occasional millisecond-scale outliers; the harness preserves median, p95 and maximum in its console output.

## Reproduce

From the repository root, with CMake 3.20+, Visual Studio 2022 C++ tools and Pillow installed:

```powershell
& 'experiments/voxel-worlds-003/scene-candidates-12fps-001/citadel/generate_gallery.ps1'
python experiments/voxel-worlds-003/scene-candidates-12fps-001/citadel/analyze_gallery.py
```

Build a quality/depth alternative without changing the firmware build files:

```powershell
$src = 'experiments/voxel-worlds-003/scene-candidates-12fps-001/citadel'
cmake -S $src -B "$src/build-depth-56" -G 'Visual Studio 17 2022' -A x64 -DVISIONS_CITADEL_MAX_DEPTH=56
cmake --build "$src/build-depth-56" --config Release
& "$src/build-depth-56/Release/citadel_capture.exe" --preset 0 --horizon 54 --eye 1 --frames 160 --output "$src/gallery/depth-56-steeper-high-eye.ppm"
```

`capture.cpp` accepts `--preset 0..2`, `--horizon 32..144`, `--eye 0..1`, `--speed 0..1`, `--frames N`, `--bench N`, and `--output path.ppm`. The output file itself carries no diagnostics or overlay. `qualification-logs/host-qualification.log` retains build and run output; `provenance.json` pins the candidate source, executables and gallery hashes.

## Candidate source and provenance

- Scene implementation: `citadel_scene.cpp`, factory declaration: `citadel_scene.h`.
- Native-only capture harness: `capture.cpp`; local CMake target: `CMakeLists.txt`.
- Rebuild and view generation: `generate_gallery.ps1`.
- Pairwise visual comparison: `analyze_gallery.py` and `gallery/visual-differences.json`.
- Exact source/build/gallery hashes and host timing summary: `provenance.json`.
- The implementation is fixed-point/integer for the per-frame voxel passes; floating point is used only to map exposed normalized control values.
- The height field is generated once during `init()`. Update/render performs no heap allocation.
- Rendering writes directly to a cached 8-bit scene index plane; `renderSpan()` expands the local 256-entry RGB565 table.
- The renderer is deterministic for the same seed, preset, route, eye height, horizon and depth build.

## Next qualification step

Integration owner should add the candidate to the scene registry on an isolated branch, compile the normal O3 CYD image, then run identical 96-frame on-device cohorts at depths 84/56/48 and horizon/eye combinations. Capture UART timing evidence, heap floors, generated/transmitted pixels and loss counters; get a physical visual check before choosing any reduced-depth preset. Keep depth 84 as the quality default unless physical timings require a lower bound and the resulting image is accepted.
