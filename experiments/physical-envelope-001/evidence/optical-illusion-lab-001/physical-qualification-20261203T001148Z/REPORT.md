# Optical-illusion physical qualification

- Status: **PASS** — 36 fixed-control cohorts, 3 repeats × 12 scenes.
- Firmware SHA-256: `28ff17597718c9ac78e65131a267cb833b7e272e56ef35d18a023bad5c5b524a`.
- Embedded source digest: `82df11d9753926accbb6796075e69ea8e7a1080e552bea4e008ec82488705b0e`.
- Target settings: 240 MHz CPU, 40 MHz ILI9341 write, 320x240 RGB565.
- Controls: mode `augment`, strength 220, hue 0, phase 64, speed 1, radial mode `reference`; 120 frames per cohort.
- Frame time includes rendering, byte swap, SPI command/transfer work, and DMA completion. Kernel time covers only the effect-row generation loop.
- The displayed rate is 100 / p95 frame-service milliseconds. It should be read as a conservative service-rate bound, not a statistically calculated FPS percentile.
- Raw RX SHA-256 verified: `89d86db6a0b717214ebfdb3f1fd87ac8369c35dbb0f1670139786b155b138579`. Raw bytes, TX/RX event log, CSV, and receipt are retained beside this report.

| Scene | Kernel p95 per cohort (ms, min–median–max) | Completed-frame p95 (ms, min–median–max) | Rate at frame p95 (fps, min–median–max) | Largest DMA block (bytes) | Heap |
|---|---:|---:|---:|---:|---|
| cafe_wall | 8.309–8.309–8.309 | 31.693–31.698–31.698 | 31.54–31.54–31.55 | 110580–110580 | PASS |
| zollner | 22.767–22.767–22.767 | 32.663–32.663–32.663 | 30.61–30.61–30.61 | 110580–110580 | PASS |
| poggendorff | 10.237–10.237–10.238 | 31.710–31.710–31.712 | 31.53–31.53–31.53 | 110580–110580 | PASS |
| moire_bitplanes | 5.059–5.062–5.067 | 31.468–31.472–31.473 | 31.77–31.77–31.77 | 110580–110580 | PASS |
| luminance_drift | 9.444–9.444–9.444 | 31.776–31.777–31.778 | 31.46–31.46–31.47 | 110580–110580 | PASS |
| radial_sequence | 35.891–35.892–35.892 | 40.875–40.876–40.876 | 24.46–24.46–24.46 | 110580–110580 | PASS |
| counterphase_moire | 14.893–14.893–14.894 | 32.133–32.133–32.133 | 31.12–31.12–31.12 | 110580–110580 | PASS |
| cafe_wall_shear | 15.418–15.418–15.419 | 32.139–32.143–32.149 | 31.10–31.11–31.11 | 110580–110580 | PASS |
| invert_mix | 26.672–26.672–26.673 | 32.908–32.908–32.908 | 30.38–30.38–30.38 | 110580–110580 | PASS |
| scintillating_grid | 9.865–9.865–9.865 | 31.809–31.809–31.809 | 31.43–31.43–31.43 | 110580–110580 | PASS |
| simultaneous_contrast | 14.538–14.538–14.539 | 32.142–32.142–32.144 | 31.11–31.11–31.11 | 110580–110580 | PASS |
| cornsweet_edge | 7.949–7.949–7.949 | 31.667–31.667–31.667 | 31.57–31.57–31.57 | 110580–110580 | PASS |

## Raw evidence

- `serial-rx.bin`: exact bytes received from COM28.
- `events.jsonl`: timestamped transmitted commands and received lines.
- `benchmarks.csv`: one raw BENCH row per cohort, with completion tick and digest.
- `receipt.json`: target controls, image and source provenance, cohort count, and RX hash.
- `analysis.json`: validated machine-readable summary.
