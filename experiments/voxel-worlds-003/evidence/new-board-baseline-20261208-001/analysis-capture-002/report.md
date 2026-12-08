# New-board source-244 fixed-N1 baseline — independent replay

**Finding:** source-reported software cadence was equivalent to 18.87 fps in Coral Labyrinth; 15.87 fps in Manta Drift; 10.87 fps in Stellar Estuary. The result depends strongly on scene. This is the pre-optimization baseline; it is not a physical LCD frame-rate or scanout measurement.

Target `b4:a6:4a:7a:fd:a8`; source `244194ff7912`; app SHA `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`. Run result: `CAPTURED_AND_AUDITED`, 3 cohorts, 96 samples each, 30 warmup frames each, fixed N1/batch1. DTR/RTS low. Independent checks verified 16 frozen input files, 26 correlated status quartets, 288 timed samples, zero host TX during timed windows, and 3 exact native frame/state hash pairs.

## Software interval results

| Scene | mean µs | p50 µs | p95 µs | p99 µs | max µs | equiv. fps |
| --- | --- | --- | --- | --- | --- | --- |
| Coral Labyrinth | 52,994.4 | 52,998 | 53,053 | 53,074 | 53,074 | 18.87 |
| Manta Drift | 62,994.9 | 62,998 | 63,057 | 63,103 | 63,103 | 15.87 |
| Stellar Estuary | 92,000.4 | 91,999 | 92,052 | 92,140 | 92,140 | 10.87 |

Percentiles use nearest-rank `sorted[ceil(p·N)-1]`; at even N the P50 is the lower central sample. Equivalent FPS is `1,000,000 / arithmetic-mean interval`; it is a software cadence measure.

### Samples meeting target frame budgets

| Scene | 12 fps ≤ 83,333 µs | 20 fps ≤ 50,000 µs | 24 fps ≤ 41,666 µs | 28 fps ≤ 35,714 µs | 30 fps ≤ 33,333 µs |
| --- | --- | --- | --- | --- | --- |
| Coral Labyrinth | 96/96 | 0/96 | 0/96 | 0/96 | 0/96 |
| Manta Drift | 96/96 | 0/96 | 0/96 | 0/96 | 0/96 |
| Stellar Estuary | 0/96 | 0/96 | 0/96 | 0/96 | 0/96 |

A sample counts only when its source-reported `interval_us` is at or below the floor of the target budget. The denominator is the exact 96 samples per scene (288 pooled); the table reports raw `met/total` counts.

Pooled across the three selected scenes: mean interval 69,329.9 µs; nearest-rank p50/p95/p99/max 62,998/92,027/92,064/92,140 µs. Pooled threshold counts: 12 fps 192/288, 20 fps 0/288, 24 fps 0/288, 28 fps 0/288, 30 fps 0/288. This pooled view is not a single-scene FPS claim.

## Phase timings

The total inter-present `interval_us` is the primary cadence observation. Phase columns below are independent metrics, not additive budgets: rendering overlaps outstanding DMA; main/worker/join are nested render measurements; ownership/completion/wait are overlapping pipeline observations. `present_us` is the pipeline call duration. Summing these values would double-count work. The final row is the arithmetic remainder `interval_us − sim_us − present_us`; it includes time outside the two separately timed regions and is not a directly instrumented phase.

### Coral Labyrinth / `atlas-biomes`

| Phase metric | mean µs | p50 | p95 | p99 | max |
| --- | --- | --- | --- | --- | --- |
| sim | 19,477.9 | 19,487 | 19,700 | 19,771 | 19,771 |
| raster | 7,519.1 | 7,522 | 7,555 | 7,577 | 7,577 |
| compose | 109.6 | 109 | 116 | 117 | 117 |
| submit | 420.5 | 419 | 427 | 428 | 428 |
| wait | 20,400.9 | 20,400 | 20,420 | 20,427 | 20,427 |
| present | 32,151.8 | 32,151 | 32,159 | 32,161 | 32,161 |
| main_render | 7,230.2 | 7,220 | 7,290 | 7,305 | 7,305 |
| worker_render | 6,974.8 | 6,983 | 7,014 | 7,023 | 7,023 |
| join | 194.1 | 195 | 231 | 246 | 246 |
| service_gap | 2,084.9 | 2,084 | 2,091 | 2,092 | 2,092 |
| service | 728.9 | 729 | 739 | 744 | 744 |
| compare | 0.0 | 0 | 0 | 0 | 0 |
| transfer_ownership | 31,072.5 | 31,071 | 31,080 | 31,081 | 31,081 |
| completion_observed | 32,094.1 | 32,093 | 32,101 | 32,103 | 32,103 |
| prepare | 2,681.8 | 2,674 | 2,711 | 2,721 | 2,721 |
| interval remainder after sim + present | 1,364.7 | 1,358 | 1,604 | 1,640 | 1,640 |
### Manta Drift / `kinetic-life`

| Phase metric | mean µs | p50 | p95 | p99 | max |
| --- | --- | --- | --- | --- | --- |
| sim | 29,257.8 | 29,227 | 29,571 | 29,594 | 29,594 |
| raster | 7,482.6 | 7,502 | 7,773 | 7,789 | 7,789 |
| compose | 73.2 | 72 | 76 | 87 | 87 |
| submit | 408.1 | 407 | 415 | 416 | 416 |
| wait | 20,795.1 | 20,744 | 21,131 | 21,155 | 21,155 |
| present | 32,264.3 | 32,269 | 32,304 | 32,320 | 32,320 |
| main_render | 7,040.8 | 7,001 | 7,318 | 7,355 | 7,355 |
| worker_render | 6,883.2 | 6,895 | 7,140 | 7,165 | 7,165 |
| join | 333.6 | 333 | 405 | 427 | 427 |
| service_gap | 2,084.5 | 2,084 | 2,090 | 2,092 | 2,092 |
| service | 619.4 | 618 | 634 | 642 | 642 |
| compare | 0.0 | 0 | 0 | 0 | 0 |
| transfer_ownership | 31,055.9 | 31,054 | 31,063 | 31,065 | 31,065 |
| completion_observed | 32,230.0 | 32,235 | 32,270 | 32,286 | 32,286 |
| prepare | 2,678.2 | 2,668 | 2,729 | 2,737 | 2,737 |
| interval remainder after sim + present | 1,472.9 | 1,489 | 1,792 | 1,980 | 1,980 |
### Stellar Estuary / `radiance-nebula`

| Phase metric | mean µs | p50 | p95 | p99 | max |
| --- | --- | --- | --- | --- | --- |
| sim | 58,476.8 | 58,481 | 58,543 | 58,567 | 58,567 |
| raster | 9,459.3 | 9,418 | 9,647 | 9,655 | 9,655 |
| compose | 61.8 | 61 | 69 | 71 | 71 |
| submit | 484.5 | 483 | 492 | 493 | 493 |
| wait | 18,863.0 | 18,880 | 19,022 | 19,038 | 19,038 |
| present | 32,383.7 | 32,363 | 32,461 | 32,474 | 32,474 |
| main_render | 9,011.0 | 8,931 | 9,223 | 9,240 | 9,240 |
| worker_render | 8,957.2 | 8,916 | 9,135 | 9,166 | 9,166 |
| join | 369.4 | 370 | 427 | 443 | 443 |
| service_gap | 2,095.9 | 2,096 | 2,096 | 2,096 | 2,096 |
| service | 658.5 | 658 | 667 | 671 | 671 |
| compare | 0.0 | 0 | 0 | 0 | 0 |
| transfer_ownership | 31,136.4 | 31,135 | 31,144 | 31,146 | 31,146 |
| completion_observed | 32,320.2 | 32,301 | 32,390 | 32,412 | 32,412 |
| prepare | 2,679.4 | 2,679 | 2,695 | 2,698 | 2,698 |
| interval remainder after sim + present | 1,139.8 | 1,144 | 1,251 | 1,292 | 1,292 |

## Memory and stack telemetry

| Scene | sample free heap min B | sample free heap mean B | largest block min B | heap min configured→post B | loop stack HWM configured/post B | worker stack HWM configured/post B | arena used/capacity B | scene+app+arena allocated B | strip blocks B | benchmark static B |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Coral Labyrinth | 126,696 | 126,696.0 | 86,004 | 119,960 → 119,056 | 4,028/4,028 | 3,452/3,452 | 101,376/101,376 | 888+596+101,376 | [10240, 10240] | 11,776 |
| Manta Drift | 126,536 | 126,536.0 | 86,004 | 118,896 → 118,896 | 4,028/4,028 | 3,436/3,436 | 101,376/101,376 | 1,048+596+101,376 | [10240, 10240] | 11,776 |
| Stellar Estuary | 126,592 | 126,592.0 | 86,004 | 118,896 → 118,896 | 4,028/4,028 | 3,212/3,212 | 99,328/101,376 | 992+596+101,376 | [10240, 10240] | 11,776 |

Per-sample free heap/largest-block values come from benchmark samples. `heap_min` is the firmware's lifetime minimum-free-heap field; the status pair shows its before/after values. Stack columns preserve the firmware's reported `*_stack_hwm_bytes` fields without inferring allocation or headroom. Resource allocations are live allocator block sizes; driver/RTOS overhead is additional per firmware scope.

## Native software endpoint contact sheet

![Three native software endpoint previews; not LCD captures](native-endpoint-contact-sheet.png)

Each panel is the retained host-native RGB565 software raster at App step 126. Its frame and state hashes match that scene's physical capture `bench_end`. This is a software endpoint oracle: it does not show LCD GRAM, panel scanout, camera pixels, optical cadence, or live new-board panel output.

## Independent replay and provenance

- `results.json` SHA-256: `cfe20d7c75a98e95becf651ddeb762cb25cbf6898d55a185bf908aec3f99454f`
- `uart.jsonl` SHA-256: `dd241a62a5e853aaee1a259405860661492ddc53b3f982e9b3088d3057581220`
- Native manifest SHA-256: `b80c97a19c444b6c41473c740c772ba6a64ef163e6823b7ec1807accadfe7aff`
- New-board app SHA-256: `a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da`; native exe SHA-256: `cb9e28e3d2c65689ae1af07cddade5f33034692f994e42a66e6a630b73184fd4`
- Host freeze: all 16 actual recorded entries were individually checked for exact `sha256`, `mtime_ns`, and `bytes`; the capture records `PASS_UNCHANGED` after close. Current firmware fingerprint also matches `ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b` and is clean.
- Earlier `capture-001` remains the zero-cohort negative: results SHA `6dc85e58c468bfd25ff46922224528dc5abf7c55d2f16df0a1f4a7a12d720bb4`, UART SHA `5836de3161ee6586529c4d6e57a22fda8d89f88d7e501178098d4ef99ca3deee`.
- No cross-board gain is claimed. Historical old-board source-7 N1 and source-244 N4 baselines have different board/source/workload contexts and cannot be subtracted from or ranked against this new-board source-244 N1 run.

The machine-readable replay is [replay-analysis.json](replay-analysis.json). The reproducible independent parser is [replay_analysis.py](replay_analysis.py).
