# Amber003 fixed-work physical comparison: independent review

**PASS: 24 closed ABBA cohorts / 2,304 timed presents; all final software hashes match native.** Fresh strict analysis exactly reproduces the retained result, and independent arithmetic matches every grouped interval/FPS/step/memory statistic. Original samples, UART, analysis and CSV bytes are unchanged. No port was opened.

Cache-only is a negative result here. Math improves complete interval medians about 5.37%; worker about 20.14–21.26%. Every measured interval meets the 12 FPS floor; none reaches 28 FPS. This is fixed supplied work, not ordinary-playback or optical qualification. The active trace is outside this review.

## Equal-work intervals

Times are milliseconds, nearest-rank P50/P95/P99. Each point pools two 96-present cohorts. Positive reduction means lower interval; a negative value retains a regression.

| Candidate | N | P50 reference / candidate | P95 reference / candidate | P99 reference / candidate | Max reference / candidate | P50 reduction |
|---|---:|---:|---:|---:|---:|---:|
| amber003-cache | 1 | 54.952 / 55.003 | 55.070 / 56.025 | 55.162 / 56.091 | 55.162 / 56.096 | -0.093% |
| amber003-cache | 4 | 54.910 / 54.993 | 55.146 / 55.380 | 55.232 / 56.184 | 55.232 / 56.184 | -0.151% |
| amber003-math | 1 | 54.952 / 52.000 | 55.070 / 53.011 | 55.162 / 53.175 | 55.162 / 53.175 | 5.372% |
| amber003-math | 4 | 54.910 / 51.958 | 55.146 / 52.373 | 55.232 / 53.123 | 55.234 / 53.124 | 5.376% |
| amber003-worker | 1 | 54.953 / 43.884 | 55.070 / 44.108 | 55.161 / 44.146 | 55.162 / 44.146 | 20.143% |
| amber003-worker | 4 | 54.910 / 43.237 | 55.147 / 44.188 | 55.234 / 44.316 | 55.238 / 44.316 | 21.258% |

| Candidate | N | Median FPS reference / candidate | Average FPS reference / candidate | Peak sample FPS reference / candidate |
|---|---:|---:|---:|---:|
| amber003-cache | 1 | 18.198 / 18.181 | 18.289 / 18.158 | 18.569 / 18.547 |
| amber003-cache | 4 | 18.212 / 18.184 | 18.284 / 18.187 | 18.594 / 18.572 |
| amber003-math | 1 | 18.198 / 19.231 | 18.289 / 19.247 | 18.569 / 19.666 |
| amber003-math | 4 | 18.212 / 19.246 | 18.284 / 19.299 | 18.594 / 19.962 |
| amber003-worker | 1 | 18.197 / 22.787 | 18.289 / 22.967 | 18.569 / 23.691 |
| amber003-worker | 4 | 18.212 / 23.128 | 18.286 / 23.005 | 18.728 / 23.420 |

Average FPS is presents divided by summed intervals; peak is one fastest sample. Neither establishes a sustained floor. All 2,304 samples meet ≤83,333 µs; zero meet ≤35,714 µs. The controlled windows retain 5,760 supplied simulation contexts.

## Repeat directions and phase interpretation

All four interval statistics regress for cache-only in **both** paired repeats, at N=1 and N=4. Its P50 is only 50–83 µs slower, but P95 is 233–955 µs slower and maximum 929–952 µs slower. All four statistics improve for math and worker in both repeats.

| Candidate | N | First paired P50 reduction | Second paired P50 reduction |
|---|---:|---:|---:|
| amber003-cache | 1 | -0.092808% | -0.090988% |
| amber003-cache | 4 | -0.151156% | -0.151156% |
| amber003-math | 1 | 5.371961% | 5.371961% |
| amber003-math | 4 | 5.376070% | 5.376070% |
| amber003-worker | 1 | 20.141214% | 20.142667% |
| amber003-worker | 4 | 21.258423% | 21.258423% |

The following are phase P50 milliseconds. Raster, prepare, wait and presentation overlap; their medians must not be summed into occupancy or a complete interval.

| Candidate | N | Update reference / candidate | Raster reference / candidate | Prepare reference / candidate | Present reference / candidate |
|---|---:|---:|---:|---:|---:|
| amber003-cache | 1 | 20.864 / 21.718 | 6.255 / 4.443 | 2.687 / 2.693 | 32.452 / 31.988 |
| amber003-cache | 4 | 20.731 / 21.593 | 6.164 / 4.415 | 2.693 / 2.692 | 32.468 / 31.993 |
| amber003-math | 1 | 20.864 / 18.584 | 6.255 / 4.443 | 2.688 / 2.693 | 32.452 / 32.025 |
| amber003-math | 4 | 20.731 / 18.358 | 6.164 / 4.429 | 2.693 / 2.694 | 32.468 / 32.038 |
| amber003-worker | 1 | 20.864 / 10.169 | 6.255 / 4.444 | 2.687 / 2.690 | 32.452 / 32.039 |
| amber003-worker | 4 | 20.731 / 9.997 | 6.159 / 4.410 | 2.694 / 2.689 | 32.469 / 32.040 |

Cache-only reduces raster work and slightly improves presentation, while its projection path is slower; complete intervals and tails do not improve. Reference-to-cache includes the common column extraction/runtime variant refactor, so this does not isolate the row cache alone. Math/worker remain exact-output choices with identical maps, detail, palette and pixels. Worker improvement includes real synchronous column dispatch; it is not an instruction-count forecast.

## Resources, identity and scope

| Observation | Value / scope |
|---|---|
| Minimum timed internal free heap / largest block | 127,276 / 86,004 B |
| Recorded lifetime heap minimum | 121,444 B; includes untimed work |
| Minimum observed loop / worker stack high-water | 4,028 / 3,452 B remaining; cumulative observations |
| Maximum sampled pipeline service gap | 2,094 µs; does not include every update/input/optical gap |
| Scene arena / two 16-row RGB565 strips | 101,376 / 20,480 B; no additional pixel cache |

Common settings: native 320×240, CPU 240 MHz/LCD 40 MHz, O3 app/O2 dependencies, rows16/window, batch1/prepare1, raster/update worker requests on, preset0, palette1, parameters(.5,.5), automatic horizon, HUD/damage/cap off. Only the worker alias advertises parallel update. Thirty warmup presents precede each 96-present sample window. Fixed finals are 126 or 504 App steps; all eight native keys have compute0/1 parity and cross-alias equality.

Running/selected slot is 0x190000, VALID, with retained first-frame installation self-test PASS. BIN size is 803,856 B. Source `d37ada07f373afb637caaf85b8f28df4fee2aa23`, clean; tree `501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`; app SHA-256 `1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b`. The immutable build manifest remains build-only; physical acceptance is separate. UART has no live whole-app SHA query: binary binding uses the retained verified installation, while live records bind MAC/full source/tree/normal VALID slot.

No reset/noise, intervening timed command, incomplete quartet, telemetry loss, changed source/slot or native-final mismatch was accepted. Software finals do not inspect LCD GRAM or every intermediate physical frame. These short windows do not establish owner motion appeal, optical refresh, long endurance or admission of extra async storage.

## Evidence and replay

[Fresh strict output](fixed-review-001/strict-replay/analysis.json), [independent statistics and paired repeats](fixed-review-001/review.json), [strict console](fixed-review-001/strict-console.txt), [recalculator](recalculate.py), [raw capture](../../../evidence/amber003-physical-001/fixed-abba-001/results.json), [raw UART](../../../evidence/amber003-physical-001/fixed-abba-001/uart.jsonl), [native manifest](../../../evidence/amber003-physical-001/fixed-oracles-001/manifest.json), [package](../../../evidence/amber003-physical-001/installed-image-001/ota-app-only/manifest.json) and [install](../../../evidence/amber003-physical-001/install-candidate-001/receipt.json).

```powershell
python experiments/voxel-worlds-003/research/next-voxel-headroom-001/amber-physical-review-001/recalculate.py --capture experiments/voxel-worlds-003/evidence/amber003-physical-001/fixed-abba-001 --output experiments/voxel-worlds-003/research/next-voxel-headroom-001/amber-physical-review-001/fixed-review-NEW
```

Use a fresh output folder. All original input hashes are in the independent receipt. Preserve cache regressions; continue with math as the serial alternative and worker as the measured leading candidate, subject to ordinary trace, other presets/controls and motion/endurance checks.
