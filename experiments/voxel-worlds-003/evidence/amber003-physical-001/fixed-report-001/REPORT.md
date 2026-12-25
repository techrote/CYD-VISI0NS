# Amber003 equal-work results

Strict evidence replay PASS: **24 cohorts / 2,304 measured presents**, with exact native final-frame and state checks. Every pooled bar/group has two96-present repeats (192 samples).

Fixed N supplies identical sequential contexts to each implementation and ends at126 or504 App steps.

Reference is preserved `stormglass-v2m`; candidates are separately selectable exact cache, math and worker paths. All use native320×240, arena101376, preset0, palette1, seed0x414d4252, parameters(.5,.5), horizon auto, HUD/damage off, batch1/prepare1, window16, CPU240/LCD40 MHz, appO3/dependenciesO2. Only the worker alias supports parallel update; raster and compute requests are1 throughout.

## Complete cadence and tails

Each trial retains its own reference A/B/B/A group. Repeated reference captures are never pooled across different candidate trials.

| Candidate | Work | P50 ms ref→cand | P95 ms ref→cand | P99 ms ref→cand | Max ms ref→cand | P50 reduction | Average FPS ref→cand |
|---|---|---|---|---|---|---|---|
| Cache | N1 | 54.952→55.003 | 55.070→56.025 | 55.162→56.091 | 55.162→56.096 | -0.09% | 18.29→18.16 |
| Cache | N4 | 54.910→54.993 | 55.146→55.380 | 55.232→56.184 | 55.232→56.184 | -0.15% | 18.28→18.19 |
| Cache + math | N1 | 54.952→52.000 | 55.070→53.011 | 55.162→53.175 | 55.162→53.175 | +5.37% | 18.29→19.25 |
| Cache + math | N4 | 54.910→51.958 | 55.146→52.373 | 55.232→53.123 | 55.234→53.124 | +5.38% | 18.28→19.30 |
| Cache + math + worker | N1 | 54.953→43.884 | 55.070→44.108 | 55.161→44.146 | 55.162→44.146 | +20.14% | 18.29→22.97 |
| Cache + math + worker | N4 | 54.910→43.237 | 55.147→44.188 | 55.234→44.316 | 55.238→44.316 | +21.26% | 18.29→23.01 |

![Complete cadence](cadence.png)

Positive reduction means lower candidate P50; negative means the candidate is slower. Average FPS is total presents divided by summed complete intervals; peak and median FPS are retained separately in the CSVs.

## Repeat direction

| Candidate | Work | Repeat | P50 ms ref→cand | P50 reduction | P95 ms ref→cand | Max ms ref→cand |
|---|---|---|---|---|---|---|
| Cache | N1 | 0 | 54.952→55.003 | -0.09% | 55.070→56.025 | 55.162→56.096 |
| Cache | N1 | 1 | 54.952→55.002 | -0.09% | 55.070→56.025 | 55.162→56.091 |
| Cache | N4 | 0 | 54.910→54.993 | -0.15% | 55.147→55.380 | 55.232→56.184 |
| Cache | N4 | 1 | 54.910→54.993 | -0.15% | 55.146→55.380 | 55.232→56.184 |
| Cache + math | N1 | 0 | 54.952→52.000 | +5.37% | 55.070→53.011 | 55.162→53.175 |
| Cache + math | N1 | 1 | 54.952→52.000 | +5.37% | 55.070→53.012 | 55.162→53.175 |
| Cache + math | N4 | 0 | 54.910→51.958 | +5.38% | 55.147→52.373 | 55.232→53.123 |
| Cache + math | N4 | 1 | 54.910→51.958 | +5.38% | 55.146→52.374 | 55.234→53.124 |
| Cache + math + worker | N1 | 0 | 54.952→43.884 | +20.14% | 55.071→44.108 | 55.162→44.146 |
| Cache + math + worker | N1 | 1 | 54.953→43.884 | +20.14% | 55.070→44.108 | 55.161→44.146 |
| Cache + math + worker | N4 | 0 | 54.910→43.237 | +21.26% | 55.147→44.188 | 55.234→44.316 |
| Cache + math + worker | N4 | 1 | 54.910→43.237 | +21.26% | 55.152→44.188 | 55.238→44.316 |

Repeat0 compares A then B; repeat1 compares B then A. These are short repeated observations, not confidence intervals.

## Phases and resources

![Phase medians](phase-medians.png)

Update, raster, prepare, submission and wait observations can overlap. Their percentiles must not be added to predict complete cadence. Full P50/P95/P99/max phase observations are in `groups.csv` and `repeats.csv`. The full RGB565 payload is153,600 bytes; at40 MHz its ideal wire time is30.720 ms before command/setup costs.

| Candidate trial | Work | Arm | Supplied steps /192 presents | Minimum heap B | Minimum block B | Observed ≥12 FPS | Observed ≥28 FPS |
|---|---|---|---|---|---|---|---|
| Cache | N1 | candidate | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Cache | N4 | candidate | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Cache | N1 | reference | 192 | 127528 | 86004 | 192/192 | 0/192 |
| Cache | N4 | reference | 768 | 127528 | 86004 | 192/192 | 0/192 |
| Cache + math | N1 | candidate | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Cache + math | N4 | candidate | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Cache + math | N1 | reference | 192 | 127528 | 86004 | 192/192 | 0/192 |
| Cache + math | N4 | reference | 768 | 127528 | 86004 | 192/192 | 0/192 |
| Cache + math + worker | N1 | candidate | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Cache + math + worker | N4 | candidate | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Cache + math + worker | N1 | reference | 192 | 127528 | 86004 | 192/192 | 0/192 |
| Cache + math + worker | N4 | reference | 768 | 127528 | 86004 | 192/192 | 0/192 |

Per-repeat ending App frame/hash, loop/worker stack high-water bytes, minimum sampled heap/block, all phases and telemetry/external-command counts are retained in `repeats.csv`. These observations do not establish a long-run minimum or recover the true transient heap/stack minimum between samples.

## Negative findings and limits

2/6 candidate groups have slower pooled P50; 2/6 have worse pooled P95; 0/6 have mixed P50 repeat directions. Zero or negative improvements are preserved. Reference→cache includes the shared column-range refactoring; these comparisons do not isolate only cache work. Worker-versus-reference includes math changes as well as concurrency; worker compute0→1 remains a separate experiment.

Exact software endpoint equality and UART cadence do not measure LCD GRAM, panel scanout, tearing, optical refresh, owner motion acceptance, other presets/control extremes or sustained endurance. A faster update with unchanged complete cadence supplies fidelity headroom rather than a proven FPS gain. No resolution/detail/colour cut or clock increase is involved.

## Provenance

Source `d37ada07f373afb637caaf85b8f28df4fee2aa23`; firmware tree `501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`; app SHA256 `1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b` (803,856 bytes).

Inputs: [strict analysis](<../fixed-abba-001/analysis.json>), [results](<../fixed-abba-001/results.json>), [raw UART](<../fixed-abba-001/uart.jsonl>), [package manifest](<../installed-image-001/ota-app-only/manifest.json>).

The report manifest binds these inputs, installation/native receipts, reporter source and every output hash. This report was generated offline from closed captures; the reporter never opens a serial port.
