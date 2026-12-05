# Skyreef / Cloudreef round-1 review

Review scope: `prototype-skyreef-performance-001/` source, README, contact sheet
and four-frame motion evidence, native harness/CSV output, and Xtensa syntax
record. This was a read-only review; no Skyreef or firmware source files were
changed and no hardware was accessed.

## Findings

- **Visual strengths:** the three palettes have a strong coherent look; the
  sun sits clear of the starless gradient; island silhouettes and route
  movement are visually engaging. The frame samples show changing relative
  silhouettes, and the labels/routes give the scene a clear identity.
- **Main composition issue:** the landforms read as tall, narrow towers rising
  from one noisy surface more than broad floating mesas. The heightfield
  projection fills each visible top down to the current column ceiling, so
  there is no visible underside or air gap to establish that the islands are
  finite floating bodies. This also weakens near/far scale cues: some close
  columns become large vertical walls while the cloud deck remains a uniform
  speckled plane.
- **Highest-value refinement:** give one near island pair a clear centerline
  flight notch and a bounded underside silhouette, with a soft/shaded cloud
  gap still visible below it. That single unmistakable pass-by landmark would
  establish camera direction, island thickness and scale. Implement the
  underside as an explicit lower boundary or second cheap mask/layer rather
  than filling all pixels below the top surface; account for any extra state
  (a byte-per-cell base map would add 16 KiB) and benchmark its added work. Keep
  the other islands as the lighter distant field. The same pass can replace the
  high-frequency cloud speckle with a coarse coherent billow pattern.

## Code, correctness and budget

- Scene-arena arithmetic is consistent: 16 KiB height + 8 KiB packed materials
  + 76,800 indexed image bytes = **101,376 bytes**. Sky rows and scalar camera
  state are small object storage. The fixed island table and reciprocal table
  do not consume scene-arena bytes.
- The projection's hard limit is **44 depths × 320 columns = 14,080 samples
  per update**, with early exit when a column is covered. The scene also clears
  76,800 image bytes and can write up to 76,800 indexed pixels; span rendering
  expands all 76,800 pixels. `buildWorld()` does eight island checks per cell,
  but this is init-only. No obvious per-update heap allocation was found.
- The Q16 depth reciprocal and one-step correction have a valid magnitude
  bound for this source's height/eye/focal ranges. Signed top clipping and
  arena limits are explicit. Parallel projection writes disjoint columns and
  returns through the synchronous executor barrier.
- The recorded native harness tests same-seed 96-frame replay, exact serial vs
  four-thread state/RGB565 equality for each preset, changed-pixel horizon
  reprojection and exact `auto` restore, plus 180 measured frames after warmup
  for each palette. The logged run passed. The C++ harness does not physically
  exercise the CYD and was not rerun during this read-only review.
- The recorded x64 times (combined p95 656 µs, 537 µs and 487 µs by preset;
  one 7.95 ms Windows outlier) are host-only and cannot be translated into
  ESP32 FPS. Xtensa GCC 8.4 `-O2` syntax/conversion checks passed, but there is
  no linked target or physical result.

## >29 FPS plausibility

At 40 MHz SPI, a full RGB565 frame has a **30.72 ms wire-only lower bound**;
29 FPS allows 34.483 ms, leaving about **3.76 ms** for uncovered CPU and driver
work. Skyreef's map sampling and indexed-output work make that a plausible but
tight target if the existing DMA/strip pipeline overlaps CPU projection and
LCD transfer. Neither the host timings nor syntax check establish that overlap
or a per-frame worst case. Test all 600-frame cohorts proposed in its README,
with the close/low-eye case and both serial and parallel projection, and report
worst/p95/deadline misses plus update, raster and LCD ownership times. Do not
claim the 29 FPS goal until those physical results exist.
