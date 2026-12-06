# Amber003 follow-up: isolated arithmetic and worker studies

Strict replay PASS: **48 cohorts / 4,608 timed intervals /48 exact cohort-final image/state pairs**. The24 pooled groups and12 comparisons preserve study, preset, N and actual compute. Presets0/1/2 are covered; other controls remain fixed.

| Study | Reference A | Candidate B | Actual compute A→B |
|---|---|---|---|
| Arithmetic | amber003-cache | amber003-math | 0→0 |
| Worker | amber003-worker | amber003-worker | 0→1 |

Each study/preset/N uses A/B/B/A,30 warmup and96 measured presents per cohort. Each arm pools two repeats (192 intervals), without sharing reference captures between studies or presets. All supplied contexts remain: N1/N4 end at126/504 App steps. The24 fresh native keys cover four aliases, all presets and both endpoints, with compute0/1 and cross-alias exact RGB565/state equality.

Settings: native320×240, arena101376, window16, CPU240/LCD40 MHz, appO3/dependenciesO2, seed0x414d4252, palette1, parameters(.5,.5), horizon auto, batch1/prepare1, raster1, cap0, HUD/damage off. Worker capability remains true at compute0; cache/math remain serial.

## Complete cadence and tails

| Study | Preset | N | Compute A→B | P50 ms A→B | P95 ms A→B | P99 ms A→B | Max ms A→B | P50 reduction | Average FPS A→B |
|---|---|---|---|---|---|---|---|---|---|
| Cache → math | 0 | 1 | 0→0 | 55.004→52.000 | 56.025→52.980 | 56.092→53.090 | 56.182→53.175 | +5.46% | 18.16→19.25 |
| Cache → math | 0 | 4 | 0→0 | 54.993→51.958 | 55.380→52.374 | 56.184→53.120 | 56.184→53.124 | +5.52% | 18.19→19.30 |
| Cache → math | 1 | 1 | 0→0 | 55.104→52.140 | 56.087→53.088 | 56.196→53.165 | 56.196→53.165 | +5.38% | 18.04→19.06 |
| Cache → math | 1 | 4 | 0→0 | 55.032→52.041 | 56.092→53.094 | 56.201→53.236 | 56.202→53.236 | +5.44% | 18.11→19.15 |
| Cache → math | 2 | 1 | 0→0 | 54.984→52.004 | 55.963→53.092 | 56.155→53.226 | 56.156→53.227 | +5.42% | 18.21→19.20 |
| Cache → math | 2 | 4 | 0→0 | 54.971→51.903 | 55.401→53.035 | 56.069→53.158 | 56.069→53.163 | +5.58% | 18.21→19.28 |
| Worker off → on | 0 | 1 | 0→1 | 52.000→43.926 | 52.980→44.105 | 53.090→44.146 | 53.175→44.155 | +15.53% | 19.25→22.96 |
| Worker off → on | 0 | 4 | 0→1 | 51.958→43.288 | 52.374→44.188 | 53.120→44.315 | 53.124→44.316 | +16.69% | 19.30→23.00 |
| Worker off → on | 1 | 1 | 0→1 | 52.136→43.982 | 53.088→44.117 | 53.164→44.172 | 53.165→44.180 | +15.64% | 19.06→22.87 |
| Worker off → on | 1 | 4 | 0→1 | 52.041→43.824 | 53.094→44.205 | 53.236→44.267 | 53.240→44.301 | +15.79% | 19.15→22.95 |
| Worker off → on | 2 | 1 | 0→1 | 52.004→43.966 | 53.092→44.133 | 53.226→44.217 | 53.226→44.220 | +15.46% | 19.20→22.90 |
| Worker off → on | 2 | 4 | 0→1 | 51.903→43.701 | 53.035→44.233 | 53.158→44.312 | 53.163→44.316 | +15.80% | 19.28→22.98 |

![Complete cadence](cadence.png)

Positive reduction means a lower candidate P50. Average FPS is total presents divided by summed intervals; median/peak FPS remain in CSV. These are firmware presentation intervals, not optical refresh.

## Both repeat directions

| Study | Preset | N | Repeat | Compute A→B | P50 ms A→B | P50 reduction | P95 ms A→B | P99 ms A→B | Max ms A→B |
|---|---|---|---|---|---|---|---|---|---|
| Cache → math | 0 | 1 | 0 | 0→0 | 55.005→52.000 | +5.46% | 56.026→52.980 | 56.182→53.090 | 56.182→53.090 |
| Cache → math | 0 | 1 | 1 | 0→0 | 55.004→52.000 | +5.46% | 56.025→53.011 | 56.092→53.175 | 56.092→53.175 |
| Cache → math | 0 | 4 | 0 | 0→0 | 54.993→51.958 | +5.52% | 55.380→52.376 | 56.184→53.120 | 56.184→53.120 |
| Cache → math | 0 | 4 | 1 | 0→0 | 54.992→51.958 | +5.52% | 55.382→52.374 | 56.184→53.124 | 56.184→53.124 |
| Cache → math | 1 | 1 | 0 | 0→0 | 55.104→52.136 | +5.39% | 56.091→53.088 | 56.196→53.165 | 56.196→53.165 |
| Cache → math | 1 | 1 | 1 | 0→0 | 55.104→52.140 | +5.38% | 56.084→53.089 | 56.196→53.165 | 56.196→53.165 |
| Cache → math | 1 | 4 | 0 | 0→0 | 55.033→52.038 | +5.44% | 56.092→53.094 | 56.202→53.236 | 56.202→53.236 |
| Cache → math | 1 | 4 | 1 | 0→0 | 55.031→52.041 | +5.43% | 56.098→53.094 | 56.201→53.236 | 56.201→53.236 |
| Cache → math | 2 | 1 | 0 | 0→0 | 54.984→52.004 | +5.42% | 55.973→53.092 | 56.156→53.226 | 56.156→53.226 |
| Cache → math | 2 | 1 | 1 | 0→0 | 54.984→52.003 | +5.42% | 55.963→53.092 | 56.155→53.227 | 56.155→53.227 |
| Cache → math | 2 | 4 | 0 | 0→0 | 54.970→51.903 | +5.58% | 55.401→53.038 | 56.069→53.158 | 56.069→53.158 |
| Cache → math | 2 | 4 | 1 | 0→0 | 54.971→51.903 | +5.58% | 55.401→53.035 | 56.069→53.163 | 56.069→53.163 |
| Worker off → on | 0 | 1 | 0 | 0→1 | 52.000→43.927 | +15.53% | 53.010→44.105 | 53.175→44.155 | 53.175→44.155 |
| Worker off → on | 0 | 1 | 1 | 0→1 | 52.000→43.884 | +15.61% | 52.980→44.108 | 53.090→44.146 | 53.090→44.146 |
| Worker off → on | 0 | 4 | 0 | 0→1 | 51.958→43.288 | +16.69% | 52.374→44.191 | 53.124→44.315 | 53.124→44.315 |
| Worker off → on | 0 | 4 | 1 | 0→1 | 51.958→43.236 | +16.79% | 52.376→44.188 | 53.120→44.316 | 53.120→44.316 |
| Worker off → on | 1 | 1 | 0 | 0→1 | 52.141→43.984 | +15.64% | 53.089→44.117 | 53.164→44.172 | 53.164→44.172 |
| Worker off → on | 1 | 1 | 1 | 0→1 | 52.132→43.978 | +15.64% | 53.088→44.130 | 53.165→44.180 | 53.165→44.180 |
| Worker off → on | 1 | 4 | 0 | 0→1 | 52.041→43.819 | +15.80% | 53.094→44.213 | 53.240→44.301 | 53.240→44.301 |
| Worker off → on | 1 | 4 | 1 | 0→1 | 52.038→43.824 | +15.78% | 53.094→44.205 | 53.236→44.267 | 53.236→44.267 |
| Worker off → on | 2 | 1 | 0 | 0→1 | 52.006→43.966 | +15.46% | 53.092→44.138 | 53.226→44.217 | 53.226→44.217 |
| Worker off → on | 2 | 1 | 1 | 0→1 | 52.004→43.979 | +15.43% | 53.092→44.133 | 53.226→44.220 | 53.226→44.220 |
| Worker off → on | 2 | 4 | 0 | 0→1 | 51.903→43.700 | +15.80% | 53.035→44.239 | 53.163→44.316 | 53.163→44.316 |
| Worker off → on | 2 | 4 | 1 | 0→1 | 51.897→43.701 | +15.79% | 53.038→44.233 | 53.158→44.312 | 53.158→44.312 |

Repeat0 compares A then B; repeat1 compares B then A. These short repeats are not confidence intervals. Per-cohort full phase/tail/FPS, final hashes and supplied steps remain in repeats.csv.

## Phases, work and resources

![Phase observations at N1](phase-medians-N1.png)

N1 is shown; both N1/N4 full phase P50/P95/P99/max remain in groups.csv and repeats.csv. Update, raster, prepare, submit and wait observations overlap and must not be added. Complete interval is measured separately. Native RGB565 sends153600 bytes, with ideal30.720 ms wire time at40 MHz before setup.

| Study | Preset | N | Arm | Compute | Steps /192 intervals | Minimum heap B | Minimum block B | ≥12 FPS | ≥28 FPS |
|---|---|---|---|---|---|---|---|---|---|
| Cache → math | 0 | 1 | candidate | 0 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 0 | 4 | candidate | 0 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 1 | 1 | candidate | 0 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 1 | 4 | candidate | 0 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 2 | 1 | candidate | 0 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 2 | 4 | candidate | 0 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 0 | 1 | reference | 0 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 0 | 4 | reference | 0 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 1 | 1 | reference | 0 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 1 | 4 | reference | 0 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 2 | 1 | reference | 0 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Cache → math | 2 | 4 | reference | 0 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 0 | 1 | candidate | 1 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 0 | 4 | candidate | 1 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 1 | 1 | candidate | 1 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 1 | 4 | candidate | 1 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 2 | 1 | candidate | 1 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 2 | 4 | candidate | 1 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 0 | 1 | reference | 0 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 0 | 4 | reference | 0 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 1 | 1 | reference | 0 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 1 | 4 | reference | 0 | 768 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 2 | 1 | reference | 0 | 192 | 127276 | 86004 | 192/192 | 0/192 |
| Worker off → on | 2 | 4 | reference | 0 | 768 | 127276 | 86004 | 192/192 | 0/192 |

Ending loop/worker stack watermarks, heap/block minima, telemetry drops and external commands remain per cohort in repeats.csv. Watermarks are cumulative observations, not per-call consumption. Fixed work does not measure ordinary scheduler drops/clamps.

Observed Cache → math complete-P50 reduction: **5.38–5.58%** across all presets/N.
Observed Worker off → on complete-P50 reduction: **15.46–16.69%** across all presets/N.

## Relation to the preceding reports

The initial fixed report compares preserved current M against cache, math and worker at preset0, with compute1 requested throughout. This follow-up uses cache as the arithmetic baseline and the identical worker implementation for compute0→1. It separates contributions which that combined comparison could not isolate. Reference groups are never pooled and percentages are not multiplied.

- Initial M → math, preset0, original independent N1/N4 groups: 5.37/5.38% lower P50.
- Initial M → combined math/worker, preset0, original independent N1/N4 groups: 20.14/21.26% lower P50.

The initial ordinary report has different actual work/endpoints: reference407, cache410, math386/387, worker324. Its average FPS is ordinary cadence, not equal fixed-N cost. Prior reports keep their own source/raw/native bindings and cache-only negative findings.

- [Initial fixed report](<../../amber003-physical-001/fixed-report-001/REPORT.md>); manifest SHA256 b5654cf78c06fbf778b50d9b604bfdff29e73ab6be803e86b8b6d050a418bdad.
- [Initial trace report](<../../amber003-physical-001/trace-report-001/REPORT.md>); manifest SHA256 dc3b94724e0b4144b0b2a49301289bb0f124a6479f333596ee5db69677eab8f0.

## Negative findings and limits

0/12 groups have slower pooled P50; 0/12 have worse pooled P95; 0/12 have mixed repeat directions. 0/4608 intervals reach24 FPS. Ties/losses remain visible; the initial cache loss is not rewritten by using cache as a baseline here.

No colour, geometry, camera, resolution or clock cut is used. These finite endpoints do not establish ordinary all-preset cadence, other control extremes, LCD GRAM, optical scanout/tearing, owner motion acceptance or long endurance. No async renderer or extra image buffer is involved.

## Exact provenance

Source d37ada07f373afb637caaf85b8f28df4fee2aa23; tree 501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48; app SHA256 1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b (803,856 bytes).

[Strict analysis](<../fixed-abba-001/analysis.json>), [results](<../fixed-abba-001/results.json>), [raw UART](<../fixed-abba-001/uart.jsonl>), [package manifest](<../../amber003-physical-001/installed-image-001/ota-app-only/manifest.json>).

The final manifest binds current inputs, install/native proofs, initial report proofs, reporter sources and every output. This reporting step is offline and opens no port.
