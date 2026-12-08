# Performance findings and their scope

The classic ESP32 CYD can sustain useful native-resolution graphical work near
the display bus limit when preparation and rasterization overlap the LCD
transfer. Added visual complexity still has to fit that budget; target labels
are not guarantees. This document links comparative results to their exact
firmware and retains misses as useful evidence.

## New-board Radiance exact comparison — 8 December 2026

On the separately identified new CYD, source0b630a1's exact prepared-ray,
depth-class and reconstruction-map kernels improve all nine fixed-N1 matrix
presets by about3–5 ms. The complete ABBA closes51 cohorts /4,896 measured
frames with every final software/native image-state check and independent
raw/input replay passing. Stellar p50 is92.007 ->88.993 ->92.002 ms.

The combined build's2400 intervals have maximum89.154 ms and zero10 FPS misses;
1910 exceed the12 FPS target period. The owner now accepts10 FPS as the hard
floor and12 FPS or higher as the optimization target, preserving visuals.
These bounded software intervals do not establish optical or all-route cadence.

The [reimplementation recipe and budgets](voxel-techniques/RADIANCE-EXACT-001.md)
explain the exact transformations,256 B extra arena use,704 B larger app, and
pending packed-lane arithmetic. The [physical report](../experiments/voxel-worlds-003/evidence/radiance-exact-physical-20261208-001/analysis/abba-fixed-n1-001/final-report.md)
retains all percentiles, deadline misses, raw data, oracle/source/image identity
and negative setup evidence. Packed reconstruction has host/object proof only;
its separate target comparison is being prepared.

## Eight-PR baseline and exact final-projection comparison

The installed source 244 image passes **32 ABBA cohorts / 3,072 measured frames** across eight baseline-selected representatives. Equal N4 complete-interval P50 falls **47.87–65.30%**. All modes retain the same 504-step native final image/state endpoint. This is a same-image fixed-work comparison; the new all 72 ordinary playback is deferred.

[Full source-bound results](../experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md), [historical baseline](../experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/report-baseline001/report-002/REPORT.md), and [implementation recipe](voxel-techniques/PR-PACKS-001.md) retain tails, phases, budgets, failures and proof limits. No all 72 ordinary speedup is claimed yet.

## Display and memory budgets

The [voxel rendering and optimisation guide](voxel-techniques/README.md)
consolidates implementation recipes, measured gains, negative results, memory
contracts, pending candidates and reproducible qualification commands.
The completed [Stormglass l/m/n baseline report](../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md)
contains 60 cohorts / 5,760 timed frames with exact native software oracles.
The subsequent [same-image DMA comparison](../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md)
records its distinct image, live mode, ABBA plan and admission evidence.

| Resource | Budget / observation |
|---|---:|
| Native 320×240 RGB565 frame | 153,600 bytes |
| Ideal payload time at 40 MHz SPI | 30.720 ms |
| Required payload at 30 fps | 4,608,000 bytes/s |
| Ideal 40 MHz SPI payload capacity | 5,000,000 bytes/s |
| Two 320×16 RGB565 DMA strips | 20,480 bytes |
| Exact polar-table SRAM copy | 76,800 bytes |
| Candidate 004 compiled static RAM | 53,576 bytes |
| Candidate 004 observed free internal heap | 145,776 bytes |
| Candidate 004 largest observed free block | 110,580 bytes |
| Candidate 004 linked program flash | 601,105 / 3,145,728 bytes |
| Candidate 004 application file | 601,472 bytes |
| Historical Stormglass v2 O2 OTA image | 669,504 bytes |
| Baseline l/m/n static linked RAM | 42,244 / 327,680 bytes |
| Previous four-family O3 linked program flash | 692,581 / 1,572,864 bytes |
| Previous four-family O3 application image | 692,944 bytes |
| Baseline l/m/n linked program flash | 777,105 / 1,572,864 bytes |
| Baseline l/m/n application image | 777,472 bytes |
| DMA comparison static linked RAM | 42,820 / 327,680 bytes |
| DMA comparison linked program flash | 778,429 / 1,572,864 bytes |
| DMA comparison application image | 778,800 bytes |
| Batching comparison static linked RAM | 42,876 / 327,680 bytes |
| Batching comparison linked program flash / application file | 791,197 / 791,568 bytes |
| Batching comparison minimum timed heap / largest block | 127,496 / 86,004 bytes |
| Amber003 linked program / application BIN | 803,493 /803,856 bytes |
| Amber003 linked static RAM | 42,876 bytes |
| Amber003 candidate/reference minimum timed heap | 127,276 /127,528 bytes |
| Amber003 minimum timed largest block | 86,004 bytes |
| Current l/m/n scene arena / application reservation | 101,376 bytes |
| Historical Stormglass v2 minimum free heap / largest block | 126,956 / 86,004 bytes |
| Previous four-family image minimum free heap / largest block | 128,152 / 86,004 bytes |
| Baseline l/m/n minimum free heap / largest block | 128,128 / 86,004 bytes |
| Historical Saltglass max-depth-72 O2 image | 622,736 bytes |

Byte count, linked flash usage, static RAM, live heap and largest free block
are distinct quantities. Smaller packed fields can reduce computation or
intermediate storage, but final fullscreen RGB565 still sends 153,600 bytes.
Theoretical payload time excludes commands, software overhead and scheduling.

Sources: [candidate 004 package](../experiments/physical-envelope-001/evidence/richer-effects-004/README.md),
[richer outcomes](../experiments/physical-envelope-001/RICHER-OUTCOMES-001.md)
and [original physical findings](https://github.com/techrote/CYD-VISI0NS/blob/6f365d3208ccd9554582d96dd05c1834fe2a1b2d/experiments/physical-envelope-001/GRAPHICS-FINDINGS.md).

## Why approximately 30.77 ms was achieved

The improved transport prepares tiles in the LCD's byte order while the prior
DMA transfer runs, submits the prepared bytes directly, sets one continuous
display window per frame, and permits the next frame's first tile to overlap
the preceding tail transfer. This avoids the legacy library byte-swap path's
repeated waits and per-tile setup. The row-size comparison retained 16 rows as
a useful default; reducing rows to eight or four did not generally help.
See the [140-scene transport qualification](../experiments/physical-envelope-001/evidence/retro-catalog-candidate-002/TRANSPORT-QUALIFICATION-001.md).

Richer's kernels also prepare small row/column caches once per frame, hoist
invariant work, specialize common two-term PFX shapes and expand final pixels
directly. An exact hot polar-table copy in internal SRAM substantially
improves several workloads. The unchanged image and frame hashes make these
FLASH/SRAM comparisons stronger evidence than a cross-image timing claim:

| Candidate-002 scene | FLASH p95 | SRAM p95 |
|---|---:|---:|
| Aperture Spiral | 48.052 ms | 30.770 ms |
| Chromatic Petals | 47.271 ms | 30.765 ms |
| Cobalt Eddies | 49.158 ms | 31.744 ms |
| Pearl Shell | 53.141 ms | 34.654 ms |
| Claude Sunflower Spiral | 43.524 ms | 30.772 ms |

The allocated table persists in both modes; changing to FLASH does not release
its reservation. Allocation failure safely keeps flash lookup. A fixed-BSS
attempt exceeded the static DRAM linker region by 1,640 bytes, although the
internal heap allocation fits. See [polar placement](../experiments/physical-envelope-001/research/RICHER-POLAR-LUT-001.md).

The fast service result lies close to the payload floor, so reducing CPU work
alone will not raise fullscreen transfer throughput above the bus capacity.
Aim to fit richer composition into the overlap window and measure CPU-only
work separately from the complete displayed-frame path.

## Qualified results across images

| Checkpoint | Recorded result | Scope |
|---|---|---|
| Original physical lab | About 31.25 completed frames/s for original four scenes; four-layer composition 13.063 → 23.985 fps with split-core generation | [Original findings](https://github.com/techrote/CYD-VISI0NS/blob/6f365d3208ccd9554582d96dd05c1834fe2a1b2d/experiments/physical-envelope-001/GRAPHICS-FINDINGS.md); separate image and transport |
| Retro HQ candidate 002 | HQ32 13/24 meet 32 fps p95; HQ30 17/24 meet 30 fps; HQ16 22/24 meet 16 fps | [HQ physical report](../experiments/physical-envelope-001/evidence/retro-hq-candidate-002/PHYSICAL-QUALIFICATION-001.md) |
| Richer candidate 002 | New 35/36 meet 30 fps p95/p99, with zero deadline misses in those 600-frame sequences | [Candidate-002 report](../experiments/physical-envelope-001/evidence/richer-effects-002/PHYSICAL-RESULTS-001.md) |
| Richer candidate 004 | Six derivatives × three 600-frame repeats, 10,800 samples; only Ringed World meets inherited target | [Candidate-004 report](../experiments/physical-envelope-001/evidence/richer-effects-004/PHYSICAL-RESULTS-001.md) |
| Saltglass O2 original image (`ffb3af56…`) | Historical 180-cohort campaign: 17,280/17,280 samples miss >28 FPS; 0/17,280 exceed the 20 FPS floor; median/p95/max 37.014/38.081/38.192 ms | [Original physical results](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-saltglass-analysis-001/PHYSICAL-RESULTS-001.md) |
| Saltglass depth 48/56/72 matched builds | 576 samples per image; median complete-frame intervals 37.010/37.001/37.000 ms; all below the 12 FPS interval limit | [Physical depth comparison](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/depth-comparison-001/PHYSICAL-RESULTS-001.md) |
| Historical O2 camera matrix | 99 cohorts / 9,504 frames across six voxel families; pooled median/p95/max 41.751/52.974/56.059 ms; all pass 12 FPS | [Physical framing report](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/scene-camera-matrix-001/analysis/PHYSICAL-RESULTS-001.md) |
| Corrected three-scene O2 image | Stormglass, Verdant Sink and Citadel Pass: 9 cohorts / 864 samples per scene; worst maxima 52.091/73.323/51.398 ms; all 2,592 measured samples pass 12 FPS | [Exact-image physical report](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/scene-trio-stress-spatial-fix-001/analysis/PHYSICAL-RESULTS-001.md) |
| Historical Stormglass v2 O2 image | v2a/v2b: 9 cohorts / 864 samples per scene; max 49.034/50.220 ms; all 1,728 measured samples pass 12 FPS; pooled median/p95/max 47.976/50.000/50.220 ms | [Exact-image physical report and 12 FPS analyzer](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/physical-qualification-001/PHYSICAL-RESULTS-001.md) |
| Stormglass v2 window/stream A/B | Same image, 3,456 frames; identical hashes; stream improves median/p95/max in all six scene/preset groups. Mean FPS: v2a 21.562→21.890, v2b 20.443→20.682. | [Transport A/B report](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md) |
| Integrated O3 voxel campaign | Voxelworld, Tidelock, Renaissance and Expedition: 48 cohorts / 4,608 frames; all 4,608 pass the 12 FPS floor and 0 reach the 28 FPS stretch. Pooled P50/P95/P99/max: 48.220/53.998/54.037/55.169 ms (20.74 FPS median). | [Exact-image O3 physical qualification](../experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/final-physical-campaign-002/PHYSICAL-QUALIFICATION.md) |

Results belong to their exact firmware hashes, workload, transport, parameters
and sample windows. The richer SRAM screen of preserved HQ scenes and the
earlier HQ application are different configurations. They must not be merged
into one claimed pass count.

## Stormglass l/m/n measured kernel lessons — 2026-12-05

The clean O3-application/O2-dependency comparison image has completed 60 cohorts
and 5,760 frames. All pass the 12 FPS floor, none reaches 28 FPS; all final
software frame/state pairs match native 126-step oracles. The primary matrix
has median FPS 23.71/17.53/18.11 for Lantern/Amber/serial Breakwater.

Same-image preset 0 kernel comparisons hold the raster worker, palette, seed,
camera, transport and native pixels fixed. Bounded Lantern update time is
11.262 ms versus direct15.557 ms on one core; with the compute worker it is
5.802 versus 8.069 ms. These are 27.6%/28.1% update reductions, but only 7.7%/4.8%
complete-frame interval reductions. Visibility-only traversal is slightly
slower than direct on one core:15.838 ms. Reduced expression counts did not
predict this result.

Interleaved Breakwater with the compute worker reduces update time from
18.737 to 9.088 ms and complete-frame median from 55.115 to 45.786 ms. Grouped-four
is effectively tied (9.099 /45.791 ms). Prefer the simpler interleaved path for
now; grouped mapping has no demonstrated extra benefit. Serial Breakwater
ignores the compute-worker setting, confirmed by identical measured timings.

The [Amber kernels](../experiments/voxel-worlds-003/prototype-amber-kernel-003/README.md)
now have their own complete physical comparison below, separate from their
earlier host/object evidence and this older kernel matrix.
Exact update batching now has its own completed physical campaign below;
the original fixed-one-step kernel matrix did not evaluate that scheduler change.
See the [physical tables and raw audits](../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md).

## Exact update batching and ordinary cadence — 2026-12-05

The [completed same-image report](../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/PHYSICAL-RESULTS-001.md)
binds clean source `6802b113`, tree `141fe681…1145b`, app `ee50fd49…5845d`,
the retained first-frame/VALID installation, 48 fixed-work ABBA cohorts and
24 ordinary-playback ABBA cohorts. All 72 final software image/state pairs
match full-tree native references. The 6,912 measured presents retain both
improvements and valid misses. Settings remain native 320×240, CPU 240/LCD 40 MHz,
rows 16/window, preset 0, prepare 1, common workers, palette/parameters/horizon.

The l/m/n static maps and camera evolution do not read intermediate projected
images. `updateBatch` preserves every supplied simulation context and projects
only the last image. Other scenes default to sequential updates. No detail,
colour, pixels, clock or supplied state updates are removed. Single-step
medians change by at most 1 µs; there is no meaningful one-step gain.

| Scene | Four equal steps/present: median off → on | Interval reduction | Ordinary cap-0 average FPS off → on | Ordinary cap-0 P95 off → on |
|---|---:|---:|---:|---:|
| Lantern Gorge | 58.449 → 40.001 ms | 31.56% | 18.738 → 25.003 | 59.208 → 40.102 ms |
| Amber Shear | 116.989 → 54.985 ms | 53.00% | 8.548 → 18.218 | 118.960 → 55.204 ms |
| Breakwater interleaved | 69.739 → 42.786 ms | 38.65% | 14.249 → 23.398 | 75.470 → 44.175 ms |

Equal-work N=2/3/4 improves P95/P99/max in every scene; small N=1 tail
regressions remain in the report. Ordinary modes perform different actual
step counts and end at different camera positions, each with its own exact
oracle. Per 96-present ordinary control cohort, Amber drops 192 simulation
steps and clamps 1,631,297 µs, while Breakwater drops 20 steps; all batched
ordinary cohorts have zero measured drops/clamp. This concerns simulation
time, not lost LCD frames. Average FPS is sample count / total interval time.

All 3,456 batch-on intervals pass 12 FPS, with a worst 56.082 ms. The 768
deadline misses are preserved unbatched Amber samples. None of all 6,912
samples meets 28 FPS. These are firmware intervals and final software-state
checks; LCD GRAM, optical refresh, owner motion acceptance and multi-hour
endurance remain separate. Compiled batching stays off; select `batch 1`
explicitly for continued measured-world auditions. The [kernel guide](voxel-techniques/KERNELS.md)
records exactness/preconditions, while the [pipeline guide](voxel-techniques/PIPELINE.md)
explains the catch-up feedback model, buffers and measurement boundaries.

## Same-image Amber arithmetic and worker — 2026-12-05

Clean source D37/tree 501/app 1abe1bbb completes48 ABBA cohorts /4,608 presents
in the [Amber report](../experiments/voxel-worlds-003/evidence/amber003-physical-001/PHYSICAL-RESULTS-001.md).
All final native image/state pairs match; no quality/clock/resolution cut is
used. Reference, cache, math and worker remain independently selectable.
Preset0, seed0x414d4252, palette 1, params(.5,.5), horizonauto, window 16,
batch 1/prepare 1 and raster/compute requests1 stay fixed. Only worker supports
parallel update; other aliases ignore that request and report it truthfully.

| Candidate | Fixed N1/N4 complete P50 reduction | Ordinary cap 0 average FPS ref→candidate | Practical conclusion |
|---|---:|---:|---|
| Cache | −0.09 /−0.15% | 18.371→18.217 | Slower; preserve negative result |
| Cache + math | +5.37 /+5.38% | 18.371→19.366 | Exact arithmetic creates measured headroom |
| Cache + math + worker | +20.14 /+21.26% | 18.371→23.080 | Strongest measured preset 0 mode |

At fixed N1, reference/cache/math/worker update medians are 20.864/21.718/
18.584/10.169 ms. Worker complete P50 is 43.884 ms N1 and 43.237 ms N4;
ordinary cap 0/30 P50 is 43.080 ms, P95 about44.12 ms and max44.152 ms.
Both repeats agree on direction and math/worker improve every complete tail.
Cache-only makes raster cheaper but update slower; its column refactoring is
also part of the comparison, so this is not an isolated cache-construction test.

Ordinary endpoints are 407 reference,410 cache,386/387 math and 324 worker.
Every measured ordinary cohort has zero drops/clamped simulation time, but
different windows contain different actual work. All 4,608 samples pass 12 FPS;
none 24/28. The completed follow-up below now isolates worker compute 0/1 across all three presets. Min candidate heap is
127,276 B,252 B below reference; largest block 86,004 B and stack high-water
loop/worker4,028/3,452 B remaining. New multi-hour/optical/owner review is pending.

## Amber follow-up: isolated arithmetic and worker — 2026-12-05

The [same-image follow-up](../experiments/voxel-worlds-003/evidence/amber003-followup-001/README.md) retains **48 ABBA cohorts / 4,608 timed intervals**, 30 warmups and 96 samples per cohort. Source D37/tree 501/app 1abe1bbb is unchanged. Presets 0/1/2, N1/N4, palette 1, seed 0x414d4252, parameters (.5,.5), automatic horizon, window 16, raster 1, batch 1/prepare 1 and cap 0 are explicit. The arithmetic study compares cache and math with compute 0. The worker study changes compute 0→1 on the same worker alias. Each arm has two repetitions.

| Isolated comparison | Preset | N1 complete P50 reduction | N4 complete P50 reduction |
|---|---:|---:|---:|
| Cache→math, compute 0 | 0 | 5.46% | 5.52% |
| Cache→math, compute 0 | 1 | 5.38% | 5.44% |
| Cache→math, compute 0 | 2 | 5.42% | 5.58% |
| Worker alias compute 0→1 | 0 | 15.53% | 16.69% |
| Worker alias compute 0→1 | 1 | 15.64% | 15.79% |
| Worker alias compute 0→1 | 2 | 15.46% | 15.80% |

All 24 repeat pairs improve P50/P95/P99/maximum. All 48 final software state/image pairs match 24 fresh native keys; those keys also prove compute 0/1 and cross-alias equality. The timed work retains 11,520 supplied contexts. Worker-enabled averages are 22.87–23.00 FPS; peaks 23.35–23.69 FPS. Every interval passes 12 FPS and none reaches 28 FPS. Timed free heap/largest block stay at least 127,276/86,004 B; loop/worker stack high-water minima are 4,028/3,452 B remaining. This is fixed-work attribution, not another ordinary accumulator study or optical cadence claim. Keep the original cache-only regression and original ordinary trace results separate.

## Split-cache physical admission — 2026-12-05

The [current3c campaign](../experiments/voxel-worlds-003/evidence/async-admission-results001/report-003/REPORT.md) qualifies allocation, one copied job, cleanup and public control/frame 0 restoration across1→3→10 closed stages. All14jobs/42contexts/126phase records pass strict raw audits. This is a prerequisite for future overlap, not an FPS comparison; the prepared cache is never displayed.

| Phase or bound | Observed bytes | Scope |
|---|---:|---|
| Scene released |127,320 free|Existing arena/strips retained; Scene allocation recovers324 B|
| Extra back allocated |50,504 free|Observed76,816 B charge for76,800 B request|
| Actor active |39,648 free /14,324 largest|Further10,856 B observed control/task charge; sparse snapshot|
| Back and actor retired, scene restored |126,996 free /86,004 largest|Identical restored and one-second-settled observations in all 14cycles|
| Nominal back/control/stack/API-TCB sum |87,608|Actual observed released→active change87,672 B; allocator charges additional|
| Producer/owner remaining-stack minimum |7,416 /3,836|Remaining bytes, not used-stack totals or cross-image guarantees|

The first configured127,196 B baseline differs by200 B before the first resource phase; no cause is assigned and no pre-boot heap recovery is claimed. The 33,816 B reported historical minimum sums per-region minima that may occur at different times; it is not simultaneous peak usage. All sync/RX/input/telemetry losses are 0. Retained first-frame PASS/selected-running0x10000 VALID and exact source/tree/app are bound in the report. The normal fast audition is resumed; displayed overlap, optical behavior, restored physical pixels and longer endurance remain separate.

## Same-image DMA preparation gains — 2026-12-05

The subsequent clean `49c8377` image (`a367498a…08bde`) implements default-off
`prepare 0/1`. It swaps the free peer's RGB565 byte order before waiting for
the prior DMA transfer. Native composition and cache comparison still precede
the swap; pending DMA memory stays immutable and the final drain remains.

The [completed ABBA comparison](../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md)
covers 24 cohorts / 2,304 frames. All six scene/transport groups improve
complete interval P50 by 2.053–3.058 ms (3.60–7.27%). P95 and maximum improve
in each group and both repeated comparisons have the same direction. All
24 final frame/state pairs match their native oracles. There is no detail,
precision, native resolution, palette, clock or update-count reduction.

| Preset-0 stream case | P50 off → on | Median FPS off → on | Interval reduction |
|---|---:|---:|---:|
| Lantern Gorge | 42.070 → 39.012 ms | 23.77 → 25.63 | 7.27% |
| Amber Shear | 56.977 → 54.861 ms | 17.55 → 18.23 | 3.71% |
| Breakwater interleaved | 45.046 → 42.923 ms | 22.20 → 23.30 | 4.71% |

Stream presentation medians with preparation on are 32.070–32.375 ms, above
the ideal 30.720 ms payload floor. Amber still needs about 20.94 ms for update;
the display change does not eliminate scene-generation cost. Every sample
passes 12 FPS; none reaches 28 FPS. Minimum sampled free heap/largest block:
127,552/86,004 B. The complete BIN adds 1,328 B and static RAM adds 576 B.
Normal catch-up timing, optical scanout, touch and longer endurance are separate
qualification tasks. Keep the live mode for further comparisons.

## Saltglass display-path investigation

The earlier Saltglass O2 image (`ffb3af56…`, source tree `463d6183…`)
completed 180 repeated cohorts at 240 MHz
CPU / 40 MHz LCD: 17,280 samples, overall median/p95/max 37,014/38,081/38,192
µs. Every sample missed the strict 35,714 µs >28 FPS limit; none exceeded the
50,000 µs 20 FPS floor. Stream median was 37,000 µs and window median 38,022
µs, but neither transport met the stretch gate. Each frame generated and
transmitted all 76,800 pixels through 15 full-frame strip submissions.

The leading quality-neutral hypothesis is to byte-swap the next free RGB565
strip before waiting for the previous DMA, then submit it already prepared.
The current display pipeline renders the next block while transfer is active,
but drains DMA before doing conversion in `submit()`. The integrated review
estimates that about 2.6–2.8 ms of conversion may move into roughly 2.25 ms of
strip transfer overlap. This was implemented as the isolated
[DMA preparation candidate](../experiments/voxel-worlds-003/prototype-dma-overlap-002/README.md)
with live control, exact host/lifetime tests and a retained-method Xtensa probe.
It is now integrated and physically measured on l/m/n as reported above.
Saltglass itself has not been requalified with the new mode; its earlier
measurements remain tied to its older image.
The detailed [optimization review](../experiments/voxel-worlds-003/prototype-skyreef-performance-001/cross-review/saltglass-integrated-optimization-review-001.md)
and [Saltglass campaign evidence](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/README.md)
keep measurements, estimates and open tests separate. The startup OTA
self-test record was not captured during that historical Saltglass install,
and the panel has no GRAM readback; neither gap is inferred from software frame hashes. The detailed
[campaign report](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-saltglass-analysis-001/PHYSICAL-RESULTS-001.md)
includes six repeats for each of 30 preset/parameter/transport configurations,
all raw-data provenance, and the recovery audit.

The Stormglass v2 registered O2 image is a historical checkpoint and is no
longer installed. Its exact-image window-path run covered 18 cohorts / 1,728
timed frames at 240 MHz CPU and 40 MHz LCD. V2a/v2b worst intervals were
49.034/50.220 ms; every sample passed the 12 FPS floor. V2a/v2b medians were
46.082/48.988 ms. A matched window/stream comparison found mean rates of
21.562→21.890 FPS for v2a and 20.443→20.682 FPS for v2b; peak stream samples
were 22.729 and 20.922 FPS. Paired seeds and final frame/state hashes matched,
and stream improved median/p95/max across all six combinations. The old
campaign ended on v2a in stream mode. Its exact reports remain linked here;
those measurements do not describe the current O3 app.
The corrected original trio remains physically qualified on its separate exact
image: 27 cohorts / 2,592 timed frames and a 73.323 ms worst interval in
Verdant Sink. Requalify it on the current integrated image before treating all five scenes
as one fully validated lineup.

The current source also contains the lightweight live horizon-row command and
Saltglass's normalized eye-height parameter. On that earlier image, eye height
39 (maximum) had a 37,066 µs pooled median versus 37,008 µs at height 27
(minimum). Draw depth is not live-adjustable; max depth 72 is the full-quality
default with fixed 2-unit steps. Reduced depth 56 and 48 remain optional A/B
variants, not selected quality settings.

## Voxel camera and draw-depth trials — 2026-12-04

After the original Saltglass 180-cohort campaign, the O2 max-depth-72 image
was restored as the mission image for the depth/camera trials. The exact evidence is
in the [physical framing campaign](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/README.md).

Depth candidates were built from the same source fingerprint and compared on
Saltglass preset 0, `x=0.5`, maximum eye height `y=1`, automatic horizon,
stream transport, 16-row strips and parallel rendering/computation enabled.
Each image ran six cohorts of 96 full-resolution frames:

| Max depth | Projection visit ceiling | Median interval | p95 | Maximum | Raster median | Present median |
|---:|---:|---:|---:|---:|---:|---:|
| 48 | 7,680 | 37.010 ms | 37.175 ms | 37.190 ms | 3.774 ms | 33.727 ms |
| 56 | 8,960 | 37.001 ms | 37.177 ms | 37.229 ms | 3.809 ms | 33.735 ms |
| 72 | 11,520 | 37.000 ms | 37.019 ms | 37.049 ms | 3.845 ms | 33.869 ms |

Lower depth reduced the source-level projection ceiling by 22.2% at 56 and
33.3% at 48, but the complete-frame median stayed ~37 ms. The change is not a
useful whole-frame FPS gain; it is optional compute headroom paired with a
visible loss of distant structure. Keep depth 72 as the default.

The separate exploratory camera matrix covered Voxel Worlds, Tidelock, Rift
Causeway, Canopy, Saltglass and Solar Flux presets. It contains 99 cohorts and
9,504 frames. Pooled median/p95/max were 41.751/52.974/56.059 ms, so every
sample stayed within the requested 83.333 ms (12 FPS) floor. Horizon rows
`auto`, `42` and `32` produced three distinct software frame hashes in all 33
tested scene/preset/parameter groups. This confirms that the live setting
changes the rendered buffer, not that the physical panel pixels were read
back.

The steeper horizon did not yield a consistent timing benefit. Camera height
is nearly free on some routes but raised the Amber Rift Voxel Worlds preset
from roughly 49 ms to 55 ms median at the tested high eye. It remains above
12 FPS, with less headroom. `param_y` meanings vary by scene: camera height on
terrain worlds, density on Canopy and flare lift on Solar Flux. The full
per-cohort distributions and software-hash checks are in the [machine-readable
analysis](../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/scene-camera-matrix-001/analysis/analysis.json).

The separate Foundation instrument retains its own numerical, native desktop
and target-build findings in [MISSION-FINDINGS](MISSION-FINDINGS.md). Its
normal 30 fps scheduling cap is a control setting. The measured image/workload
combinations are recorded above; touch latency and full-lineup physical
qualification remain separate. Its state arenas,
simulation resolutions and rendering alternatives belong to that lane's
[architecture](ARCHITECTURE.md) and [display contract](DISPLAY.md), rather than
the richer timing tables here.

Candidate 004 uses O3, stream16/PIPE1, full intended detail and the SRAM polar
table for the derivative campaign:

| Derivative | Target | p95 range | p99 range | Approx. service rate |
|---|---:|---:|---:|---:|
| Aurora Throne | 30 fps | 46.216 ms | 46.222–46.223 ms | 21.6 fps |
| Ecliptic Crown | 30 fps | 75.324–75.325 ms | 75.326 ms | 13.3 fps |
| Ringed World | 16 fps | 62.272–62.278 ms | 62.297–62.304 ms | 16.1 fps |
| Supercell Strike | 16 fps | 85.044–85.046 ms | 85.154–85.159 ms | 11.8 fps |
| Lensing Crown | 32 fps | 76.470–86.284 ms | 76.895–86.889 ms | 11.6–13.1 fps |
| Silkstorm Vortex | 32 fps | 42.751 ms | 42.752–42.754 ms | 23.4 fps |

Per-run percentiles are shown as ranges, rather than concatenating repeats to
manufacture a percentile. Lensing Crown's repeat variation remains unexplained
despite matching frame hash and heap. Stable heap does not rule out cache,
scheduling or pipeline effects.

## Interpreting smoothness and screenshots

`SMOOTH` stores up to 600 contiguous samples in fixed BSS, after eight warmups.
It emits serial data after the timed loop and final DMA drain. The retained
report tools recompute percentiles, missed deadlines and consecutive misses
from raw samples and check receipt identity, firmware and serial hashes.

With PIPE1, the reported service interval can end while the final DMA remains
in flight; the tail drain is recorded separately. It is not an optical panel
scanout timestamp. `KERNBENCH` measures CPU work without LCD transfers. Owner
motion review, optical tearing, touch behavior and longer endurance are
separate qualification dimensions. An LCD GRAM readback confirms controller
memory pixels; a host render confirms native code output.

Optimization priority is to profile preparation/raster/transfer on target,
remove repeated work while keeping the visual model, and compare complete
frame service under the same image and clocks. Quality-reducing modes remain
explicit alternatives. The [bounded follow-up plan](../experiments/physical-envelope-001/research/RICHER-FOLLOWUP-001.md)
and [current physical work](CURRENT-STATE.md) retain the unresolved cases.
