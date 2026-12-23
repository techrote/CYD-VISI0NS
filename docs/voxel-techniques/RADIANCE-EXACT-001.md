# Exact Radiance preparation and reconstruction

Historical measured implementation: source `0b630a1f`, not the transplanted
renderer in this review branch. Main's bounded patch also includes later
unmeasured changes (`VISIONS_RADIANCE_GLOW_PRECALC`,
`VISIONS_RADIANCE_RECONSTRUCT_Y_LOOKUP`, fused reconstruction and Cloudsea
incremental phases). Those changes do not inherit the earlier ABBA result.
See the [reconciliation and evidence inventory](../reconciliation/MAIN-20261223.md).

This recipe belongs to the new COM28 board, MAC `b4:a6:4a:7a:fd:a8`, on
8 December 2026. Its [physical ABBA report](../../experiments/voxel-worlds-003/evidence/radiance-exact-physical-20261208-001/analysis/abba-fixed-n1-001/final-report.md)
and [source commit](https://github.com/techrote/CYD-VISI0NS/commit/0b630a1f5b3614f489b61b36ed2f841cf809f811)
pin the exact optional implementation. This is independent of December 5
measurements on the previous board. All output remains native 320x240 RGB565,
CPU240/LCD40 MHz, with unchanged detail, palette and camera.

## Rendered structure

The scene combines a 64x64 terrain/material/density map with four world-space
emissive planes at depths18,38,72,124. Each plane's 64x40 cache contains a
prefix of two independent saturating four-bit light channels. Terrain columns
produce a native 320x240 indexed image; exact interpolation reconstructs the
appropriate light prefix at each output pixel. Final strips expand those
indices into RGB565 and transfer the complete native frame.

The cached field is an intermediate lighting representation. It does not
change the output dimensions or introduce a scaled framebuffer.

## Three reusable changes

**Cache values at the scope where they vary.** Lighting preparation previously
recomputed each column's ray direction on every cache row. The exact candidate
prepares two 64-entry signed16 arrays once per frame, then preserves the
original row-major light-prefix accumulation. This costs256 arena bytes.
Keep the original signed division order; rearranging expressions can change
truncation for negative values.

**Store the result of a depth classification.** A visible terrain span shares
one depth. Classify how many light planes lie strictly before it once, then
write that count into its existing byte depth scratch array. Reconstruction
consumes the count directly rather than repeating four depth comparisons per
pixel. Preserve strict `plane_depth < terrain_depth`: equality boundaries
matter. The sky sentinel maps to all four layers; foreground can map to zero.
This reuses the existing240-byte column scratch rather than adding another
native depth buffer.

**Map coordinates before the inner loop.** Output X is constant for a column,
so compute its clamped cache left/right/fraction once. A480-byte flash row LUT
encodes the 64-aligned row base and fractional Y. The low three bits hold
fraction0..5; clearing them recovers the base. At the final column/row, repeat
the edge sample and retain the original rounding. This removes repeated
coordinate division/clamping without changing the interpolation formula.

The measured build enables `VISIONS_RADIANCE_EXACT_HOTPATH` and
`VISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP`. Their baseline and combined packages
share source/fingerprint but have distinct BIN hashes and environment names;
source marker alone cannot identify the compiled variant.

## Physical result and resource budget

The comparison uses A1 reference -> B1 candidate -> B2 same candidate install
-> A2 reference, with30 warmups and96 measured fixed-N1 frames per cohort.
All51 cohorts /4,896 frames pass raw UART, persistent no-TX bounds, frozen
inputs and final native image/state checks. All nine matrix presets improve
about3–5 ms, with A2 returning to within a few microseconds of A1.

| Representative Stellar Estuary | Reference A1 | Combined B1 | Return A2 |
| --- | ---: | ---: | ---: |
| Complete interval p50 |92.007 ms|88.993 ms|92.002 ms|
| Simulation/projection p50 |58.545 ms|54.786 ms|58.551 ms|
| Raster p50 |9.414 ms|9.429 ms|9.421 ms|
| Present p50 |32.365 ms|32.379 ms|32.369 ms|

These phase timers overlap or nest; do not add them. The saving is mainly in
simulation/projection. Full-frame SPI traffic is unchanged.

| Resource | Reference | Combined |
| --- | ---: | ---: |
| Scene arena used |99,328 B|99,584 B|
| Sample minimum free heap |126,404 B|126,396 B|
| Largest free block minimum |86,004 B|86,004 B|
| Full app BIN |986,112 B|986,816 B|

The fixed arena capacity stays101,376 B; added usage fits within that already
reserved region. The full image grows704 B. Actual arena usage and ordinary
heap observations are different budgets.

The combined2400 measured intervals have maximum89.154 ms and zero misses at
the100 ms/10 FPS hard floor.1910 exceed the83.333 ms/12 FPS target period.
This establishes the observed windows only. Broader camera routes, control
extremes, ordinary accumulator playback, endurance and optical cadence remain
separate qualification. No every-frame LCD pixel buffer was exported; target
software hashes match native oracles at each cohort endpoint.

## Next exact arithmetic candidate: packed lanes

The standalone packed probe (`../../experiments/voxel-worlds-003/research/radiance-packed-reconstruct-001/README.md`, retained on Main; not included)
and its erratum (`../../experiments/voxel-worlds-003/research/radiance-packed-reconstruct-001/README-ERRATA-001.md`, retained on Main; not included)
are host/object evidence, not a physically qualified speedup. Instead of
evaluating each nibble channel separately, form unsigned packed channel lanes
and apply four direct bilinear coefficients from a120-byte table. The weights
are nonnegative and sum30. Each rounded numerator is at most15*30+15=465, so
separate16-bit lanes cannot carry into one another; the complete sum fits32
bits. Divide each lane by30 once to preserve the original rounding.

The probe covers1,966,080 exhaustive nibble/weight tuples,500k random mixed-byte
quads and51 mapped rasters. Its isolated Xtensa object reduces variable
multiply instructions12 to4, but adds table loads; actual linked code/cache
behavior must be measured. The proposed16-bit variant adds120 B of coefficient
data without expanding resident field buffers. Larger expansion/quotient LUTs
are competing research variants, with no target win assumed.

For adoption, compare a new same-source combined control against the gated
packed build. Require full-scene RGB565/state parity over worker paths,
parameters, horizons and batching; real O3 target builds and new image hashes;
then retained first-frame/VALID installation and matched physical windows.
Keep the old source0b comparison immutable and retain exact A6 return.
