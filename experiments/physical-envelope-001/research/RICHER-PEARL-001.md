# Exact Pearl Shell angular precomputation

Candidate 002's SRAM-polar screen measured scene 32, `pearl-shell`, at
34,654 µs interval p95 over ticks 8–127. This misses the 30 fps limit of
33,333 µs by 1,321 µs. The corresponding candidate-002 FLASH control measured
53,141 µs p95, while candidate 001 measured 53,315 µs. These are captured
results in the existing candidate packages, not measurements of this new code.

## Change

Pearl's original pixel equation is:

```cpp
rings = ((radius_q4 * scale_q8) >> 10)
      + ((sinQ12(angle * 3 + phase) * bend) >> 10);
index = 128 + (sinQ12(rings - phase * 2) >> 6)
      + (sinQ12(angle + phase) >> 7);
```

Only the middle sine depends on radius. The two other terms have only 1,024
possible angular inputs. `richer_surfaces.cpp` now prepares these exact tables
when the existing full scene/tick/parameter cache key changes:

```cpp
int16_t angleWarp[1024];   // (sinQ12(angle*3+phase)*bend)>>10
int8_t  angleLight[1024];  // sinQ12(angle+phase)>>7
```

The pixel equation uses the cached values without changing operation ordering
or rounding. Warp fits signed 16 bits (maximum magnitude 284 for amount 255);
light fits signed 8 bits (−32 to +32). New storage is exactly 3,072 B of BSS.
The tables are filled only for local surface scene 14 (lineup ID 32), and the
complete cache key includes phase, scale, speed, hue, amount, quality, scene and
tick. Same-tick control writes and switching away and back cannot reuse stale
angular data.

The two angular terms formerly required 153,600 sine lookups per native frame.
They now need 2,048 during preparation plus indexed pixel reads. Together with
the unchanged radial sine, the three constituent sine terms drop from 230,400
to 78,848 evaluations per frame. This is an operation-count reduction; the
physical frame-time gain remains to be measured. Native resolution, palette,
dither, time units, polar lookup mode and all output pixels are preserved.

## Independent oracle checks

`tools/richer_pearl_check.cpp` links a separately compiled original renderer
extracted from immutable `evidence/richer-effects-002/source-inputs.zip`.
Only exported function names are renamed with compiler macros to avoid symbol
collisions; the oracle implementation and its arithmetic remain the archived
source. It compares original versus optimized Pearl at five parameter tuples
and eight ticks, including signed/unsigned boundaries and UINT32_MAX, under
both FLASH and SRAM polar modes.

The native O2/O3/UBSan checks pass 80 oracle full-frame comparisons, 240 exact
4/8/16-row splits, arbitrary offset tiles and guards, and same-tick parameter
edits. Every one of the 108 retained tick-17 lineup references also matches in
both modes (216 reference comparisons). Logs are retained in
`.work/richer-pearl-host-{o2,o3,ubsan}.log`; archived source extraction is in
`.work/pearl-oracle-002/`. No candidate-001 or candidate-002 image, archive,
physical result, or baseline host reference is changed by this work.

## Physical acceptance experiment

In the next guarded application build, compare scene 32 at default parameters,
stream16/PIPE1, 240 MHz CPU and 40 MHz SPI with the same ticks 8–127 and polar
source set to SRAM. Require the existing RGB565 reference frame and BENCH
hashes, matched p95/p99/worst interval evidence, and at least 30 fps at the
selected acceptance percentile. Then run a longer advancing-tick window with
phase/amount changes and a return to the default tuple to check cache misses
and deadline behavior. Keep the candidate-002 negative result; do not replace
it with the optimized result.

If this still misses 30 fps, the next exact experiment is a Pearl-specific
`polarRow` walker to hoist the atomic table-pointer load and its emitted MEMW
from every pixel to once per row. That is a separate code-generation change
with its own output identity and timing qualification.
