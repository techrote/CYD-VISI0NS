# Amber Shear exact-output kernel alternatives 002

This private experiment implements three compatible rendering kernels for the
frozen Stormglass v2m scene. The source, map, camera, palette, precision, detail,
native output and deterministic state stay identical. No shared implementation,
original scene source, registry or hardware was changed. No CYD FPS or speedup
claim is made here.

`makeAmber002(variant)` exports the alternatives:

| Variant | Implementation | Scene arena |
|---|---|---:|
| 0 | Cache exact sky row indices and sun position per projection; original span kernel | 101,376 B |
| 1 | Sky cache plus preclamped four-shade table, hoisted material offsets and a bounded specialized signed quotient recurrence | 101,376 B |
| 2 | Sky cache and four-shade span table, with exact SRAM quotient magnitudes replacing the stepper | 110,112 B |

The sky cache is 240 bytes in the scene object, plus cached sun coordinates and
variant/LUT metadata. The existing compile-time scene-object bound remains
below 4,096 bytes. Frame updates and rendering allocate nothing. Variant 2 adds
8,736 arena bytes (42 depths × 208 quotient magnitudes), initialized once;
110,112 B is 37,344 B below the app's 144 KiB arena ceiling. Complete target
heap/admission and physical cache/bandwidth cost still need measurement.

## Why these operations can be removed exactly

Original `skyColor()` recalculates `y*42/horizon` and a frame sine for each zero
indexed pixel. Neither depends on x, so 240 palette-independent row indices and
one cached sun position give the same result. The RGB565 palette is still read
at render time, so live palette changes remain valid and renderSpan stays pure
and safe for disjoint concurrent rows.

The original optimized span precomputes four fog shades but clamps and chooses
them through nested conditions on every pixel. Variant 1 clamps those four
values once, hoists the eye/world offsets, and indexes a four-byte table. The
rim keeps its own clamp from the unclamped shade, preserving highlights above
255 exactly. All shading still uses the original integer fog operation.

Depth is always 4–168, strictly below focal 224. Consequently quotient_step=0;
starting from the exact signed quotient/remainder, descending a row only needs
`r-=depth; if(r<0 && (q>0 || r<=-224)){r+=224; --q;}`. An exhaustive bounded
arithmetic oracle checks 2,609,376 descending states against both direct C++
signed division and the original general stepper, including sign crossings.

Variant 2 instead stores `floor(abs(y-horizon)*depth/224)` as uint8 magnitudes.
Valid horizon rows 32–144 and output rows 0–239 bound the distance to 207 and the
largest magnitude to 155. The sign is applied to reconstruct exact truncation.
The LUT saves per-row stepper logic while spending SRAM; it is optional and
not presumed faster. It shares the full-resolution map/image and visual state.

## Recorded operation examples

At preset 0, auto horizon, parameters (.5,.5), 64 updates, exact output contains
18,916 sky pixels and 57,884 shaded pixels. The sky work moves from 18,916
division expressions/frame to 240/update, and from 18,916 sine lookups/frame
to one/update. Variant 1 performs 24,825 shade clamps (four per 4,965 spans plus
one rim clamp each) instead of 57,884 per-pixel clamps. These are source-level
expression counts, not instruction counts or target cycles. A compiler may
already hoist or transform expressions, so these counts cannot establish an
actual divide/sine instruction reduction. Caching still
pays its fixed 240-row work when little sky is visible; physical A/B must decide
whether the overall frame improves. Other preset examples are in the host log.

## Evidence and reproduction

From the repo root with Visual Studio 2022 Build Tools and Python 3:

```powershell
cmd /c experiments\voxel-worlds-003\prototype-amber-kernel-002\tools\build-host.cmd
& experiments/voxel-worlds-003/prototype-amber-kernel-002/tools/compile-target.ps1
python experiments/voxel-worlds-003/prototype-amber-kernel-002/tools/provenance.py
```

The canonical [host receipt](evidence/host-003.log) records 741 complete native
tiled RGB565 frames compared byte-for-byte for all three alternatives against
the frozen original, plus 17,307 per-update state-hash comparisons through
route 640. Coverage includes three presets, zero/default/alternate seeds, eight
palettes, pace/eye endpoints, horizons auto/32/144/80, varying tile widths and
one-byte-short arenas for every variant. Sky/derived caches and LUT are excluded
from the original semantic state hash; the map, image and camera state match.
The extra default-64 cases explicitly compare complete output and state too.
Earlier host-001/002 receipts are preliminary iterations, superseded by 003.

Host timing in that log is a cumulative desktop observation with fixed mode
order, not a warmed or randomized benchmark. It helps prioritize physical
experiments but establishes neither target latency nor FPS. It reports update
and raster separately; state hashing/fixture comparisons are outside those
timed scopes. No new previews are supplied because every native pixel matches
the original [Amber Shear previews](../prototype-stormglass-v2x/v2m/evidence/previews/).

The [Xtensa receipt](evidence/target-001.log) is a standalone GCC 8.4/O3
translation-unit compile with ARDUINO paths selected. Candidate text is 7,136 B
versus 9,428 B for the frozen object; both have zero data/BSS. These figures are
object sections, not complete firmware flash/static RAM/runtime allocation.
No Arduino/framework link, panel initialization or physical run is implied.

The source generator asserts the frozen donor file hashes and exact patterns.
It never edits the live source. The checked-in frozen files and generated
candidate keep independent source lineage even if upstream evolves. The
[provenance inventory](evidence/provenance.json) records source/helper/tool/log
and binary hashes. The folder disables text normalization to retain byte hashes.

For target integration, compile `candidate/amber002.cpp` as its own translation
unit, expose `makeAmber002(unsigned)` and wrap variant IDs explicitly in a
disposable resident-OTA candidate. The donor ID/seed remain in the private
SceneInfo so a wrapper should give each audition an honest alias. Do not include
both anonymous-namespace cpp files into one translation unit. Qualify original,
sky-only and variant 1 first at fixed 240/40 MHz, visual settings, palette and
transport, then admit variant 2 only after its extra arena allocation succeeds.
Measure repeated complete-frame tails as well as simulation and raster phases.
