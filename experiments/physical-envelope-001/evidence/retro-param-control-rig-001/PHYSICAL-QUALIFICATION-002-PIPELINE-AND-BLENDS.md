# PFX physical qualification 002: pipeline crossover and layered blends

## Qualification conditions

- The mission board was reconnected on COM28. A no-reset read-only preflight verified the classic ESP32-D0WD-V3 identity, 240 MHz CPU, 4 MiB flash, PFX O3 image MD5 and source digest, then read PFX status without changing parameters.
- The connection preflight did not directly probe the MAC; the board MAC had been verified earlier as `b8:bb:11:82:b2:24` before the unique PFX image was installed. COM16 and COM27 were not opened.
- The active app matched PFX O3 SHA-256 `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`, MD5 `e6e0a6448d335461735a252963c699c1` and source digest `b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a`.
- Each cohort used 5 × 120-frame repetitions at 240 MHz CPU and 40 MHz SPI, native 320×240 RGB565, with no overlay or scaling.
- Times are completed frame-service intervals, not optical scanout. The paired transport cohorts held all PFX parameters constant except layers/detail and PIPE mode.

## PIPE0/PIPE1 crossover

The p95 values below are the maximum of five repeated benchmark p95s for each tuple. The same renderer frame hash was observed in both transport modes for every pair.

| Layers × detail | PIPE0 p95 (ms) | PIPE1 p95 (ms) | PIPE1 gain (ms) | Gain (%) | Frame hash matched |
| ---: | ---: | ---: | ---: | ---: | :---: |
| 1×1 | 40.561 | 38.505 | 2.056 | 5.07 | yes |
| 4×2 | 111.813 | 109.755 | 2.058 | 1.84 | yes |
| 8×4 | 314.280 | 312.223 | 2.057 | 0.65 | yes |

PIPE1 reduced the completed-frame p95 by about 2.06 ms at all three loads. Its relative contribution falls from about 5.1% at 1×1 to 0.65% at 8×4 as computation dominates. This is consistent with a roughly fixed schedule/transfer-wait saving; it does not make the high-work tuple suitable for real-time animation.

Cohort evidence: [1×1 PIPE0](physical-qualification-024-pipeline-l1d1-stream16-p0/README.md), [1×1 PIPE1](physical-qualification-025-pipeline-l1d1-stream16-p1/README.md), [4×2 PIPE0](physical-qualification-026-pipeline-l4d2-stream16-p0/README.md), [4×2 PIPE1](physical-qualification-027-pipeline-l4d2-stream16-p1/README.md), [8×4 PIPE0](physical-qualification-028-pipeline-l8d4-stream16-p0/README.md), [8×4 PIPE1](physical-qualification-029-pipeline-l8d4-stream16-p1/README.md).

## Higher-load transport variants

These five-repeat cohorts compare each remaining transport with stream16/PIPE1 at the same workload. Positive deltas are slower than the reference.

| Layers × detail | Transport | Interval p95 (ms) | Delta vs stream16/PIPE1 (ms) |
| ---: | --- | ---: | ---: |
| 1×1 | direct16/PIPE1 | 38.712 | +0.207 |
| 1×1 | stream8/PIPE1 | 38.558 | +0.053 |
| 1×1 | legacy4/PIPE0 | 51.212 | +12.707 |
| 4×2 | direct16/PIPE1 | 109.963 | +0.208 |
| 4×2 | stream8/PIPE1 | 109.809 | +0.054 |
| 4×2 | legacy4/PIPE0 | 123.712 | +13.957 |
| 8×4 | direct16/PIPE1 | 312.431 | +0.208 |
| 8×4 | stream8/PIPE1 | 312.277 | +0.054 |
| 8×4 | legacy4/PIPE0 | 325.477 | +13.254 |

At the repeated 1×1 load, direct16/PIPE1 is about 0.207 ms behind stream16/PIPE1, stream8/PIPE1 is about 0.053 ms behind, and legacy4/PIPE0 is about 12.707 ms behind. At 4×2 and 8×4, direct16/PIPE1 stays about 0.21 ms behind, stream8/PIPE1 about 0.054 ms behind, and legacy4/PIPE0 is 13.25–13.96 ms slower. All variants preserve the same renderer frame hash.

Cohort evidence: [1×1 direct16](physical-qualification-042-pipeline-l1d1-direct16-p1/README.md), [1×1 stream8](physical-qualification-043-pipeline-l1d1-stream8-p1/README.md), [1×1 legacy4](physical-qualification-044-pipeline-l1d1-legacy4-p0/README.md), [4×2 direct16](physical-qualification-032-pipeline-l4d2-direct16-p1/README.md), [8×4 direct16](physical-qualification-033-pipeline-l8d4-direct16-p1/README.md), [4×2 stream8](physical-qualification-034-pipeline-l4d2-stream8-p1/README.md), [8×4 stream8](physical-qualification-035-pipeline-l8d4-stream8-p1/README.md), [4×2 legacy4](physical-qualification-036-pipeline-l4d2-legacy4-p0/README.md), [8×4 legacy4](physical-qualification-037-pipeline-l8d4-legacy4-p0/README.md).

## Blend operators under layered work

The 2×2 and 4×2 sweeps used five repeats and four native LCD GRAM snapshots each. The maximum 8×4 sweep used three repeats and no readback to limit extra serial traffic. Frame hashes were stable across repeats.

| Layers × detail | Blend | Repeats | Interval p95 (ms) | Render p95 (ms) | Frame hash |
| ---: | --- | ---: | ---: | ---: | --- |
| 2×2 | average-sum | 5 | 78.162 | 78.156 | b525b00b |
| 2×2 | product interference | 5 | 69.136 | 69.130 | 0c0425ea |
| 2×2 | absolute difference | 5 | 76.225 | 76.219 | 5c688c52 |
| 2×2 | sign-gated | 5 | 69.136 | 69.130 | d150b2aa |
| 4×2 | average-sum | 5 | 127.808 | 127.802 | 31fbd8b8 |
| 4×2 | product interference | 5 | 109.755 | 109.749 | 17e76e25 |
| 4×2 | absolute difference | 5 | 123.937 | 123.931 | 4b0e9bf8 |
| 4×2 | sign-gated | 5 | 109.755 | 109.749 | 90dbb31a |
| 8×2 | average-sum | 5 | 227.108 | 227.101 | a1efc639 |
| 8×2 | product interference | 5 | 190.994 | 190.987 | b39c1543 |
| 8×2 | absolute difference | 5 | 219.372 | 219.365 | 5545f563 |
| 8×2 | sign-gated | 5 | 190.994 | 190.987 | 66795728 |
| 8×4 | average-sum | 3 | 384.439 | 384.433 | 170e318d |
| 8×4 | product interference | 3 | 312.222 | 312.216 | 06c1e749 |
| 8×4 | absolute difference | 3 | 371.541 | 371.535 | 0810d7b7 |
| 8×4 | sign-gated | 3 | 312.222 | 312.216 | ddad4048 |

Product interference and sign-gated blending tie for fastest at every measured layer/detail point: 2×2, 4×2, 8×2 and 8×4. They are materially different algorithms and the GRAM captures show different structures, so performance selection remains a visual-quality decision.
At 8×2, average-sum is 227.108 ms, absolute difference 219.372 ms, and product/sign-gated both 190.994 ms across five repeats.
At 8×4, average-sum reaches 384.439 ms and absolute difference 371.541 ms, while product and sign-gated both measure 312.222 ms. Average-sum is 72.217 ms slower than product.

Cohort evidence: [2×2 blend sweep with native GRAM captures](physical-qualification-030-blend-l2d2/README.md), [4×2 blend sweep with native GRAM captures](physical-qualification-031-blend-l4d2/README.md), [8×2 blend sweep with native GRAM captures](physical-qualification-039-blend-l8d2/README.md), [8×4 maximum-load blend sweep](physical-qualification-038-blend-l8d4/README.md).

## Scale and palette modulation

Scale and hue were swept independently at 2×2 using five 120-frame repeats per value and a native LCD GRAM capture for each value. Output hashes change with every setting while render/interval p95 stays effectively constant; the parameter changes do not alter the work count.

| Control | Value | Repeats | Interval p95 range (ms) | Distinct repeat hashes |
| --- | ---: | ---: | ---: | ---: |
| scale_q8 | 64 | 5 | 69.136–69.136 | 1 |
| scale_q8 | 304 | 5 | 69.136–69.136 | 1 |
| scale_q8 | 544 | 5 | 69.136–69.136 | 1 |
| scale_q8 | 784 | 5 | 69.135–69.136 | 1 |
| scale_q8 | 1024 | 5 | 69.135–69.136 | 1 |
| hue | 0 | 5 | 69.135–69.136 | 1 |
| hue | 51 | 5 | 69.136–69.136 | 1 |
| hue | 102 | 5 | 69.135–69.136 | 1 |
| hue | 153 | 5 | 69.136–69.136 | 1 |
| hue | 204 | 5 | 69.136–69.136 | 1 |
| hue | 255 | 5 | 69.135–69.136 | 1 |

The scale sweep covers 5 values and the hue sweep covers 6. Each repeated tuple has one stable frame hash; scale and hue therefore add visual control without a measurable performance penalty at this load.
Captures: [scale states](physical-qualification-040-scale-l2d2/README.md), [hue states](physical-qualification-041-hue-l2d2/README.md).

## Repeated endurance qualification

| Workload | Repeats | Interval p95 range (ms) | Heap integrity | Before/after GRAM hash | Result |
| --- | ---: | ---: | :---: | --- | :---: |
| 1×1 low work | 20 × 120 | 38.503–38.505 | pass | 039d08e5 / 039d08e5 (match) | PASS at 24 fps |
| 2×1 medium | 20 × 120 | 49.147–49.147 | pass | f860b1b5 / f860b1b5 (match) | PASS at 18 fps |

Both repeat soaks include a 120-second live preview, 20 × 120-frame benchmark repeats and LCD GRAM captures immediately before and after the cohort. Matching before/after hashes verify deterministic rendering at the captured tick; they do not establish an optical-panel camera measurement.
Evidence: [1×1 low-work repeat soak](physical-qualification-045-lowwork-soak-repeat/README.md), [2×1 medium repeat soak](physical-qualification-046-medium-soak-repeat/README.md).

## Ten-minute medium-load stability cohort

The 2×1 medium tuple remained live for 600 seconds before 20 × 120-frame PFX BENCH repeats. No reset, serial error, or heap-integrity failure was present in the raw capture.

| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |
| ---: | ---: | ---: | :---: | --- | :---: |
| 600 s | 20 × 120 | 49.147–49.147 ms | pass | f860b1b5 / f860b1b5 (match) | PASS at 18 fps |

The matched fixed-tick GRAM hash and unchanged p95 versus the earlier 120-second medium soaks show no measurable timing drift across this ten-minute run. The readback is from LCD controller GRAM, not an optical camera capture.
Evidence: [10-minute medium-load soak with 2,400 raw frame samples and paired native GRAM readbacks](physical-qualification-052-medium-10min-soak/README.md).

## Repeated ten-minute medium stability cohort

The same 2×1 tuple completed a second independent 600-second live preview followed by 20 × 120-frame repeats.

| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |
| ---: | ---: | ---: | :---: | --- | :---: |
| 600 s | 20 × 120 | 49.147–49.147 ms | pass | f860b1b5 / f860b1b5 (match) | PASS at 18 fps |

This second ten-minute run reproduces the first cohort’s 49.147 ms p95 and `f860b1b5` GRAM hash. The match across separate sessions supports stable frame timing and deterministic fixed-tick output under the qualified medium workload.
Evidence: [repeated ten-minute medium-load soak with 2,400 raw frame samples and paired native GRAM readbacks](physical-qualification-060-medium-10min-repeat/README.md).

## One-hour medium-load stability cohort

The qualified 2×1 tuple remained live for 60 minutes before 20 × 120-frame repeats. The post-soak capture returned a complete identity, timing, heap and LCD readback record.

| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |
| ---: | ---: | ---: | :---: | --- | :---: |
| 60 min | 20 × 120 | 49.147–49.147 ms | pass | f860b1b5 / f860b1b5 (match) | PASS at 18 fps |

The one-hour live period reproduced the two ten-minute results exactly: 49.147 ms p95, intact heap integrity and the same fixed-tick GRAM hash `f860b1b5`. No reset, serial error or malformed record was found.
Evidence: [one-hour medium-load soak with 2,400 raw frame samples and paired native GRAM readbacks](physical-qualification-061-medium-1h-soak/README.md).

## Post-medium low-work recovery check

After the ten-minute medium soak and live-control sequence, the 1×1 workload was repeated 20 × 120 frames at 24 fps.

| Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |
| ---: | ---: | :---: | --- | :---: |
| 20 × 120 | 38.503–38.505 ms | pass | 039d08e5 / 039d08e5 (match) | PASS at 24 fps |

This matches the earlier 1×1 p95 envelope and fixed-tick image hash, with no detectable performance or heap recovery penalty after medium compute.
Evidence: [post-medium low-work qualification with 2,400 raw frame samples](physical-qualification-054-post-medium-lowwork/README.md).

## Post-maximum low-work recovery check

After the five-minute 8×4 maximum-compute soak and repeated live transitions, the 1×1 workload was repeated 20 × 120 frames at 24 fps.

| Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |
| ---: | ---: | :---: | --- | :---: |
| 20 × 120 | 38.503–38.505 ms | pass | 039d08e5 / 039d08e5 (match) | PASS at 24 fps |

The repeated low-work result returned to the earlier 38.503–38.505 ms p95 envelope and matching tick-17 GRAM hash, with intact heap checks after the sustained maximum workload.
Evidence: [post-maximum low-work qualification with 2,400 raw frame samples](physical-qualification-059-post-max-lowwork/README.md).

## Repeated post-maximum low-work recovery check

After the second ten-minute 8×4 maximum-compute soak, the 1×1 workload was repeated 20 × 120 frames at 24 fps.

| Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |
| ---: | ---: | :---: | --- | :---: |
| 20 × 120 | 38.503–38.505 ms | pass | 039d08e5 / 039d08e5 (match) | PASS at 24 fps |

This repeats the earlier post-stress recovery envelope after the longer second maximum-compute run, with intact heap checks and a matching fixed-tick GRAM hash.
Evidence: [second post-maximum low-work qualification with 2,400 raw frame samples](physical-qualification-064-post-max-lowwork-repeat/README.md).

## Post-20-minute maximum-compute recovery check

After the 20-minute 8×4 live soak, 1×1 completed 20 × 120-frame repeats at 24 fps.

| Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |
| ---: | ---: | :---: | --- | :---: |
| 20 × 120 | 38.503–38.505 ms | pass | 039d08e5 / 039d08e5 (match) | PASS at 24 fps |

Evidence: [post-20-minute maximum-compute low-work recovery with 2,400 raw samples and paired GRAM captures](physical-qualification-066-post-maxwork-20min-recovery/README.md).

## Post-one-hour maximum-compute recovery check

After the one-hour 8×4 live soak, 1×1 completed 20 × 120-frame repeats at 24 fps.

| Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |
| ---: | ---: | :---: | --- | :---: |
| 20 × 120 | 38.503–38.504 ms | pass | 039d08e5 / 039d08e5 (match) | PASS at 24 fps |

Evidence: [post-one-hour maximum-compute low-work recovery with raw samples and paired GRAM captures](physical-qualification-068-post-maxwork-1h-recovery/README.md).

## Five-minute maximum-compute stability cohort

The 8×4 tuple remained live for 300 seconds before 5 × 120-frame repeats. This stress run is expected to miss 16 fps; its purpose is to qualify sustained maximum compute, heap integrity, serial capture and LCD readback stability.

| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Target |
| ---: | ---: | ---: | :---: | --- | :---: |
| 300 s | 5 × 120 | 312.222–312.223 ms | pass | 9bdf1c5f / 9bdf1c5f (match) | expected miss at 16 fps |

Evidence: [five-minute maximum-compute soak with raw repeated samples and paired GRAM captures](physical-qualification-056-maxwork-5min-soak/README.md).

## Ten-minute maximum-compute repeat

The 8×4 tuple ran live for 10 minutes, followed by 5 × 120-frame repeats. The 16 fps target miss is expected at this compute load; this is a stability and recovery test.

| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Target |
| ---: | ---: | ---: | :---: | --- | :---: |
| 10 min | 5 × 120 | 312.222–312.223 ms | pass | 9bdf1c5f / 9bdf1c5f (match) | expected miss at 16 fps |

The p95 range, heap integrity and fixed-tick GRAM hash reproduce the prior maximum-compute run; there was no reset or serial error.
Evidence: [ten-minute maximum-compute repeat with 600 raw frame samples and paired GRAM captures](physical-qualification-063-maxwork-10min-repeat/README.md).

## Twenty-minute maximum-compute endurance cohort

The 8×4 tuple ran live for 20 minutes, followed by 5 × 120-frame repeats. The frame-rate target miss is expected; the test checks endurance, heap integrity and LCD/serial stability.

| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM |
| ---: | ---: | ---: | :---: | --- |
| 20 min | 5 × 120 | 312.222–312.223 ms | pass | 9bdf1c5f / 9bdf1c5f (match) |

The result remains comparable with both shorter maximum-compute soaks; see the separate post-stress recovery cohort for the returned 1×1 performance.
Evidence: [20-minute maximum-compute soak with raw samples and paired native GRAM readbacks](physical-qualification-065-maxwork-20min-soak/README.md).

## One-hour maximum-compute endurance cohort

The 8×4 tuple ran live for 60 minutes, followed by 5 × 120-frame repeats. The frame-rate target miss is expected; the test checks endurance, heap integrity and LCD/serial stability.

| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM |
| ---: | ---: | ---: | :---: | --- |
| 60 min | 5 × 120 | 312.222–312.223 ms | pass | 9bdf1c5f / 9bdf1c5f (match) |

The 16 fps miss is expected for the maximum workload; interpret this alongside the subsequent 1×1 recovery result.
Evidence: [one-hour maximum-compute soak with paired GRAM captures and raw samples](physical-qualification-067-maxwork-1h-soak/README.md).

## Ten-minute 4×2 intermediate-compute stability

The 4×2, blend-1 tuple ran live for 10 minutes before 5 × 120-frame repeats. This workload is descriptive because the available acceptance floor is 16 fps.

| Repeats | p95 range | Approx. fps | Heap integrity | Frame hash | Before/after GRAM | 16 fps |
| ---: | ---: | ---: | :---: | --- | --- | :---: |
| 5 × 120 | 109.755–109.755 ms | 9.11 | pass | `7a1d4852` | `e24d065d` / `e24d065d` (match) | MISS |

The image and heap remained stable, but this visually richer tuple services only about 9.11 frames per second. The 1×1 recovery immediately afterward passed 20/20 at 24 fps and restored GRAM `039d08e5`.
Evidence: [4×2 ten-minute soak](physical-qualification-069-l4d2-10min-soak/README.md), [post-soak 1×1 recovery](physical-qualification-070-l4d2-lowwork-recovery/README.md).

## Post-4×2 intermediate-load recovery

| Repeats | p95 range | Heap integrity | Frame hash | Before/after GRAM | 24 fps |
| ---: | ---: | :---: | --- | --- | :---: |
| 20 × 120 | 38.503–38.505 ms | pass | `91c5c6d9` | `039d08e5` / `039d08e5` (match) | PASS |

Evidence: [post-4×2 1×1 recovery with 2,400 samples](physical-qualification-070-l4d2-lowwork-recovery/README.md).

## 4×2 blend-mode cost comparison

All four blend operators were compared at four layers × detail 2, with five 120-frame repeats and paired native LCD GRAM readbacks per operator.

| Blend | Repeats | p95 (ms) | Approx. fps | Heap minimum | Repeat-stable | GRAM before/after |
| --- | ---: | ---: | ---: | ---: | :---: | :---: |
| average-sum | 5 | 127.808 | 7.82 | 160,776 B | yes | `8307903b` match |
| product interference | 5 | 109.755 | 9.11 | 160,776 B | yes | `e24d065d` match |
| absolute difference | 5 | 123.937 | 8.07 | 160,776 B | yes | `05b2d54f` match |
| sign-gated | 5 | 109.755 | 9.11 | 160,776 B | yes | `35314e2b` match |

Product interference and sign-gated blend are tied at 109.755 ms. Average-sum costs 16.5% more time and absolute difference 12.9% more than that pair at this tuple. These operators produce distinct captured output, so blend 3 is a quality alternative with no measured timing penalty relative to blend 1 in this test.
Evidence: [4×2 four-mode blend comparison](physical-qualification-071-l4d2-blend-modes/README.md).

## Detail-cost comparison at four layers

Detail varied from 1 through 4 at four layers and product interference, with five 120-frame repeats per setting.

| Detail | Repeats | p95 (ms) | Approx. fps | Heap minimum | Repeat-stable | GRAM |
| ---: | ---: | ---: | ---: | ---: | :---: | --- |
| 1 | 5 | 69.777 | 14.33 | 160,776 B | yes | `231f0ebd` |
| 2 | 5 | 109.755 | 9.11 | 160,776 B | yes | `e24d065d` |
| 3 | 5 | 139.415 | 7.17 | 160,776 B | yes | `49036687` |
| 4 | 5 | 170.365 | 5.87 | 160,776 B | yes | `edbeeb3c` |

Reducing detail from 2 to 1 lowers p95 by 36.4% at four layers, but still misses 16 fps at 69.777 ms. Detail 3 and 4 cost 27.0% and 55.2% more than detail 2. These are explicit quality-control tradeoffs; the higher detail settings remain available.
Evidence: [four-layer detail sweep](physical-qualification-072-l4-detail-sweep/README.md).

## Layer-count cost curve at detail 1

Layer count varied from 1 through 8 while speed, scale, hue, blend and detail stayed fixed. Five 120-frame repeats and before/after GRAM captures were collected per point.

| Layers | Repeats | p95 (ms) | Approx. fps | 16 fps target | Heap minimum | Repeat-stable |
| ---: | ---: | ---: | ---: | :---: | ---: | :---: |
| 1 | 5 | 38.504 | 25.97 | PASS | 160,776 B | yes |
| 2 | 5 | 49.147 | 20.35 | PASS | 160,776 B | yes |
| 3 | 5 | 59.473 | 16.81 | PASS | 160,776 B | yes |
| 4 | 5 | 69.777 | 14.33 | MISS | 160,776 B | yes |
| 5 | 5 | 80.097 | 12.48 | MISS | 160,776 B | yes |
| 6 | 5 | 90.410 | 11.06 | MISS | 160,776 B | yes |
| 7 | 5 | 100.731 | 9.93 | MISS | 160,776 B | yes |
| 8 | 5 | 111.042 | 9.01 | MISS | 160,776 B | yes |

Evidence: [layer-count sweep at detail 1](physical-qualification-073-layer-sweep-detail1/README.md).

## Post-layer-sweep recovery qualification

The 1×1 baseline completed 20 × 120-frame repeats after the 40-block layer-count sweep.

| p95 range | Heap integrity | Before/after GRAM | 24 fps |
| ---: | :---: | --- | :---: |
| 38.503–38.505 ms | pass | `039d08e5` / `039d08e5` (match) | PASS |

Evidence: [post-layer-sweep 1×1 recovery with 2,400 samples](physical-qualification-074-layer-sweep-lowwork-recovery/README.md).

## One-hour 3×1 detail-1 qualification

The three-layer, detail-1 product-blend tuple remained live for 60 minutes, followed by 5 × 120-frame repeats.

| Live preview | Repeats | p95 range | Approx. fps | Heap integrity | Frame hash | GRAM pair | 16 fps |
| ---: | ---: | ---: | ---: | :---: | --- | --- | :---: |
| 60 min | 5 × 120 | 59.473–59.473 ms | 16.81 | pass | `bf7fde51` | `5812dbe1` / `5812dbe1` (match) | PASS |

This is the first sustained hour-scale result for the highest measured detail-1 point inside the 16 fps floor; the margin is about 3.03 ms per frame. It remains below 18 fps and is an explicit detail-quality setting.
Evidence: [one-hour 3×1 detail-1 soak](physical-qualification-075-l3d1-1h-soak/README.md).

## Post-one-hour 3×1 recovery

| Repeats | p95 range | Heap integrity | Before/after GRAM | 24 fps |
| ---: | ---: | :---: | --- | :---: |
| 20 × 120 | 38.503–38.505 ms | pass | `039d08e5` / `039d08e5` (match) | PASS |

Evidence: [post-one-hour 1×1 recovery](physical-qualification-076-l3d1-1h-recovery/README.md).

## Blend modes at the 3×1 16 fps operating point

Each operator used five 120-frame repeats, with paired native GRAM captures.

| Blend | p95 (ms) | Approx. fps | 16 fps | Repeat-stable | GRAM |
| --- | ---: | ---: | :---: | :---: | --- |
| average-sum | 66.234 | 15.10 | MISS | yes | `28f82265` match |
| product interference | 59.473 | 16.81 | PASS | yes | `5812dbe1` match |
| absolute difference | 64.291 | 15.55 | MISS | yes | `6f545185` match |
| sign-gated | 59.473 | 16.81 | PASS | yes | `d472f96d` match |

Product and sign-gated are tied at 59.473 ms and pass 16 fps. Average-sum and absolute difference miss the floor at 66.234 and 64.291 ms. Their 6.76 and 4.82 ms penalties explain why operator choice matters near the qualified edge; all four captured appearances remain available.
Evidence: [four blend modes at 3×1 detail 1](physical-qualification-077-l3d1-blend-modes/README.md).

## Post-3×1 blend-sweep recovery

The 1×1 baseline completed 20 × 120-frame repeats after the four-operator comparison.

| p95 range | Heap integrity | Before/after GRAM | 24 fps |
| ---: | :---: | --- | :---: |
| 38.503–38.504 ms | pass | `039d08e5` / `039d08e5` (match) | PASS |

Evidence: [post-blend-sweep 1×1 recovery](physical-qualification-078-l3d1-blend-recovery/README.md).

## Animation cadence, phase and saturated modulation

Speed and phase change the animation state but do not change the field iteration count. Their timing stayed flat at both 4×2 and 2×2. Hue and scale were then checked at the compute-heavy 8×2 tuple to see whether palette/spatial controls remain flat under saturation.

| Control | Workload | Value | Repeats | Interval p95 range (ms) | Distinct repeat hashes |
| --- | --- | ---: | ---: | ---: | ---: |
| speed | 4×2 | 0 | 5 | 109.755–109.755 | 1 |
| speed | 4×2 | 2 | 5 | 109.755–109.755 | 1 |
| speed | 4×2 | 4 | 5 | 109.755–109.755 | 1 |
| speed | 4×2 | 6 | 5 | 109.755–109.755 | 1 |
| speed | 4×2 | 8 | 5 | 109.755–109.755 | 1 |
| phase | 2×2 | 0 | 3 | 69.136–69.136 | 1 |
| phase | 2×2 | 21845 | 3 | 69.136–69.136 | 1 |
| phase | 2×2 | 43690 | 3 | 69.136–69.136 | 1 |
| phase | 2×2 | 65535 | 3 | 69.136–69.136 | 1 |
| hue | 8×2 | 0 | 3 | 190.994–190.994 | 1 |
| hue | 8×2 | 127 | 3 | 190.994–190.994 | 1 |
| hue | 8×2 | 254 | 3 | 190.994–190.994 | 1 |
| scale_q8 | 8×2 | 64 | 3 | 190.993–190.994 | 1 |
| scale_q8 | 8×2 | 544 | 3 | 190.994–190.994 | 1 |
| scale_q8 | 8×2 | 1024 | 3 | 190.994–190.994 | 1 |

At 4×2 every speed from 0 through 8 remains at 109.755 ms p95; at 2×2 all four phase offsets remain at 69.136 ms. At 8×2, all tested hue values (0, 127, 254) and spatial scales (64, 544, 1024) remain at 190.994 ms. Each setting changes the rendered hash, while repeats for one setting remain deterministic.
Captures and raw samples: [speed](physical-qualification-047-speed-l4d2/README.md), [phase](physical-qualification-048-phase-l2d2/README.md), [8×2 hue](physical-qualification-049-hue-l8d2/README.md), [8×2 scale](physical-qualification-050-scale-l8d2/README.md).

## Minimum-load blend comparison

All four operators were repeated five times at 1×1 and each state received a native GRAM capture. Every operator passes 24 fps at this minimum workload; product and sign-gated remain the fastest, with distinct output hashes.

| Blend | Repeats | Interval p95 (ms) | 24 fps target | Frame hash |
| --- | ---: | ---: | :---: | --- |
| average-sum | 5 | 40.772 | PASS | 25b12809 |
| product interference | 5 | 38.504 | PASS | 6a0b5b99 |
| absolute difference | 5 | 40.122 | PASS | ca9c6d15 |
| sign-gated | 5 | 38.505 | PASS | b890f6b9 |

The repeated minimum-load result confirms a real tradeoff: average-sum and absolute-difference still meet 24 fps, but leave less frame-time margin for application overhead than product or sign-gated blending.
Evidence: [1×1 blends with four LCD GRAM captures](physical-qualification-051-blend-l1d1/README.md).

## Active external parameter modulation

The serial control path was exercised without stopping PFX during parameter writes. Each update received an active status after the write; final native LCD GRAM captures are explicit brief stop/render/readback points followed by PFX restart.

| Cohort | Live changes | Controls | Active after every update | Tick delta | SET RTT (ms) | Final tuple returned | Final GRAM FNV |
| --- | ---: | --- | :---: | ---: | ---: | :---: | --- |
| physical-qualification-053-live-controls | 18 | blend, detail, hue, layers, phase, scale_q8, speed | yes | 5–11 per 0.5 s | not measured | yes | `f860b1b5` |
| physical-qualification-055-live-load-controls | 4 | detail, layers | yes | 4–27 per 1 s | 41.34–314.99 | yes | `039d08e5` |
| physical-qualification-057-live-transition-repeat | 20 | detail, layers | yes | 4–27 per 1 s | 40.97–315.06 | yes | `9bdf1c5f` |
| physical-qualification-058-return-medium-live | 3 | detail, layers, speed | yes | 6–11 per 0.5 s | 51.96–315.01 | no | `f860b1b5` |
| physical-qualification-062-rapid-live-control | 46 | blend, detail, hue, layers, phase, scale_q8, speed | yes | 1–6 per 0.25 s | 51.93–387.03 | yes | `f860b1b5` |

Evidence: [physical-qualification-053-live-controls](physical-qualification-053-live-controls/README.md), with ordered acknowledgments, statuses, timing and GRAM evidence.
Evidence: [physical-qualification-055-live-load-controls](physical-qualification-055-live-load-controls/README.md), with ordered acknowledgments, statuses, timing and GRAM evidence.
Evidence: [physical-qualification-057-live-transition-repeat](physical-qualification-057-live-transition-repeat/README.md), with ordered acknowledgments, statuses, timing and GRAM evidence.
Evidence: [physical-qualification-058-return-medium-live](physical-qualification-058-return-medium-live/README.md), with ordered acknowledgments, statuses, timing and GRAM evidence.
Evidence: [physical-qualification-062-rapid-live-control](physical-qualification-062-rapid-live-control/README.md), with ordered acknowledgments, statuses, timing and GRAM evidence.

The longest measured `PFX SET` round trip was 387.026 ms when the preceding workload was 8×4. This host measurement includes UART/USB and scheduling overhead and cannot isolate the cause of a long tail.
In the 46-update live-control cohort, 36 of 38 updates preceded by 8×4 fell within 314.294–315.626 ms (median 314.987 ms); 2 blend updates formed a longer tail (373.790 ms on blend=3, 387.026 ms on blend=1). The capture does not isolate whether that tail came from render-phase alignment or host-side scheduling, so no parameter-specific compute penalty is inferred. Evidence: [physical-qualification-062-rapid-live-control](physical-qualification-062-rapid-live-control/README.md).

### PFX SET round-trip time by previous compute workload

| Prior layers×detail | Samples | SET RTT min/median/max (ms) | Renderer p95 (ms) | RTT median minus p95 (ms) |
| ---: | ---: | ---: | ---: | ---: |
| 1×1 | 5 | 40.972/41.426/41.566 | 38.504 | +2.922 |
| 1×4 | 5 | 66.432/66.475/66.574 | 63.658 | +2.817 |
| 8×1 | 5 | 113.541/113.936/114.047 | 111.042 | +2.894 |
| 8×4 | 5 | 314.872/315.037/315.061 | 312.222 | +2.815 |

Across these five repeated transition cycles, SET round-trip time tracks the preceding frame-service cost closely. The roughly 2.8–2.9 ms excess over isolated frame p95 is consistent with a fixed command/UART/USB and host scheduling cost in addition to waiting for render completion; the host measurement cannot isolate each component.
Evidence: [repeated live-transition cohort](physical-qualification-057-live-transition-repeat/README.md).

## Reproducibility and raw evidence

Every cohort directory contains the raw `serial-rx.bin`, `events.jsonl`, `results.csv`, `samples.csv`, `receipt.json`, `summary.json`, and native RGB565/PNG/JSON snapshots where applicable. The read-only reconnect identity/status record is in [preflight-com28-20261202-01](preflight-com28-20261202-01/receipt.json).

The original minimum-load comparisons and complete 1–8 layer × 1–4 detail matrix remain in [PFX physical qualification 001](PHYSICAL-QUALIFICATION-001.md).
