# Rift Causeway — low-camera voxel prototype

**Status:** host visual/work-count prototype plus standalone C++ scene candidate. The candidate is not registered in the application, target-built, or physically qualified yet. The 20 FPS goal is a per-frame engineering target, not a result. The acceptance gate is strict: every measured inter-present sample must be at or below 50,000 µs in every preset.

The accepted default camera remains horizon row 72 and 96-cell ray depth. A
more downward, shorter-distance trial (row 66, depth 80) made the orange, blue
and magenta themes read worse and was rejected after visual review. Its Python
preview and native C++ parity output remain under `generated-iso-v1/` and
`generated-native-iso-v1/`; the selected depth remains 96. The shared runtime
horizon control now lets an operator audition absolute rows 32–144; `-1` keeps
the scene's accepted row 72 default. A control change is applied during
`update()` and participates in the scene state hash.

The camera follows a narrow fault channel through terraced walls. World-anchored stone ribs approach along the route; a glowing fault seam, packed strata and occasional glass fins give each pass a different read. The three full-quality presets use the same bounded geometry with separate palettes and map seeds. This revision pitches the camera down slightly by moving the horizon from row 96 to row 72 and shortens the visible ray distance from 128 to 96 world cells. The view remains low and close, while showing more of the canyon floor. Preview files are native **320×240**; no scene scaling or UI/text overlays are used.

## Native-resolution auditions

| Amber Rift | Blue Glass Rift |
|---|---|
| ![Amber Rift at 320 by 240](generated-v3/amber-rift-native-320x240.png) | ![Blue Glass Rift at 320 by 240](generated-v3/blue-glass-rift-native-320x240.png) |

![Cinder Crown at 320 by 240](generated-v3/cinder-crown-native-320x240.png)

Each preset also has a 36-frame [native-resolution animation](generated-v3/amber-rift-motion.gif) (Amber), [Blue Glass](generated-v3/blue-glass-rift-motion.gif), and [Cinder Crown](generated-v3/cinder-crown-motion.gif). The [route contact sheet](generated-v3/three-presets-contact-sheet-640x480.png) shows the first frame of each preset. Every animation frame remains native 320×240; the sheet only places them side by side. Previous-camera previews remain in `generated-v2/` for comparison.

The C++ candidate's final frames from the 36-update native parity route are also preserved: [Amber Rift](generated-native-v2/Amber-Rift-final.png), [Blue Glass Rift](generated-native-v2/Blue-Glass-Rift-final.png), and [Cinder Crown](generated-native-v2/Cinder-Crown-final.png). These are native host renders, not LCD captures.

## Renderer concept

The host prototype precomputes a periodic 128×128 height/material world, then marches each of 320 screen rays from near to far in two-world-cell steps, to a maximum depth of 96 cells. The horizon is at row 72, giving the low camera a slightly more downward pitch. For each ray, a `ceiling` bound records the first visible vertical span. Once it reaches the top of the screen, that ray stops. This keeps the ordinary path materially below the 48-sample-per-column maximum and avoids filling the same pixels repeatedly. The sparse arches are drawn as a bounded geometric layer over the terrain and intentionally read as monumental route gates. The host preview does not implement a per-pixel depth buffer; target audition must decide whether their stylized overdraw reads well against nearer rock.

The host path uses Pillow, Python integer arithmetic and a floating-point sine for world construction/animation. Its output and operation counters are for visual design and work-bound comparison only. They do not model ESP32 cycles, cache/IRAM effects, display DMA, SPI waits, or physical frame cadence.

### C++ scene arena budget

| Buffer | Bytes | Representation |
|---|---:|---|
| Height map | 16,384 | 1 byte × 128 × 128 |
| Material map | 8,192 | 4 bits × 128 × 128, 8 material values |
| Indexed frame | 76,800 | 1 byte × native 320 × 240 |
| **Scene arena allocation** | **101,376** | Exact allocation requested by `RiftVoxel::init` |

The scene uses no extra arena scratch and allocates no second framebuffer or depth buffer. The shared 169-entry depth-reciprocal table and three 65-color theme tables are compile-time constants. The scene object holds the base route and a per-frame camera-fraction centerline cache: 512 bytes total for those two `uint16_t[128]` arrays, plus pointers, camera, seed, horizon and frame state. Exact target `sizeof(RiftVoxel)` must still be collected by the Xtensa build. The arena total excludes pipeline DMA strips and that scene object.

The direct per-frame map-sample upper bound is now `320 × 48 = 15,360`. In the revised 36-frame host routes, the worst observed counts were:

| Preset | Maximum map samples/frame | Maximum overdraw pixel writes/frame | Distinct frames |
|---|---:|---:|---:|
| Amber Rift | 5,630 | 74,211 | 36 / 36 |
| Blue Glass Rift | 6,353 | 73,631 | 36 / 36 |
| Cinder Crown | 6,081 | 73,826 | 36 / 36 |

These are deterministic operation counts, not timings. The overdraw counter covers terrain spans only; sky and arch drawing are excluded. The frame buffer is one byte/pixel; the display still transmits 153,600 RGB565 bytes per full frame. At the CYD's documented 40 MHz LCD clock, the raw SPI transfer lower bound is about 30.72 ms/frame before commands, DMA gaps, computation, scheduling and panel behavior. A 20 FPS target permits 50 ms/frame total, leaving at most 19.28 ms for all other costs if transfer cannot overlap computation. The target must therefore be measured with the physical DMA/pipeline path.

## Reproduce and verify

From this directory:

```powershell
python -m pip install Pillow
python render.py --frames 36 --frame-ms 50 --outdir generated-v3
python render.py --frames 36 --frame-ms 50 --outdir generated-v3-repeat
python -m py_compile render.py
```

The repeated camera-revision runs match exactly for all 108 RGB frame hashes and per-frame map-sample counts. All 36 frames in each preset have distinct output hashes. Per-frame results are in [`generated-v3/all-frame-work-counts.json`](generated-v3/all-frame-work-counts.json); the per-preset CSV and summary JSON files are beside the images. `generated-v2/` and `generated-v2-repeat/` preserve the earlier camera for A/B review.

The earlier `generated/` folder preserves the first overdraw-heavy iteration (roughly 4 million estimated pixel writes/frame); it was superseded by the near-to-far ceiling pass. `generated-optimized/` preserves the intermediate projection version. No failed visual or work-count iteration was removed.

## Target integration and acceptance

The C++ candidate implements the host design with integer map construction and fixed-point camera/projection work. It builds the centerline once at initialization with the shared sine table; it performs no trigonometry in the per-frame ray loop. Its default horizon is row 72, and each output column checks at most 48 two-cell depth samples to a maximum of 96 cells, with a ceiling early-out. Terrain writes disjoint columns, while the bounded route ribs are drawn afterward. The direct indexed image and material map avoid a depth buffer and second color framebuffer.

### Camera-fraction and ray-step optimization

For each frame, Rift now interpolates the 128-entry wrapped centerline at the
current camera Q8 fraction once per map row, before column traversal. This caps
that interpolation at 128 calls per frame instead of up to 15,360 in the
maximum-depth path (120× fewer, or 99.17%). Each screen column also computes its
two-cell lateral ray step once, then advances the wrapped offset by addition
for each depth sample; this replaces up to 15,360 ray-times-depth products with
320 setup products and bounded adds. These are source-level operation bounds,
not measured cycle savings. Arena use stays exactly 101,376 bytes; the cache
adds 256 bytes to the scene object (512 bytes for the base and frame tables
together). The state hash includes the effective horizon but excludes the
derived centerline cache.

MSVC native runs validate the bounded horizon control: auto (`-1`) matches the
explicit default row 72, rows 32 and 144 produce different pixels and state
hashes, and out-of-range inputs 31/145 clamp to 32/144. Initial and final PPMs
for all three default-row presets remain byte-identical to the pre-optimization
camera-002 evidence. Full native serial/split-range parity still passes for all
36 updates in each preset. The exact comparisons and commands are in
[`native-check-003.txt`](native-harness/native-check-003.txt).

1. Register the new factory and metadata while preserving existing scene indices. Add a preset-selection path for all three themes.
2. Build O2 for the classic ESP32 target. Confirm Xtensa compilation, app/slot sizes, the exact 101,376-byte arena allocation, scene-object heap use, free internal heap, and largest free block.
3. Collect target `sim_us`, `raster_us`, `present_us`, `steps`, and every inter-present interval for each preset. Suggested qualification is at least 96 intervals per preset over repeated captures. The gate is strict: **every measured interval must be ≤50,000 µs**. A percentile or average cannot compensate for a miss.
4. Audition all presets at native 320×240 with the HUD off. Compare visual structure against the host previews, including route coherence, visible motion, and corruption. Native software hashes are not LCD readbacks.

No quality-reducing fallback is proposed. If any preset misses the target, profile it first and retain the full-quality image as the reference. Any cheaper variant should be separately named and opt-in.


## Standalone C++ Scene candidate

The target-style implementation is now in [`src/population/rift_voxel.h`](../../../src/population/rift_voxel.h) and [`src/population/rift_voxel.cpp`](../../../src/population/rift_voxel.cpp). It exports `kRiftVoxelInfo` and `makeRiftVoxel()` but is deliberately not registered in the application yet. Root owns that integration and the consolidated O2 target build/physical campaign.

The C++ renderer uses the same three presets and material structure. It builds its 128×128 height/material maps once, uses a Q8 centerline and reciprocal depth projection, then marches up to 48 samples per screen column from near to far, to a maximum depth of 96 cells. Its default horizon is row 72; update-time overrides are clamped to rows 32–144 and included in `stateHash()`. The loop exits when the projected ceiling reaches row zero. Projection columns can run through `ComputeExecutor`; its ranges write disjoint columns. A compact 3×65 RGB565 theme table is `constexpr` data, and the material map uses four packed bits per cell. The engine-level palette is currently ignored so the three scene themes stay fixed; root may decide whether global palette modulation should be added during integration.

The independent native harness in [`native-harness/`](native-harness/) compiles the actual C++ scene files with MSVC. It checks all three presets, the exact 101,376-byte arena allocation, serial versus split-range executor output/state parity across 36 updates per preset, distinct animation frames, horizon default/range/clamp semantics, and Rift's view-only setter. The separate [`app_horizon_native.cpp`](native-harness/app_horizon_native.cpp) harness links against the complete native `visions_core` build to exercise App's fresh-selection and paused setters. Native 320×240 PPM previews are in [`generated-native-view-hook-001/`](generated-native-view-hook-001/). These default-framing PPMs match the initial/final outputs in `generated-native-v2/` byte for byte; that earlier directory also contains PNG companions for viewing. The split-range executor in this host harness is synchronous; it verifies work partition correctness, not dual-core speed.

Native check command on the current Windows installation:

```powershell
$cmake = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
& $cmake -S experiments/voxel-worlds-003/prototype-rift-causeway-23fps/native-harness `
  -B out/rift-voxel-horizon-001 -G "Visual Studio 17 2022" -A x64
& $cmake --build out/rift-voxel-horizon-001 --config Release
& out/rift-voxel-horizon-001/Release/rift_voxel_native.exe `
  experiments/voxel-worlds-003/prototype-rift-causeway-23fps/generated-native-horizon-001
```

Recorded camera/kernel/view-hook result: all three presets initialized at exactly 101,376 arena bytes; serial and split-range output/state matched through all 36 updates; each preset produced 37 distinct output hashes including its initial frame. The new scene setter rebuilds the existing indexed projection at the current camera/frame without allocating or advancing animation. A native App harness verifies fresh-scene override delivery, paused row-32 changes, unchanged App frame count, automatic restoration, and auto/explicit-H72 equality for every preset. Native 320×240 output is preserved in [`generated-native-view-hook-001/`](generated-native-view-hook-001/) and the combined run log is [`native-check-004.txt`](native-harness/native-check-004.txt). The previous C++ camera output remains in `generated-native-v2/` with [`native-check-002.txt`](native-harness/native-check-002.txt), and the earlier C++ camera output remains in `generated-native/` with [`native-check-001.txt`](native-harness/native-check-001.txt). The split executor runs its two ranges sequentially, so this proves deterministic partition correctness only. Xtensa `-fsyntax-only` passes; a full target build and physical FPS are still unmeasured.

### Root integration checklist

1. Append a stable scene index in `include/visions/population/common.h`, declare the factory, and register `kRiftVoxelInfo`/`makeRiftVoxel()` in `src/population/population.cpp`.
2. Add `src/population/rift_voxel.cpp` to the native build source list if that list is explicit. PlatformIO’s existing `+<population/>` source filter already covers it.
3. Build O2 for the classic ESP32 and confirm the implementation compiles against Xtensa as well as MSVC. Check app and slot sizes, scene allocation, scene-object heap use, free internal heap and largest block.
4. Audition all presets on the LCD at native resolution with HUD off. Require the strict **all samples ≤50,000 µs inter-present** gate over repeated captures before reporting 20 FPS achieved. Record p95 and max as diagnostics, but they do not replace the all-samples gate.

No target firmware or hardware has been changed by this standalone addition. The 20 FPS acceptance target remains unqualified.
