# Saltglass live horizon / high-camera physical comparison

Mission CYD `b8:bb:11:82:b2:24`; Saltglass O2 app `ffb3af56f7e594b4643d53b69488b45b03b1e3b43104cd4d36dca3abca7e9110`; firmware-input tree `463d618337ee76dae45b0cf6e92d451705076c8563bbebf2bc2d3e7d6e73eb1d`.
Six repeated 96-frame cohorts per row, preset 0, x=0.5, highest camera eye height 39,
stream16, parallel + compute enabled, 240 MHz CPU and 40 MHz LCD. Each configuration pools 576 frames.

| Live horizon | Median (µs) | p95 (µs) | Max (µs) | >28 misses | >20 floor misses | Raster median (µs) | Present median (µs) |
|---|---:|---:|---:|---:|---:|---:|---:|
| auto (default row 72) | 37,000 | 37,019 | 37,050 | 576/576 | 0/576 | 3,844 | 33,869 |
| 54 | 37,000 | 37,015 | 37,046 | 576/576 | 0/576 | 3,915 | 33,877 |
| 42 | 37,000 | 37,019 | 38,094 | 576/576 | 0/576 | 3,964 | 33,853 |
| 32 | 37,000 | 37,022 | 38,096 | 576/576 | 0/576 | 3,994 | 33,848 |

All 2,304 timed frames were complete native 320×240 submissions, with one fixed simulation step, zero external commands and zero telemetry-drop delta. Repeated software frame/state hashes were stable for each row.

The median remains approximately 37.000 ms for every row; the steeper horizon did not improve the complete-frame interval. Rows 42 and 32 show rare approximately 38.1 ms tail samples while retaining the same median. The 35,714 µs >28 FPS gate remains missed. Transfer remains the dominant cost. These are timing and software-hash results, not LCD panel pixel readback or visual acceptance.

## Reproduction and evidence

- Raw RX/TX and all per-frame samples: `../physical-framing-ab-001/horizon-high-eye-001/`.
- Analyzer: `../analyze_framing_sweep.py`.
- UART SHA-256: `1bb66b05ff2605d4c589741114c7b69f1310d10f54e7f54a758cf82020c769ae`.
- Capture script SHA-256: `5429c2e65d0ddb724afe98b5432a5bf254998ebc0d66fd2b425281ddd280279f`.
- Run from repository root: `python experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/analyze_framing_sweep.py`.
- Host visual samples (not physical images): `../native-framing-audition-003/`.
