# Skyreef and Saltglass cross-review

This review reads both standalone C++ implementations, their native harnesses,
run logs, compiler evidence and rendered contact sheets. Neither prototype was
modified. Both FPS goals remain **unverified on the CYD**.

## Comparison

| Area | Skyreef / Cloudreef Run | Saltglass Dunes |
|---|---|---|
| Visual logic | Alternating floating mesa forms bracket a forward route; the sun and cloud-colored lower field establish an open sky scene. The current contact sheet reads as tall, narrow spires rising from a noisy sea more readily than as broad floating mesas. A heightfield also has no true underside or overhang, so the islands can read as peaks rooted in the cloud deck. | A meandering salt ribbon points down the middle of a warm or cool desert. The image has clear voxel terraces and attractive palettes. In the current atlas, the two high shoulders converge toward a central notch and frame the ribbon as a valley or draw. The README already identifies this spatial read. |
| Camera / spatial read | Camera route follows a shallow centerline between alternating left/right islands. Movement and clear foreground route read well in the animation. The shapes appear tall because of lift values 32–40 over a continuous baseline and narrow island radii. | Camera follows the ribbon at a low angle. The central route is clear, but the repeating `z / 16` fold term creates similarly aligned transverse crests on either side; that symmetry creates the corridor impression. |
| Bounded projection work | At most **14,080** depth samples (44 × 320); early termination occurs when the column ceiling closes. Depth projection uses a reciprocal plus exact correction. Each column’s ceiling clips spans, so output writes are bounded by 76,800 pixels after a full-frame clear. | At most **11,520** depth samples (36 × 320); one of the two lower bounds. Each column visits a precomputed projected-row table and writes only the newly exposed span, also capped at 76,800 pixels after clear. The projection table has 1,369 bytes. |
| Arena and scratch | Exactly **101,376 arena bytes**: 16,384 height + 8,192 packed material + 76,800 indexed frame. Small camera/sky scratch lives in the scene object. No per-frame heap allocation is reported. | Exactly **101,376 arena bytes** with the same three buffers. Scene-object scratch is reported at about **2.1 KiB**, including the projected-row table, rays and route centers. No per-frame allocation or floating-point projection is reported. |
| Deterministic/native checks | Three presets: 96-frame serial/four-thread state and RGB565 hash parity; horizon row 54 changes the view and `auto` restores exact state and pixels. Three campaigns recorded 180 update/raster frames each. | Three presets: 180 update/render frames, exact arena accounting, motion hash change, row-32/`auto` exact restoration, and 12 serial/four-thread frames per preset with exact state/pixel parity. The 11,520 visit cap is checked. |
| Target compiler evidence | Xtensa GCC 8.4 `-O2 -fsyntax-only`, conversion warnings as errors: pass. No target object size or linked firmware exists. | Xtensa GCC 8.4 `-O2 -fsyntax-only`: pass. Standalone object `.text` is **5,075 bytes**, not a linked flash delta. |
| Physical FPS evidence | None. Host combined p50/p95/max was 488/656/7,950 µs, 356/537/1,183 µs and 339/487/520 µs. The 7.95 ms value is a Windows host outlier, not an ESP32 result. | None. Host full update/render means/maxima were 0.185/0.472 ms, 0.148/0.239 ms and 0.118/0.231 ms. These cannot be converted to CYD frame rate. |

Both use the full internal SRAM arena and generate a complete native-resolution
indexed frame. Both support column-parallel execution, but their desktop
parallel checks do not account for ESP32 dual-core scheduling, cache/bus
contention, task-stack use or DMA ownership. Saltglass has a lower static map
visit bound and removes projection-row arithmetic from the hot sample loop;
Skyreef has a higher bound and a little more per-sample arithmetic. That makes
Saltglass the more conservative first candidate for a 29 FPS target, but the
work counts alone do not establish a speed winner on hardware.

At 40 MHz, a raw full-frame RGB565 transfer takes **30.72 ms** (1,228,800 bits),
so 29 FPS permits 34.48 ms total and leaves only about **3.76 ms** for serial
CPU work. DMA overlap may change that budget. Neither prototype has been linked
into the OTA firmware, measured with its strip pipeline, or exercised on the
LCD. Qualification should compare serial then parallel projection at fixed
240 MHz CPU / 40 MHz LCD, including all three presets, maximum route speed,
camera-height endpoints, complete wraps, and at least 600 displayed frames per
case. Report maximum and p95 full-frame interval, not average alone.

## High-value refinement: Skyreef

Broaden and flatten the island silhouettes while preserving the alternating
route: reduce maximum lift, increase horizontal radii modestly, and leave wider
gaps between islands. Lower the cloud baseline immediately below each mesa to
create a visible shadow/void band, then keep the cloud deck as a separate low
material band. Bake these changes in `buildWorld()` so the 14,080-sample cap,
arena, and per-frame path stay constant. This should shift the read from
spires emerging from one continuous plane toward floating mesas above a cloud
sea. The current gallery calls `makePalette(0, palette)` for every preset, so
it does not by itself demonstrate the distinct Opal / Teal / Nightglass color
names; capture each intended palette configuration during a later visual
pass.

## High-value refinement: Saltglass

Open the valley without adding per-frame detail: replace the symmetric folded
profile driven by `(x - 64 + z / 16)` with two or three broader, differently
phased low-frequency ridge fields, and let only one side rise near the horizon
on each route segment. Keep the salt ribbon as the route anchor, but vary its
width and shoulder height through the prebuilt map. The map-generation cost is
one-time, so this composition change preserves the 11,520 sample cap, palette
path, and exact arena use while changing the spatial read toward open dunes.

## Evidence pointers

- [Skyreef README and benchmark table](../../prototype-skyreef-performance-001/README.md)
- [Skyreef native run record](../../prototype-skyreef-performance-001/native-evidence-001/native-run.txt)
- [Saltglass README](../../prototype-saltglass-dunes-001/README.md)
- [Saltglass measurement summary](../../prototype-saltglass-dunes-001/evidence/native/measurement-summary.md)
- [Saltglass target compiler and object-size evidence](../../prototype-saltglass-dunes-001/evidence/native/xtensa-object-size.txt)
