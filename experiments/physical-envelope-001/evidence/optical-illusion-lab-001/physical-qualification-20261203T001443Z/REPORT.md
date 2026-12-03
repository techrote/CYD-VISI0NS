# Optical-illusion physical qualification

- Status: **PASS** — 18 fixed-control cohorts, 3 repeats × 6 scenes.
- Firmware SHA-256: `28ff17597718c9ac78e65131a267cb833b7e272e56ef35d18a023bad5c5b524a`.
- Embedded source digest: `82df11d9753926accbb6796075e69ea8e7a1080e552bea4e008ec82488705b0e`.
- Target settings: 240 MHz CPU, 40 MHz ILI9341 write, 320x240 RGB565.
- Controls: mode `augment`, strength 220, hue 0, phase 64, speed 1, radial mode `reference`; 120 frames per cohort.
- Frame time includes rendering, byte swap, SPI command/transfer work, and DMA completion. Kernel time covers only the effect-row generation loop.
- The displayed rate is 100 / p95 frame-service milliseconds. It should be read as a conservative service-rate bound, not a statistically calculated FPS percentile.
- Raw RX SHA-256 verified: `12dc25f033a60be408fbe5270ca5b84bb20ea9ce827ae70d2e5a3bd3838d8a2a`. Raw bytes, TX/RX event log, CSV, and receipt are retained beside this report.

| Scene | Kernel p95 per cohort (ms, min–median–max) | Completed-frame p95 (ms, min–median–max) | Rate at frame p95 (fps, min–median–max) | Largest DMA block (bytes) | Heap |
|---|---:|---:|---:|---:|---|
| silk_flow | 86.831–86.831–86.831 | 91.691–91.695–91.695 | 10.90–10.90–10.90 | 110580–110580 | PASS |
| braided_currents | 74.599–74.599–74.599 | 79.473–79.473–79.473 | 12.58–12.58–12.58 | 110580–110580 | PASS |
| pool_caustics | 34.979–34.980–34.980 | 39.844–39.845–39.846 | 25.09–25.09–25.09 | 110580–110580 | PASS |
| turbulent_marble | 36.256–36.257–36.257 | 41.139–41.141–41.142 | 24.30–24.30–24.30 | 110580–110580 | PASS |
| liquid_crystal | 65.616–65.616–65.616 | 70.727–70.727–70.728 | 14.13–14.13–14.13 | 110580–110580 | PASS |
| thin_film_moire | 102.146–102.146–102.146 | 107.126–107.126–107.126 | 9.33–9.33–9.33 | 110580–110580 | PASS |

## Raw evidence

- `serial-rx.bin`: exact bytes received from COM28.
- `events.jsonl`: timestamped transmitted commands and received lines.
- `benchmarks.csv`: one raw BENCH row per cohort, with completion tick and digest.
- `receipt.json`: target controls, image and source provenance, cohort count, and RX hash.
- `analysis.json`: validated machine-readable summary.
