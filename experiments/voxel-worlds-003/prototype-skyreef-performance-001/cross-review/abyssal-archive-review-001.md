# Abyssal Archive review

Review date: 2026-12-04. Read-only review of the prototype source, native
harness, captured contact sheet, run log, and Xtensa compiler evidence. No
Abyssal files, production sources, or hardware were changed or accessed.

## Scene and visual read

The host captures read clearly as a drowned monumental nave: the dark centered
water route and stepped shoulders converge toward a visible vanishing point;
receding piers, ceiling ribs, and the warm cross-gate provide useful scale and
depth cues. The three palettes remain distinct. Coral Reliquary has the
strongest luminance separation; Blue Archive and Silted Gallery are more
restrained, but the route remains legible in both. I see no host-image defect
that needs a visual redesign before panel audition.

The scene is an intentionally repetitive corridor rather than a broad world.
That matches the archive concept, though its regular gate and rib intervals
will become apparent during a longer tour. The view is a native-resolution
column-ray voxel projection, not a full mesh. The contact sheet is only a
software render; display gamut, viewing angle, and physical-frame stability
remain unverified.

## Projection, memory, and measurements

- The scene arena is exactly **101,376 bytes**: 16,384 height-map bytes,
  8,192 packed-material bytes, and 76,800 indexed-frame bytes. The source's
  ray, ground-row, and sky tables add about 1.3 KiB to the scene object. There
  is no per-frame heap allocation.
- The projection loop examines depths 2 through 88 for each of 320 columns:
  **27,840 samples is the static upper bound**. The checked native run measured
  an average of 14,944 and a maximum of 15,764 samples per update over 128
  updates at one parameter setting. It also counted 76,800 clear writes,
  30,369 floor writes, 35,975 wall/post writes, and 9,019 rib writes per
  update on average. These counts are useful work evidence, not cycle counts.
- Q16 reciprocal tables and the one-step correction remove steady projection
  divides. The recorded Xtensa GCC 8.4 object checks passed at `-Os`, `-O2`,
  and `-O3`, with zero `quos`/`quou` instructions. Object sizes (13,796,
  21,992, and 23,132 bytes) are standalone object sizes, not linked firmware
  flash deltas.
- Native medians were 278.4, 188.4, and 182.0 microseconds by preset; p95s
  were about 319–320 microseconds. These are desktop projection-only numbers.
  The harness defines `VISIONS_ABYSSAL_COUNT_WORK`, so its timed loop includes
  counter increments. It does not time `renderSpan()` or LCD transfer and
  should not be interpreted as target speed.
- The current source does not advertise parallel updates. Its native campaign
  uses pace/eye parameters `{0.45, 0.43}` throughout; it does not establish
  worst-case work at maximum pace, eye-height endpoints, or horizon endpoints.

## 29 FPS feasibility

The 40 MHz RGB565 wire-only bound is 30.72 ms per full frame. A 29 FPS frame
deadline is 34.48 ms, leaving **3.76 ms** for projection, indexed-to-RGB565
expansion, framework work, and any non-overlapped LCD overhead. This renderer
does a full image clear, tens of thousands of additional span writes, and
76,800 color lookups/output stores per frame. DMA overlap may help, but the
current evidence does not include a target binary or complete-frame timing.
I would call 29 FPS worth testing, but still aggressive and entirely
unqualified.

## Highest-value next refinement

Replace the 320 separate column-wise image-clearing loops in
`target-prototype/abyssal_archive_voxel.cpp` (inside `project()`) with one
contiguous `memset(image_, 0, kFrameBytes)` before the column loop. The current
clear touches the row-major image at a 320-byte stride and computes a pixel
index for each clear; a contiguous clear is a straightforward way to improve
write locality and remove that work without changing image quality or the
projection sample bound. Preserve the clear-write counter as exactly 76,800
and verify pixel hashes before/after. The measured gain must still be checked
with Xtensa output and the physical frame timer.

Before promoting the scene, extend the native evidence to cover same-seed
repeatability and quality/performance endpoints. Then run target A/B at fixed
240 MHz CPU / 40 MHz LCD with all three presets, maximum pace, both eye-height
endpoints, horizon endpoints, and at least one full route cycle. Record
per-frame update, `renderSpan`, LCD ownership and total interval, including
maximum and p95 plus deadline misses. Keep any parallel variant separate until
the single-core target baseline is measured.

## Evidence inspected

- `../../prototype-abyssal-archive/README.md`
- `../../prototype-abyssal-archive/target-prototype/abyssal_archive_voxel.cpp`
- `../../prototype-abyssal-archive/target-prototype/capture.cpp`
- `../../prototype-abyssal-archive/evidence-native-001/native-capture.txt`
- `../../prototype-abyssal-archive/evidence-native-001/target-compile.txt`
- `../../prototype-abyssal-archive/evidence-native-001/contact.png`

