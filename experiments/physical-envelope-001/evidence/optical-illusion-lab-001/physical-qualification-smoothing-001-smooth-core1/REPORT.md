# Optical-illusion physical qualification

- Status: **PASS** — 18 fixed-control cohorts, 3 repeats × 6 scenes.
- Firmware SHA-256: `14cfb858dda9e1054123c0254e598feaca4a1a5be2f0067563653500542e76e9`.
- Embedded source digest: `58ab9978c1bd96f0cacd3279283bf86a78d3b1aeffd654ca9cfd1d2be0d405c8`.
- Target settings: 240 MHz CPU, 40 MHz ILI9341 write, 320x240 RGB565.
- Controls: mode `augment`, quality `smooth`, strength 220, hue 0, phase 64, speed 1, renderer cores 1, radial mode `reference`; 120 frames per cohort.
- Frame time includes rendering, byte swap, SPI command/transfer work, and DMA completion. Kernel time covers only the effect-row generation loop.
- The displayed rate is 100 / p95 frame-service milliseconds. It should be read as a conservative service-rate bound, not a statistically calculated FPS percentile.
- Raw RX SHA-256 verified: `69ab9c31540fc425c43660851fb9647e481755c0ce18e9639f41b4e27d41de52`. Raw bytes, TX/RX event log, CSV, and receipt are retained beside this report.

| Scene | Kernel p95 per cohort (ms, min–median–max) | Completed-frame p95 (ms, min–median–max) | Rate at frame p95 (fps, min–median–max) | Largest DMA block (bytes) | Heap |
|---|---:|---:|---:|---:|---|
| silk_flow | 50.014–50.014–50.021 | 54.963–54.966–54.966 | 18.19–18.19–18.19 | 110580–110580 | PASS |
| braided_currents | 47.124–47.124–47.124 | 52.059–52.060–52.061 | 19.20–19.20–19.20 | 110580–110580 | PASS |
| pool_caustics | 35.180–35.180–35.181 | 40.734–40.734–40.734 | 24.54–24.54–24.54 | 110580–110580 | PASS |
| turbulent_marble | 36.291–36.292–36.293 | 41.482–41.482–41.482 | 24.10–24.10–24.10 | 110580–110580 | PASS |
| liquid_crystal | 45.287–45.287–45.287 | 50.241–50.241–50.241 | 19.90–19.90–19.90 | 110580–110580 | PASS |
| thin_film_moire | 66.031–66.031–66.031 | 70.980–70.980–70.980 | 14.08–14.08–14.08 | 110580–110580 | PASS |

## Raw evidence

- `serial-rx.bin`: exact bytes received from COM28.
- `events.jsonl`: timestamped transmitted commands and received lines.
- `benchmarks.csv`: one raw BENCH row per cohort, with completion tick and digest.
- `receipt.json`: target controls, image and source provenance, cohort count, and RX hash.
- `analysis.json`: validated machine-readable summary.
