# Saltglass route-wrap refinement

This evidence folder preserves the pre-fix implementation and records the
periodic terrain/route revision. The pre-fix source, header, README, native
harness, prior captures, and prior checks are copied under `pre-fix/`; the
snapshot has its own SHA-256 manifest. The earlier root-level `evidence/native/`
directory is also untouched.

## Fix

- The camera centerline and salt ribbon now use the same one-cycle-per-128-cell
  Q8 path. Camera phase wraps at 128 cells; map rows and route coordinates are
  derived from that same periodic curve.
- Terrain uses two wide shoulders whose amplitudes alternate with phase, plus
  two broad phase-shifted fields. The shoulders bend around the same center
  route rather than using the previous symmetric folded-distance pattern.
- All phases use whole cycle counts over 128 cells. Four interpolated periodic
  value-noise octaves (4, 8, 16 and 32-cell lattice sizes) wrap at the same
  boundary. No sine or noise evaluation is added to the frame projection loop;
  terrain and route tables remain initialization-time data.
- Projection stays at 320×240 and remains capped at 36 depths × 320 columns =
  **11,520 visits per update**. The arena remains **101,376 bytes**.

## Repeated wrap qualification

The MSVC Release harness ran 402 max-pace steps for each palette, crossing the
128-row seam twice. At each step it rendered both serial and four-thread
versions and required exact state-hash and RGB565-pixel equality. It also
compared adjacent camera-frame pixel-difference counts across both seams.

| Palette | Max height difference row 127→0 | Camera route delta across wrap (Q8) | Seam 1 changed / nearby max pixels | Seam 2 changed / nearby max pixels | Max projection visits |
|---|---:|---:|---:|---:|---:|
| Roseglass | 8 | 24 | 31,179 / 33,347 | 31,179 / 33,347 | 11,520 |
| Blue Salt | 10 | 24 | 31,874 / 34,145 | 31,874 / 34,145 | 11,520 |
| Verdigris | 8 | 24 | 32,112 / 35,328 | 32,112 / 35,328 | 11,520 |

The direct height and route checks are assertions in `native/saltglass_native.cpp`
via a test-only hook. The test hook and native harness independently derive
the maximum-pace step from 32760 to row 0 + 160/256, evaluate the route delta
through the shared sine table, and each assert the expected 24 Q8-unit change.
The pixel assertion
requires each seam transition to be no larger than the largest ordinary
transition in its neighboring window, matching the table and README wording.
Before/after RGB565 captures, per-frame wrap CSVs, the palette atlas, and a
four-column two-wrap gallery are in `current/`.

The superseded first qualification evidence is preserved unchanged in
`historical/review-002-pre-supersede/`; it used the wrong post-wrap Q8 point and
a looser pixel guard. `historical/review-003-pre-hook-fix/` preserves the run
where only the harness had been corrected. The current run also validates the
source test hook. All 23 matching PNG, PPM and CSV artifacts remain byte-
identical; the corrections change checks and evidence, not scene output.

The same run completed the 180-frame native timing cohorts. Latest x64 host
mean/max update-plus-raster times were 0.281/0.362 ms, 0.296/0.555 ms, and
0.299/0.421 ms by palette. They are not ESP32 timings. The current stretch
gate is strictly above 28 FPS per sample (frame interval at most 35,714 µs),
and has not been established on target. The Xtensa GCC 8.4 syntax check passed
at `-O2` with conversion warnings as errors; no target firmware was linked or
installed, and no hardware was used.
