# Amber003 ordinary-playback trace: independent review

**PASS: 24 closed ABBA cohorts / 2,304 presents, all actual-endpoint native pairs matching.** Fresh strict replay exactly reproduces retained analysis, independent interval/FPS/context/memory statistics agree, and all original raw/results/analysis/CSV hashes remain unchanged. No port was opened.

Math and worker improve P50/P95/P99/max in both repeats; cache regresses those statistics. All arms already use batching and have zero measured and whole-trace drop/clamp deltas. This gain improves cadence without recovering any previously lost simulation steps.

| Candidate | Cap | P50 ref / candidate ms | P95 ref / candidate ms | P99 ref / candidate ms | Max ref / candidate ms | P50 reduction |
|---|---:|---:|---:|---:|---:|---:|
| amber003-cache | 0 | 54.138 / 54.981 | 55.120 / 55.204 | 55.325 / 55.884 | 55.325 / 55.884 | -1.557% |
| amber003-cache | 30 | 54.111 / 54.976 | 55.120 / 55.209 | 55.325 / 55.885 | 55.325 / 55.885 | -1.599% |
| amber003-math | 0 | 54.138 / 51.879 | 55.120 / 52.213 | 55.325 / 52.887 | 55.325 / 52.887 | 4.173% |
| amber003-math | 30 | 54.111 / 51.883 | 55.120 / 52.233 | 55.325 / 52.887 | 55.325 / 52.887 | 4.117% |
| amber003-worker | 0 | 54.138 / 43.080 | 55.120 / 44.121 | 55.325 / 44.151 | 55.325 / 44.152 | 20.426% |
| amber003-worker | 30 | 54.111 / 43.080 | 55.120 / 44.120 | 55.325 / 44.150 | 55.325 / 44.152 | 20.386% |

| Candidate | Cap | Median FPS ref / candidate | Average FPS ref / candidate | Peak sample FPS ref / candidate |
|---|---:|---:|---:|---:|
| amber003-cache | 0 | 18.47131 / 18.18810 | 18.37079 / 18.21690 | 18.77511 / 18.80901 |
| amber003-cache | 30 | 18.48053 / 18.18976 | 18.37433 / 18.21517 | 18.77723 / 18.80937 |
| amber003-math | 0 | 18.47131 / 19.27562 | 18.37079 / 19.36575 | 18.77511 / 19.98122 |
| amber003-math | 30 | 18.48053 / 19.27414 | 18.37433 / 19.35844 | 18.77723 / 19.98122 |
| amber003-worker | 0 | 18.47131 / 23.21263 | 18.37079 / 23.07963 | 18.77511 / 23.45326 |
| amber003-worker | 30 | 18.48053 / 23.21263 | 18.37433 / 23.07962 | 18.77723 / 23.45326 |

Average FPS is count / summed intervals, and peak is one sample. Cache has a slightly faster best sample despite worse median/mean/tails; peak does not justify adoption. All 2,304 samples meet ≤83,333 µs and none meets ≤35,714 µs. Configured cap 30 is not an achieved 30 FPS rate.

## Actual work and endpoints

Per 96-present cohort after 30 warmup presents; repeats agree. Reference values also agree across the three trials.

| Scene | Cap | Warmup steps | Measured steps | Final App step | Measured dropped / clamped µs |
|---|---:|---:|---:|---:|---:|
| amber003-cache | 0 | 94 | 316 | 410 | 0 / 0 |
| amber003-cache | 30 | 94 | 316 | 410 | 0 / 0 |
| amber003-math | 0 | 89 | 297 | 386 | 0 / 0 |
| amber003-math | 30 | 89 | 298 | 387 | 0 / 0 |
| amber003-worker | 0 | 75 | 249 | 324 | 0 / 0 |
| amber003-worker | 30 | 75 | 249 | 324 | 0 / 0 |
| stormglass-v2m | 0 | 94 | 313 | 407 | 0 / 0 |
| stormglass-v2m | 30 | 94 | 313 | 407 | 0 / 0 |

The 7,206 measured contexts comprise reference 3,756, cache 1,264, math 1,190 and worker 996. Shorter windows require fewer fixed steps over the same number of presents. Five dynamic native keys cover reference 407, cache 410, math 386/387 and worker 324. Math cap 30 ends one step later than cap 0; each endpoint has its own exact oracle. Do not compare final images as the same camera phase. Fixed-N tests separately hold supplied work equal.

## Repeat direction and overlapping phases

| Candidate | Cap | First paired P50 reduction | Second paired P50 reduction |
|---|---:|---:|---:|
| amber003-cache | 0 | -1.547896% | -1.562702% |
| amber003-cache | 30 | -1.598566% | -1.596718% |
| amber003-math | 0 | 4.172670% | 4.170900% |
| amber003-math | 30 | 4.113918% | 4.117462% |
| amber003-worker | 0 | 20.425579% | 20.425579% |
| amber003-worker | 30 | 20.382931% | 20.385873% |

All four interval statistics regress for cache and improve for math/worker in all paired repeats. Cap-0 phase P50 milliseconds follow; phases overlap and cannot be summed into complete intervals.

| Candidate | Update ref / candidate | Raster ref / candidate | Present ref / candidate |
|---|---:|---:|---:|
| amber003-cache | 20.796 / 21.679 | 6.210 / 4.427 | 32.300 / 31.839 |
| amber003-math | 20.796 / 18.442 | 6.210 / 4.430 | 32.300 / 31.880 |
| amber003-worker | 20.796 / 9.912 | 6.210 / 4.417 | 32.300 / 31.898 |

Reference→cache includes common column/runtime refactoring; it does not isolate the row cache alone. Less raster work was mostly hidden under DMA, while projection grew. No pixels/detail/precision/clock changed. Full RGB565 still sends 153,600 B; the 40 MHz payload floor remains 30.720 ms.

## Resource and provenance boundary

| Observation | Value / scope |
|---|---|
| Minimum timed free internal heap / largest block | 127,276 / 86,004 B |
| Recorded lifetime heap minimum | 121,444 B; includes untimed work |
| Minimum loop / worker stack high-water | 4,028 / 3,452 B remaining; cumulative |
| Maximum sampled pipeline service gap | 2,088 µs; excludes other update/input/optical latency |

The exact image and settings match the [fixed review](FIXED-REVIEW-001.md): clean D37 / tree 501, app `1abe1bbb…d735b`, retained first-frame self-test PASS and selected/running VALID at 0x190000; native 320×240, CPU 240 / LCD 40 MHz, window 16, batch 1 / prepare 1, common workers, preset 0 / palette 1, params (.5,.5), auto horizon, HUD/damage off. Benchsteps 1 is ignored by trace scheduling.

Raw order/configuration/native audits accept no reset/noise, timed command, incomplete response or source/slot mismatch. Immutable capture outcome stays CAPTURED_PENDING_NATIVE; terminal analysis carries the separate valid-native result. Software finals do not inspect LCD GRAM or every intermediate physical panel frame. Broader presets/controls, motion/optical/touch/endurance and async memory admission remain separate.

Evidence: [independent groups/repeats/hashes](trace-review-001/review.json), [fresh strict replay](trace-review-001/strict-replay/analysis.json), [console](trace-review-001/strict-console.txt), [recalculator](recalculate.py), [raw capture](../../../evidence/amber003-physical-001/trace-abba-001/results.json), [UART](../../../evidence/amber003-physical-001/trace-abba-001/uart.jsonl), [actual-endpoint native manifest](../../../evidence/amber003-physical-001/trace-oracles-001/manifest.json).

```powershell
python experiments/voxel-worlds-003/research/next-voxel-headroom-001/amber-physical-review-001/recalculate.py --capture experiments/voxel-worlds-003/evidence/amber003-physical-001/trace-abba-001 --output experiments/voxel-worlds-003/research/next-voxel-headroom-001/amber-physical-review-001/trace-review-NEW
```

Use a fresh output folder. Continue worker as the measured leader and math as the serial alternative; preserve cache-only as a negative result.
