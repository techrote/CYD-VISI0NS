# Exact voxel update batching: completed physical qualification

**PASS: 72 complete ABBA cohorts / 6,912 measured presents.** Equal-work N=4
median intervals improve by **31.56% Lantern, 53.00% Amber and 38.65%
interleaved Breakwater**, retaining every supplied simulation context and
matching exact final native software images/state. Fixed N=1 has no meaningful
median gain. Ordinary traces improve complete intervals and remove the measured
dropped/clamped simulation time in the batched cases; their different camera
endpoints are documented below.

All **3,456 batch-on samples meet the 12 FPS bound** (≤83,333 µs). None of the
6,912 samples meets the 28 FPS stretch (≤35,714 µs). Valid unbatched Amber
failures remain in the evidence. These are firmware update/render/submit/
transfer intervals, not LCD scanout or optical FPS measurements.

## Exact image and admission

| Item | Recorded value |
|---|---|
| Source commit | `6802b11316588576eb86d6a4c81a35572256b740` |
| Firmware tree SHA-256 | `141fe681bd9f6e523c5728072998ceb5fb9de5349d63db30d355851fdf41145b` |
| Application SHA-256 | `ee50fd49109900ae4a37311a1b57811aaf4f702e4519f55538edd73f2ed5845d` |
| Manifest SHA-256 | `5150bcafbe7b94a5d9937885d0e1dee26df86a036ceec97f0a962c5fe01a5549` |
| Source state | Clean; complete native tree markers match package inputs |
| BIN / OTA slot / BIN headroom | 791,568 / 1,572,864 / 781,296 B |
| Linked flash / static RAM | 791,197 / 42,876 B; link totals, not free runtime heap |
| Build | `cyd-serial-ota-stormglass-lmn`; application O3, dependencies O2 |
| Platform | espressif32 7.1.3; Arduino-ESP32 4.20017.260907+sha.dcc1105b; IDF v4.4.7 |
| Compiler | Xtensa ESP32 GCC 8.4.0+2021r2-patch5 |
| Mission CYD | ESP32-2432S028R / ILI9341, COM28, MAC `b8:bb:11:82:b2:24`; no PSRAM |
| Operating settings | CPU 240 MHz; LCD/flash 40 MHz; native 320×240 RGB565; rotation 5 |
| Running / selected slot | `0x10000` / `0x10000`, VALID (`image_state=2`, `state_result=0`) |
| Retained install / first-frame self-test | PASS; qualification rejection false |
| Compiled defaults | `batch_updates=false`, `bench_steps=1`; live controls select measured modes |

The immutable [app package](installed-image-001/ota-app-only/manifest.json),
[target build](target-build-001.log), [retained install](install-candidate-001/receipt.json)
and [source freeze](source-freeze-001.json) identify this experiment. The build
manifest retains its original HOLD/build-only status; this report carries the
separate physical outcome. UART exposes no live whole-app SHA query. Binary
binding uses the verified package and retained installation; live queries bind
mission MAC, full source/tree and the normal selected VALID slot.

## Comparison contract

| Profile | Work and ordering | Completed evidence |
|---|---|---|
| Fixed | Three scenes × N=1/2/3/4 × batch off/on/on/off | 48 cohorts / 4,608 measured presents |
| Ordinary trace | Three scenes × cap 0/30 × batch off/on/on/off | 24 cohorts / 2,304 measured presents |

Each cohort has 30 warmup **presents**, then 96 measured presents. Tables pool
two proper repeats per mode: 192 samples per point. All cases use preset 0,
palettes 2/1/2 (Tidal/Ember/Tidal), parameters (.5,.5), automatic horizon,
16-row window transport, preparation on, raster/update workers enabled and
HUD/damage off. Requested compute mode is common; Amber's baseline specimen
remains serial and its capability metadata reports that fact. Batching changes
no scene detail, resolution, palette, clock or transmitted display area.

Fixed mode supplies exactly N contexts before each present. Trace mode runs
the actual ordinary accumulator, four-step cap, elapsed clamp and excess-step
dropping; its saved `bench_steps=1` setting is ignored. Header UART and the
warmup/collection barrier are excluded while preserving the last warmup work
and accumulator remainder. No command or result dump enters the measured
window. Software hashing and UART dumping follow collection; the display can
remain on its final frame during that untimed dump.

## Fixed work: complete intervals

![Native final-frame references for the three worlds at 126/252/378/504 steps](fixed-oracles-001/fixed-contact-sheet.png)

These are unscaled native 320×240 software references, with labels outside
the image pixels. Every fixed cohort's final software hash matches its named
reference. This sheet is not an LCD GRAM capture or photograph.

![Fixed simulation work and complete intervals](fixed-abba-001/interval-by-steps.png)

Times below are milliseconds. P50/P95/P99 use nearest rank; max retains the
slowest actual sample. Reduction is `100*(1−on_P50/off_P50)`.

| Scene | N | P50 off / on | P95 off / on | P99 off / on | Max off / on | P50 reduction |
|---|---:|---:|---:|---:|---:|---:|
| Lantern Gorge | 1 | 39.999 / 39.999 | 40.073 / 40.075 | 40.107 / 40.111 | 40.107 / 40.112 | 0.00% |
| Lantern Gorge | 2 | 45.956 / 40.002 | 46.209 / 40.100 | 47.135 / 40.143 | 47.135 / 40.144 | 12.96% |
| Lantern Gorge | 3 | 52.174 / 40.002 | 53.166 / 40.111 | 53.375 / 40.161 | 53.375 / 40.161 | 23.33% |
| Lantern Gorge | 4 | 58.449 / 40.001 | 59.292 / 40.163 | 59.465 / 40.202 | 59.465 / 40.202 | 31.56% |
| Amber Shear | 1 | 55.005 / 55.004 | 56.000 / 56.017 | 56.108 / 56.082 | 56.108 / 56.082 | 0.00% |
| Amber Shear | 2 | 75.823 / 54.992 | 76.178 / 55.138 | 77.049 / 55.172 | 77.049 / 55.172 | 27.47% |
| Amber Shear | 3 | 96.252 / 54.993 | 97.793 / 55.241 | 98.756 / 56.046 | 98.757 / 56.046 | 42.87% |
| Amber Shear | 4 | 116.989 / 54.985 | 118.717 / 55.238 | 119.945 / 55.916 | 119.946 / 55.918 | 53.00% |
| Breakwater interleaved | 1 | 42.964 / 42.963 | 44.772 / 44.961 | 45.078 / 45.080 | 45.078 / 45.080 | 0.00% |
| Breakwater interleaved | 2 | 51.764 / 42.918 | 54.791 / 44.082 | 55.168 / 44.770 | 55.170 / 44.780 | 17.09% |
| Breakwater interleaved | 3 | 60.647 / 42.839 | 64.447 / 44.187 | 65.627 / 45.119 | 65.627 / 45.124 | 29.36% |
| Breakwater interleaved | 4 | 69.739 / 42.786 | 75.415 / 44.270 | 76.787 / 45.174 | 76.788 / 45.174 | 38.65% |

N=2/3/4 improve P95/P99/max in every scene. Preserve the N=1 control:
median changes are 0/−1/−1 µs. Lantern P95/P99/max are 2/4/5 µs longer with
batching; Amber P95 is 17 µs longer; Breakwater P95/P99/max are 189/2/2 µs
longer. These small N=1 differences do not establish a useful speedup.

| Scene | N | Median FPS off / on | Average FPS off / on | Peak sample FPS off / on |
|---|---:|---:|---:|---:|
| Lantern Gorge | 1 | 25.001 / 25.001 | 25.003 / 25.003 | 25.070 / 25.070 |
| Lantern Gorge | 2 | 21.760 / 24.999 | 21.862 / 24.997 | 22.587 / 25.094 |
| Lantern Gorge | 3 | 19.167 / 24.999 | 19.156 / 24.998 | 19.636 / 25.121 |
| Lantern Gorge | 4 | 17.109 / 24.999 | 17.107 / 24.999 | 17.531 / 25.136 |
| Amber Shear | 1 | 18.180 / 18.180 | 18.154 / 18.178 | 18.483 / 18.551 |
| Amber Shear | 2 | 13.189 / 18.184 | 13.230 / 18.197 | 13.374 / 18.543 |
| Amber Shear | 3 | 10.389 / 18.184 | 10.373 / 18.196 | 10.570 / 18.562 |
| Amber Shear | 4 | 8.548 / 18.187 | 8.541 / 18.194 | 8.736 / 18.549 |
| Breakwater interleaved | 1 | 23.275 / 23.276 | 23.239 / 23.228 | 23.883 / 24.305 |
| Breakwater interleaved | 2 | 19.318 / 23.300 | 19.214 / 23.354 | 19.796 / 23.915 |
| Breakwater interleaved | 3 | 16.489 / 23.343 | 16.416 / 23.379 | 17.027 / 23.941 |
| Breakwater interleaved | 4 | 14.339 / 23.372 | 14.236 / 23.339 | 14.947 / 23.955 |

Median FPS is the reciprocal of interval P50; average FPS is sample count
divided by total measured interval time; peak FPS is the reciprocal of the
shortest sample, not a sustained rate. All are firmware presentation rates.
Fixed off/on modes preserve 11,520 measured simulation contexts. All 48 finals
match exact native references at 126/252/378/504 App steps. Unbatched Amber N=3
and N=4 each retain 192 misses of the 12 FPS bound: 384 valid negative samples.
Fixed totals are 4,224/4,608 passing, including all 2,304 batch-on samples.
No fixed sample meets 28 FPS.

## Ordinary trace: actual scheduler behavior

![Ordinary playback throughput with batching](trace-abba-001/ordinary-throughput.png)

These traces use the normal accumulator and timing path. The same number of
presents takes different elapsed time and reaches different camera states.
The interval comparison therefore includes different actual step counts and
viewpoint distributions. It complements the equal-work experiment; each final
has its own exact native oracle. Cap 30 is an upper limit, not an achieved rate.


| Scene | Cap | P50 off / on | P95 off / on | P99 off / on | Max off / on | P50 reduction |
|---|---:|---:|---:|---:|---:|---:|
| Lantern Gorge | 0 | 52.230 / 40.000 | 59.208 / 40.102 | 59.383 / 40.145 | 59.383 / 40.145 | 23.42% |
| Lantern Gorge | 30 | 52.230 / 40.000 | 59.171 / 40.102 | 59.392 / 40.145 | 59.393 / 40.145 | 23.42% |
| Amber Shear | 0 | 116.988 / 54.971 | 118.960 / 55.204 | 119.190 / 55.981 | 119.190 / 55.981 | 53.01% |
| Amber Shear | 30 | 116.990 / 54.971 | 118.959 / 55.204 | 119.190 / 55.981 | 119.190 / 55.981 | 53.01% |
| Breakwater interleaved | 0 | 69.415 / 42.815 | 75.470 / 44.175 | 76.279 / 44.922 | 76.279 / 44.922 | 38.32% |
| Breakwater interleaved | 30 | 69.391 / 42.808 | 75.469 / 44.166 | 76.279 / 44.932 | 76.280 / 44.932 | 38.31% |

| Scene | Cap | Median FPS off / on | Average FPS off / on | Peak sample FPS off / on |
|---|---:|---:|---:|---:|
| Lantern Gorge | 0 | 19.146 / 25.000 | 18.738 / 25.003 | 19.654 / 25.626 |
| Lantern Gorge | 30 | 19.146 / 25.000 | 18.738 / 25.003 | 19.653 / 25.626 |
| Amber Shear | 0 | 8.548 / 18.191 | 8.548 / 18.218 | 8.738 / 18.571 |
| Amber Shear | 30 | 8.548 / 18.191 | 8.548 / 18.218 | 8.738 / 18.571 |
| Breakwater interleaved | 0 | 14.406 / 23.356 | 14.249 / 23.398 | 14.951 / 23.918 |
| Breakwater interleaved | 30 | 14.411 / 23.360 | 14.253 / 23.398 | 14.951 / 23.913 |

The following are **per 96-present cohort** values. Both repeats of every
listed case have the same counts/endpoints below; pooled interval tables above
still retain all 192 timing samples. Warmup counts are simulation steps in 30
warmup presents. Final App step equals warmup plus measured steps.

| Scene | Cap | Warmup steps off / on | Measured steps off / on | Final App step off / on | Measured dropped steps off / on | Measured clamped µs off / on |
|---|---:|---:|---:|---:|---:|---:|
| Lantern Gorge | 0 | 89 / 69 | 307 / 230 | 396 / 299 | 0 / 0 | 0 / 0 |
| Lantern Gorge | 30 | 89 / 69 | 307 / 230 | 396 / 299 | 0 / 0 | 0 / 0 |
| Amber Shear | 0 | 114 / 94 | 384 / 316 | 498 / 410 | 192 / 0 | 1,631,297 / 0 |
| Amber Shear | 30 | 114 / 94 | 384 / 316 | 498 / 410 | 192 / 0 | 1,631,297 / 0 |
| Breakwater interleaved | 0 | 112 / 74 | 384 / 246 | 496 / 320 | 20 / 0 | 0 / 0 |
| Breakwater interleaved | 30 | 112 / 74 | 384 / 246 | 496 / 320 | 20 / 0 | 0 / 0 |

Every unbatched Amber cohort discards 192 simulation steps and clamps
1,631,297 µs during its measured window. Every unbatched Breakwater cohort
discards 20 steps. Batched cohorts report zero measured drops and zero clamped
time; Lantern reports zero in both modes. This is simulation-time accounting,
not a count of corrupted or lost LCD frames.

The trace retains 7,468 measured contexts: 4,300 off and 3,168 on. For each
cohort, `app_step_end − app_step_collect_begin == sum(sample.steps)`; all 24
actual ending states/images match the six dynamically generated native keys.
Camera endpoint pairs are Lantern 396/299, Amber 498/410 and Breakwater 496/320.
Shorter on-mode windows need fewer steps over the same number of presents;
the off-mode Amber/Breakwater counters additionally record lost simulation time.
Do not compare their final screenshots as if they were the same animation phase.

All 1,152 batch-on trace samples meet the 12 FPS bound. Unbatched Amber supplies
384 valid misses across both caps/repeats; trace totals are 1,920/2,304 passing.
No trace sample meets 28 FPS. Every trace P95/P99/max improves with batching.

## Phase and memory budgets

The equal-work N=4 phase P50 values below are milliseconds. Update includes
simulation/projection; raster includes worker joins. Prepare, raster and DMA
observations overlap. Their medians cannot be summed into a complete interval.

| Scene | Update off / on | Raster off / on | Prepare off / on | Presentation off / on |
|---|---:|---:|---:|---:|
| Lantern Gorge | 24.510 / 6.180 | 7.308 / 7.331 | 2.647 / 2.637 | 32.617 / 32.609 |
| Amber Shear | 82.803 / 20.765 | 6.370 / 6.437 | 2.706 / 2.713 | 32.720 / 32.710 |
| Breakwater interleaved | 36.064 / 9.073 | 4.969 / 5.005 | 2.612 / 2.612 | 32.299 / 32.318 |

Across both matrices, the slowest batched sample is 56.082 ms. All 3,456 batched samples pass the 12 FPS bound. Overall 6,144/6,912 samples pass; all 768 misses are retained unbatched Amber cases. No sample reaches the 28 FPS stretch.

A native RGB565 frame is 153,600 payload bytes. The payload-only floor at
40 MHz is 30.720 ms before command/driver/completion costs. These tests retain
76,800 generated and transmitted pixels, 15 submissions and zero skipped tiles
per measured present. Batching improves the repeated projection work before
presentation; it adds no display bandwidth. CPU busy ticks include waiting
behavior and do not establish spare core capacity. Pipeline service-gap timers
also do not cover all update/input/optical latency.

| Resource | Observation and scope |
|---|---|
| Linked static RAM | 42,876 B |
| Benchmark sample array | 11,776 B, already included in linked static RAM |
| Scene arena | 101,376 B, separate runtime allocation |
| Two 16-row RGB565 strips | 20,480 B, separate runtime DMA allocations |
| Minimum timed free internal heap | 127,496 B across both matrices; Amber trace groups have 127,524 B |
| Minimum timed largest free block | 86,004 B |
| Recorded lifetime heap minimum | 121,884 B; includes work outside timed windows |
| Minimum observed loop / worker stack high-water | 4,028 / 3,500 B remaining; cumulative observations |

Static, heap, largest-block and stack figures have different scopes and must
not be added as a complete chip-memory accounting. Stable sampled values do
not prove multi-hour fragmentation/endurance. A second 76,800-byte indexed
cache needs fresh capability-compatible admission and extra task/snapshot
accounting; the native async prototype's contiguous 178,176-byte contract is
also larger than the existing 144 KiB Scene arena ceiling.

## Evidence gates and adoption boundary

| Gate | Outcome / evidence |
|---|---|
| Complete image, source tree and installation | PASS; package/build/install above; first-frame self-test and normal VALID slot |
| Fixed raw/order/configuration/steps/native finals | PASS; 48 cohorts / 4,608 samples / 48 final hashes |
| Trace raw/order/configuration/steps/native finals | PASS; 24 cohorts / 2,304 samples / 24 actual-final-step hashes |
| Native reconstruction | PASS; 12 fixed and six trace keys, compute0/1 parity, raw RGB565 and PNG checks |
| Independent review | Fresh strict replays plus independent arithmetic; original captures unchanged |
| Source-commit CI | [Both workflows PASS](ci-source-6802.json): Foundation qualification and Documentation/FX atlas; software scope only |
| Final focused native checks | [12/12 PASS](NATIVE-VALIDATION-003.md); overbroad local invocation and legacy window-marker rejection preserved separately |
| Readiness and bounded telemetry | Source/model checks and shared capacity proof; complete end/status reservation |
| New owner motion, LCD GRAM and optical cadence | Outside these timing matrices |
| Multi-hour endurance, physical touch latency and power cycles | Outside these short matrices |

The [fixed manifest](fixed-oracles-001/manifest.json) binds exact 126/252/378/504
step references. The [trace manifest](trace-oracles-001/manifest.json) binds its
six actual endpoints to the closed capture's results/UART hashes. Every timed
final matches its native frame and state hash. This does not inspect LCD GRAM
or establish equality of every intermediate physical panel frame. Existing
host/source models separately verify the exact context/update sequence.

The [batch candidate and protocol](../../prototype-voxel-update-batch-002/README.md),
[original independent review](../../prototype-voxel-update-batch-002-review/README.md),
[post-apply addendum](../../prototype-voxel-update-batch-002-review/POST-APPLY-ADDENDUM.md)
and [permanent actual-source regression](../../../../tests/batch_trace/README.md)
retain correctness, clock, lifecycle and telemetry boundaries. The full OTA
identity is included in capacity accounting. Worst-case status is 1,469 bytes
against a 1,535-byte rejection cutoff; trace finish plus status is 3,289 bytes
against at least 3,401 reserved bytes. No intermediate framebuffer, per-frame
heap allocation or quality-reducing variant is introduced by batching.

Use explicit `batch 1` for continued audition of these measured voxel scenes,
with `prepare 1`, native rows16 and the documented controls. The measured
benefit is repeated-projection elimination, with no meaningful N=1 gain.
Compiled batching remains off and the live off mode stays available for
comparison. Qualify other scenes/presets, long transitions, sustained motion
and owner acceptance before a broader default change.

The next candidates have separate prerequisites:

| Candidate | Current evidence | Next physical gate |
|---|---|---|
| [Amber003 caches/math/worker](../../prototype-amber-kernel-003/README.md) | Exact host output/state and Xtensa object/ABI compilation | Complete image, truthful per-variant worker metadata, admission, native/self-test/VALID gates and matched complete-frame tails |
| [Double indexed snapshots](../../prototype-voxel-double-index-001/README.md) | Host producer/front ownership and sequential/batched strategies with explicit latency | Classic ESP32 backend, split/gated storage admission, core/raster contention, unique presented-frame and service-gap timing |

These prototype results do not contribute to this image's performance numbers.
The [headroom review](../../research/next-voxel-headroom-001/README.md) keeps
implementation/oracle findings and the next comparison plan independent.

## Continuing ordinary-playback liveness

Two later read-only [status001](selected-runtime-001/results.json) and
[status002](selected-runtime-002/results.json) receipts are 965.842216 seconds
apart (07:35:09.450969→07:51:15.293185 UTC). Interleaved Breakwater p0,
palette2, window16, batch1/prepare1, cap30, HUD off advances from App step
29,922→87,873. Source/tree, selected/running VALID slot and controls match.
Free heap127,500 B, lifetime minimum121,884 B, largest block86,004 B and
loop/worker stack high-water4,028/3,500 B remain unchanged. Cumulative
drop/clamp counters remain2,510 /16,840,169 µs from earlier activity, with
zero increase between these two snapshots; input and telemetry drops stay0.
Both queries close COM28 without a reset or configuration command. This is
sparse liveness/resource evidence over about16 minutes, not a measured
presentation-rate, uninterrupted-frame or multi-hour endurance claim.

## Reproduction and retained raw evidence

See the [operator guide](README.md), [operator notes](OPERATOR-NOTES.md),
[capture tool](capture.py), [strict analyzer](analyze.py),
[native oracle generator](generate_oracles.py) and [plot tool](plot_results.py).
Existing output files are preserved; use fresh output directories for replays.
The following commands operate offline on the completed captures:

```powershell
$batchRig = "experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001"
$batchPackage = "$batchRig/installed-image-001/ota-app-only"
$batchInstall = "$batchRig/install-candidate-001/receipt.json"
python "$batchRig/analyze.py" --capture "$batchRig/fixed-abba-001" --package $batchPackage --install-receipt $batchInstall --oracle-manifest "$batchRig/fixed-oracles-001/manifest.json" --output "$batchRig/fixed-analysis-NEW"
python "$batchRig/analyze.py" --capture "$batchRig/trace-abba-001" --package $batchPackage --install-receipt $batchInstall --oracle-manifest "$batchRig/trace-oracles-001/manifest.json" --output "$batchRig/trace-analysis-NEW"
python "$batchRig/plot_results.py"
```

The report and independent recalculations opened no port. Raw UART, complete
configured/post-end status, mode-bearing begins, every ordered sample and
software final hashes remain in the named captures. The analyzer requires
full raw temporal ABBA/all-command order and the correlated post-end quartet
before any subsequent TX; resets/noise, external commands, telemetry loss,
missing samples, source/VALID-slot changes and native divergence reject it.

## Independent audit and frozen input hashes

The independent [fixed review](../../research/next-voxel-headroom-001/FIXED-REVIEW-001.md)
and [trace arithmetic receipt](../../research/next-voxel-headroom-001/trace-independent-review-001.json)
reproduce the stored group statistics directly from the saved sample arrays.
Both fresh strict analyzer outputs exactly reproduce the retained analysis:
[fixed replay](../../research/next-voxel-headroom-001/fixed-analysis-replay-001/analysis.json)
and [trace replay](../../research/next-voxel-headroom-001/trace-analysis-replay-001/analysis.json).
The [fixed input receipt](../../research/next-voxel-headroom-001/fixed-review-inputs-001.json)
and [trace input receipt](../../research/next-voxel-headroom-001/trace-review-inputs-001.json)
record the replay commands and unchanged original bytes. Standalone offline
recalculations are retained as [fixed](../../research/next-voxel-headroom-001/recalculate_fixed.py)
and [trace](../../research/next-voxel-headroom-001/recalculate_trace.py) source.

SHA-256 values below identify the closed source, installation and measurement
inputs used by this report. Generated reports/plots are derived evidence; they
do not replace the original samples and UART order.

| Frozen input | SHA-256 |
|---|---|
| [source-freeze-001.json](source-freeze-001.json) | `2ad13a3fc65d1422f03640475c0b11f68946bead0194037893bb385bf3be32cc` |
| [installed-image-001/ota-app-only/manifest.json](installed-image-001/ota-app-only/manifest.json) | `5150bcafbe7b94a5d9937885d0e1dee26df86a036ceec97f0a962c5fe01a5549` |
| [installed-image-001/ota-app-only/firmware/firmware.bin](installed-image-001/ota-app-only/firmware/firmware.bin) | `ee50fd49109900ae4a37311a1b57811aaf4f702e4519f55538edd73f2ed5845d` |
| [install-candidate-001/receipt.json](install-candidate-001/receipt.json) | `b01e81d1f3b1c7e71abba2189c56c2d4c44470adbd185d29905d1d7cbbb73062` |
| [fixed-abba-001/results.json](fixed-abba-001/results.json) | `82f0aa83856c6ab0c4ebc8aea38bbcbc37deae033d444df8cdcc487ebd7463ce` |
| [fixed-abba-001/uart.jsonl](fixed-abba-001/uart.jsonl) | `7ae6e52eef6759e0d8d9711d385dbb6bbc41ebc6256492a770039a412d5a4af6` |
| [fixed-abba-001/analysis.json](fixed-abba-001/analysis.json) | `3ad921c59ea46425cdf1310d77a88e6872cb35d419baa16072548806534801db` |
| [fixed-oracles-001/manifest.json](fixed-oracles-001/manifest.json) | `0c7478d3c7f4db819e8058b8ba59b2959b86f1165fa894783354088f41a8abe2` |
| [trace-abba-001/results.json](trace-abba-001/results.json) | `a4d2c805c171b2c549ed2190d08a6ad6846331d88428ef6502f7e804d10f6b33` |
| [trace-abba-001/uart.jsonl](trace-abba-001/uart.jsonl) | `0f538b5ed6e75a25d3731f736be6bded3d0d55761fcd3d5393ec8fcbbc578c8f` |
| [trace-abba-001/analysis.json](trace-abba-001/analysis.json) | `c0ad4ad04a869fff268695f3678edcd7928782cd709cd15c82a22b158181955c` |
| [trace-oracles-001/manifest.json](trace-oracles-001/manifest.json) | `d9cc4927153025af5f48b8f00ffaacddf33d3031f8ae7294a7148d56802821b6` |
