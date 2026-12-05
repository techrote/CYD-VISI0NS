# Canopy voxel corridor — strict 20 FPS gate study

This is one isolated low-camera jungle proposal for the classic CYD. The
camera follows a winding creek through stepped voxel banks while a small set
of pre-baked, block-edged canopy sprites adds the forest layers. It renders at
native **320×240**. The sprite tiers are authored at fixed pixel sizes and
drawn 1:1; the scene uses no lower-resolution framebuffer, scaling filter,
HUD, text, or test-pattern overlay.

The latest camera audition is pitched a little farther down than the prior
host baseline and shortens the far terrain/tree cutoff. It uses horizon row 54,
terrain depth 32 and tree cutoff 31 cells; the baseline used row 60, depth 36
and cutoff 35. This gives the stepped creek and banks more of the screen while
keeping the route close to the camera. The engineering
gate is **at most 50,000 µs for every inter-present sample in every preset**,
equivalent to a 20 FPS minimum with no tolerated over-budget sample. The three
intended looks are **Mosslight Creek**,
**Amberbreak Shallows**, and **Deep Canopy Basin**. This folder contains a
fixed-point host preview, bounded source-work counts, and an isolated target
scene implementation. There is no CYD timing or physical visual acceptance
here, so the gate remains unverified.

## Native preview

![Mosslight Creek at native 320×240](evidence-native-011/preview-preset-0.png)

![Before and after camera framing, same preset and frame](evidence-native-011/camera-before-after.png)

The 36-frame contact sheet keeps every source frame at native size:

![The three native presets at the start and end of their routes](evidence-native-011/contact-sheet.png)

The water facets and trees are world-locked, so the camera advances along the
curved centerline and produces parallax. Each preset changes the centerline,
creek width and terrain palette while keeping the same bounded raster workload.
The tree atlas uses four distinct silhouettes and four distance tiers. The
source pixels are quantized to a transparent plus three-colour, 2bpp
representation; the preview uses those same quantized pixels.

## Reproduce the host evidence

From this folder:

```powershell
python render_canopy_voxel.py --frames 36 --outdir evidence-native-repro
```

The runner writes `preview.png`, one preview and motion GIF per preset,
`contact-sheet.png`, `work-counts.json`, `work-counts.csv`, a packed 2bpp
sprite atlas and its offset index. It uses Pillow for image output. Camera rays, map coordinates,
projection, route phase and height values use bounded integer/Q-format math;
floating point is used only to create a host sine lookup table and derive the
route-heading fixture. Target firmware uses the existing integer sine table
and a bounded linearized heading from the route slope; neither enters the
per-pixel ray loop.

The earlier 36-frame-per-preset host baseline is in
[`evidence-native-010`](evidence-native-010/). The current camera audition is
in [`evidence-native-011`](evidence-native-011/); its repeated render is in
[`evidence-native-011-repeat`](evidence-native-011-repeat/). Every tile is a
direct 320×240 render, not a scaled preview. Earlier `evidence-native-*`
folders retain design iterations, including the initial projection bug and
subsequent visual adjustments.
The host run and source hashes, base revision, and qualification boundary are
recorded in `source-provenance.json`.

## Bounded target design

The map has a 128×128 toroidal layout. The target source stores ground height
as Q3 in one byte per cell and the 4-bit terrain material in half a byte per
cell. The generated sprite atlas and span descriptors are immutable flash
data.

| Resource or work | Budget / final host observation |
|---|---:|
| Height map, 128×128, 8-bit Q3 | 16,384 B |
| Packed 4-bit material map | 8,192 B |
| Native indexed 320×240 field | 76,800 B |
| Scene arena total | **101,376 B** |
| 2bpp sprite pixels, row-padded | 8,200 B flash |
| 3-byte row-run descriptors | 3,414 B flash |
| Maximum depth map lookups | 9,920 / frame (320 columns × 31 samples) |
| Maximum row-run descriptors visited | 2,042 / frame |
| Maximum sprite pixel writes from tier caps | 45,710 / frame |
| Mean row-run sprite writes over 36 frames | 7,480 / frame |
| Mean visible trees over 36 frames | 16.33 (maximum 21) |
| Terrain fill writes over 36 frames | mean 56,027 / frame (maximum 56,324) |
| Final output area | 76,800 native pixels / frame |

Compared with `evidence-native-010`, the 011 camera lowers the horizon by six
rows and shortens the ray/tree range. Across 108 host frames, mean visible
trees fall from 19.19 to 16.33, mean sprite pixels from 9,543 to 7,480, and
mean sprite-span tests from 1,057 to 847. The steeper view raises mean terrain
fill writes from 54,593 to 56,027 and maximum writes from 54,911 to 56,324.
This is a visual/work-shape tradeoff, not evidence of a frame-rate gain. The
user accepted the revised forest framing; target timing and LCD review remain
pending. The common serial command `horizon ROW` (32–144) now feeds the camera
projection; `horizon auto` restores row 54. The control is live during the
normal animation and adds no scene buffer. This control is not in the installed
firmware until the next application package is qualified.

The arena budget exactly matches the current 101,376-byte scene state size;
that is a design fit, not evidence of free heap or largest-block headroom on the
CYD. A target admission should first measure the actual arena allocation,
initialization peak, remaining internal heap and largest block. The fixed tree
anchor route and sprite tables should remain in flash; do not copy them into
the scene arena.

The target renderer can trace each screen column from near to far and fill
non-overlapping ground spans using a per-column ceiling. A fixed maximum of 31
map samples bounds depth work. Trees beyond 31 world cells are culled. The row-run sprites skip transparent texels and
use the per-tier limits in `work-counts.json`; keep those limits in the measured
candidate rather than allowing runtime density to grow without bound. Height
quantization to Q3 is 1/32 world unit. The host renderer currently keeps Q8
map values to make the reference easier to inspect.

The 2bpp atlas uses code 0 as transparent and codes 1–3 for shaded leaf / bark
colors. Its four species silhouettes are broadleaf, columnar, umbrella and
split-crown variants. `sprite-atlas-2bpp.bin` and `sprite-index.json` are the
packed source evidence; the PNG atlas is a visual aid only.

## Isolated target source

The C++ scene source is `src/population/canopy_voxel.cpp`, its factory
declaration is in `canopy_voxel.h`, and the generated flash sprite tables are
in `canopy_voxel_assets.h`. The implementation uses a fixed 101,376-byte
arena (Q3 height map, packed materials, and native 320×240 indexed image),
fixed object arrays for at most 108 route trees and 34 selected billboards,
and the same 8,200-byte pixel / 3,414-byte run-descriptor atlas budget. It
precomputes terrain and sprites in `update`, then copies direct RGB565 values
in `renderSpan`; the direct scene colors intentionally preserve these three
looks across the app's general palette choices.

The scene is deliberately not registered. Root integration can add
`makeCanopyVoxel()` to the population registry after the comparative source
build, without changing its identity as an isolated candidate. PlatformIO's
existing `+<population/>` filter and CMake's population source glob already
include the files. `ROUTE PACE` controls fixed-point route advance;
`CANOPY DENSITY` varies the bounded tier caps from 75% to 100%. The maximum
host operation count uses all four tier caps. The class object also carries
fixed route and selection arrays outside the arena; its exact target size and
remaining internal heap must be recorded during qualification.

## Qualification still required

Before this can be called a CYD effect, integrate it as a distinct registered
scene without changing the existing worlds, build it with the experimental
serial-OTA target, record the full source and app hashes, and capture the
matched 36-frame worst-preset workload on COM28. Measure simulation, raster,
presentation interval and p95/max separately at the approved 240/40/40 MHz
clocks. Exercise all three presets, the complete camera wrap, repeated scene
transitions, heap/largest-block stability, and the row-run overflow bounds.

Acceptance is strict: every recorded inter-present sample in every preset must
be at or below 50,000 µs. Report any over-budget sample and retain quality-only
variants separately. Compare the quantized sprites against the existing lush
jungle reference on the actual LCD. The host work counts are not a CPU-cycle
model, and the screenshots are renderer outputs, not LCD captures.
