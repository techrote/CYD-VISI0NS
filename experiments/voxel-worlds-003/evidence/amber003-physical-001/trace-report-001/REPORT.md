# Amber003 ordinary playback results

Strict evidence replay PASS: **24 cohorts / 2,304 measured presents**, with exact native final-frame and state checks. Every pooled bar/group has two96-present repeats (192 samples).

Ordinary traces execute the real accumulator/cap/clamp/drop path. Implementations naturally perform different numbers of steps per present and may finish at different camera states; each actual endpoint has its own exact native oracle.

Reference is preserved `stormglass-v2m`; candidates are separately selectable exact cache, math and worker paths. All use native320×240, arena101376, preset0, palette1, seed0x414d4252, parameters(.5,.5), horizon auto, HUD/damage off, batch1/prepare1, window16, CPU240/LCD40 MHz, appO3/dependenciesO2. Only the worker alias supports parallel update; raster and compute requests are1 throughout.

## Complete cadence and tails

Each trial retains its own reference A/B/B/A group. Repeated reference captures are never pooled across different candidate trials.

| Candidate | Work | P50 ms ref→cand | P95 ms ref→cand | P99 ms ref→cand | Max ms ref→cand | P50 reduction | Average FPS ref→cand |
|---|---|---|---|---|---|---|---|
| Cache | cap0 | 54.138→54.981 | 55.120→55.204 | 55.325→55.884 | 55.325→55.884 | -1.56% | 18.37→18.22 |
| Cache | cap30 | 54.111→54.976 | 55.120→55.209 | 55.325→55.885 | 55.325→55.885 | -1.60% | 18.37→18.22 |
| Cache + math | cap0 | 54.138→51.879 | 55.120→52.213 | 55.325→52.887 | 55.325→52.887 | +4.17% | 18.37→19.37 |
| Cache + math | cap30 | 54.111→51.883 | 55.120→52.233 | 55.325→52.887 | 55.325→52.887 | +4.12% | 18.37→19.36 |
| Cache + math + worker | cap0 | 54.138→43.080 | 55.120→44.121 | 55.325→44.151 | 55.325→44.152 | +20.43% | 18.37→23.08 |
| Cache + math + worker | cap30 | 54.111→43.080 | 55.120→44.120 | 55.325→44.150 | 55.325→44.152 | +20.39% | 18.37→23.08 |

![Complete cadence](cadence.png)

Positive reduction means lower candidate P50; negative means the candidate is slower. Average FPS is total presents divided by summed complete intervals; peak and median FPS are retained separately in the CSVs.

## Repeat direction

| Candidate | Work | Repeat | P50 ms ref→cand | P50 reduction | P95 ms ref→cand | Max ms ref→cand |
|---|---|---|---|---|---|---|
| Cache | cap0 | 0 | 54.138→54.976 | -1.55% | 55.120→55.216 | 55.325→55.884 |
| Cache | cap0 | 1 | 54.137→54.983 | -1.56% | 55.120→55.204 | 55.325→55.884 |
| Cache | cap30 | 0 | 54.111→54.976 | -1.60% | 55.120→55.209 | 55.325→55.885 |
| Cache | cap30 | 1 | 54.111→54.975 | -1.60% | 55.120→55.220 | 55.325→55.885 |
| Cache + math | cap0 | 0 | 54.138→51.879 | +4.17% | 55.120→52.213 | 55.325→52.887 |
| Cache + math | cap0 | 1 | 54.137→51.879 | +4.17% | 55.120→52.216 | 55.325→52.887 |
| Cache + math | cap30 | 0 | 54.109→51.883 | +4.11% | 55.120→52.233 | 55.325→52.887 |
| Cache + math | cap30 | 1 | 54.111→51.883 | +4.12% | 55.120→52.233 | 55.325→52.887 |
| Cache + math + worker | cap0 | 0 | 54.138→43.080 | +20.43% | 55.120→44.121 | 55.325→44.151 |
| Cache + math + worker | cap0 | 1 | 54.138→43.080 | +20.43% | 55.120→44.121 | 55.325→44.152 |
| Cache + math + worker | cap30 | 0 | 54.109→43.080 | +20.38% | 55.120→44.120 | 55.325→44.152 |
| Cache + math + worker | cap30 | 1 | 54.111→43.080 | +20.39% | 55.120→44.121 | 55.325→44.150 |

Repeat0 compares A then B; repeat1 compares B then A. These are short repeated observations, not confidence intervals.

## Phases and resources

![Phase medians](phase-medians.png)

Update, raster, prepare, submission and wait observations can overlap. Their percentiles must not be added to predict complete cadence. Full P50/P95/P99/max phase observations are in `groups.csv` and `repeats.csv`. The full RGB565 payload is153,600 bytes; at40 MHz its ideal wire time is30.720 ms before command/setup costs.

| Candidate trial | Work | Arm | Supplied steps /192 presents | Minimum heap B | Minimum block B | Observed ≥12 FPS | Observed ≥28 FPS |
|---|---|---|---|---|---|---|---|
| Cache | cap0 | candidate | 632 | 127276 | 86004 | 192/192 | 0/192 |
| Cache | cap30 | candidate | 632 | 127276 | 86004 | 192/192 | 0/192 |
| Cache | cap0 | reference | 626 | 127528 | 86004 | 192/192 | 0/192 |
| Cache | cap30 | reference | 626 | 127528 | 86004 | 192/192 | 0/192 |
| Cache + math | cap0 | candidate | 594 | 127276 | 86004 | 192/192 | 0/192 |
| Cache + math | cap30 | candidate | 596 | 127276 | 86004 | 192/192 | 0/192 |
| Cache + math | cap0 | reference | 626 | 127528 | 86004 | 192/192 | 0/192 |
| Cache + math | cap30 | reference | 626 | 127528 | 86004 | 192/192 | 0/192 |
| Cache + math + worker | cap0 | candidate | 498 | 127276 | 86004 | 192/192 | 0/192 |
| Cache + math + worker | cap30 | candidate | 498 | 127276 | 86004 | 192/192 | 0/192 |
| Cache + math + worker | cap0 | reference | 626 | 127528 | 86004 | 192/192 | 0/192 |
| Cache + math + worker | cap30 | reference | 626 | 127528 | 86004 | 192/192 | 0/192 |

Per-repeat ending App frame/hash, loop/worker stack high-water bytes, minimum sampled heap/block, all phases and telemetry/external-command counts are retained in `repeats.csv`. These observations do not establish a long-run minimum or recover the true transient heap/stack minimum between samples.

## Ordinary simulation accounting

| Candidate trial | Work | Arm | Repeat | Warmup steps | Measured steps | Final App step | Dropped steps /96 | Clamped ms /96 |
|---|---|---|---|---|---|---|---|---|
| Cache | cap0 | reference | 0 | 94 | 313 | 407 | 0 | 0.000 |
| Cache | cap0 | candidate | 0 | 94 | 316 | 410 | 0 | 0.000 |
| Cache | cap0 | candidate | 1 | 94 | 316 | 410 | 0 | 0.000 |
| Cache | cap0 | reference | 1 | 94 | 313 | 407 | 0 | 0.000 |
| Cache | cap30 | reference | 0 | 94 | 313 | 407 | 0 | 0.000 |
| Cache | cap30 | candidate | 0 | 94 | 316 | 410 | 0 | 0.000 |
| Cache | cap30 | candidate | 1 | 94 | 316 | 410 | 0 | 0.000 |
| Cache | cap30 | reference | 1 | 94 | 313 | 407 | 0 | 0.000 |
| Cache + math | cap0 | reference | 0 | 94 | 313 | 407 | 0 | 0.000 |
| Cache + math | cap0 | candidate | 0 | 89 | 297 | 386 | 0 | 0.000 |
| Cache + math | cap0 | candidate | 1 | 89 | 297 | 386 | 0 | 0.000 |
| Cache + math | cap0 | reference | 1 | 94 | 313 | 407 | 0 | 0.000 |
| Cache + math | cap30 | reference | 0 | 94 | 313 | 407 | 0 | 0.000 |
| Cache + math | cap30 | candidate | 0 | 89 | 298 | 387 | 0 | 0.000 |
| Cache + math | cap30 | candidate | 1 | 89 | 298 | 387 | 0 | 0.000 |
| Cache + math | cap30 | reference | 1 | 94 | 313 | 407 | 0 | 0.000 |
| Cache + math + worker | cap0 | reference | 0 | 94 | 313 | 407 | 0 | 0.000 |
| Cache + math + worker | cap0 | candidate | 0 | 75 | 249 | 324 | 0 | 0.000 |
| Cache + math + worker | cap0 | candidate | 1 | 75 | 249 | 324 | 0 | 0.000 |
| Cache + math + worker | cap0 | reference | 1 | 94 | 313 | 407 | 0 | 0.000 |
| Cache + math + worker | cap30 | reference | 0 | 94 | 313 | 407 | 0 | 0.000 |
| Cache + math + worker | cap30 | candidate | 0 | 75 | 249 | 324 | 0 | 0.000 |
| Cache + math + worker | cap30 | candidate | 1 | 75 | 249 | 324 | 0 | 0.000 |
| Cache + math + worker | cap30 | reference | 1 | 94 | 313 | 407 | 0 | 0.000 |

Drops/clamps above cover the96 measured presents. Whole-trace counters, including warmup, remain separate CSV fields.

## Negative findings and limits

2/6 candidate groups have slower pooled P50; 2/6 have worse pooled P95; 0/6 have mixed P50 repeat directions. Zero or negative improvements are preserved. Reference→cache includes the shared column-range refactoring; these comparisons do not isolate only cache work. Worker-versus-reference includes math changes as well as concurrency; worker compute0→1 remains a separate experiment.

Exact software endpoint equality and UART cadence do not measure LCD GRAM, panel scanout, tearing, optical refresh, owner motion acceptance, other presets/control extremes or sustained endurance. A faster update with unchanged complete cadence supplies fidelity headroom rather than a proven FPS gain. No resolution/detail/colour cut or clock increase is involved.

## Provenance

Source `d37ada07f373afb637caaf85b8f28df4fee2aa23`; firmware tree `501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`; app SHA256 `1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b` (803,856 bytes).

Inputs: [strict analysis](<../trace-abba-001/analysis.json>), [results](<../trace-abba-001/results.json>), [raw UART](<../trace-abba-001/uart.jsonl>), [package manifest](<../installed-image-001/ota-app-only/manifest.json>).

The report manifest binds these inputs, installation/native receipts, reporter source and every output hash. This report was generated offline from closed captures; the reporter never opens a serial port.
