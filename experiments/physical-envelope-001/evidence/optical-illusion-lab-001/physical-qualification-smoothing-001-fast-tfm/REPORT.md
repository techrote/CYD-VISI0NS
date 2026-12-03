# Optical-illusion physical qualification

- Status: **PASS** — 3 fixed-control cohorts, 3 repeats × 1 scenes.
- Firmware SHA-256: `14cfb858dda9e1054123c0254e598feaca4a1a5be2f0067563653500542e76e9`.
- Embedded source digest: `58ab9978c1bd96f0cacd3279283bf86a78d3b1aeffd654ca9cfd1d2be0d405c8`.
- Target settings: 240 MHz CPU, 40 MHz ILI9341 write, 320x240 RGB565.
- Controls: mode `augment`, quality `fast`, strength 220, hue 0, phase 64, speed 1, renderer cores 2, radial mode `reference`; 120 frames per cohort.
- Frame time includes rendering, byte swap, SPI command/transfer work, and DMA completion. Kernel time covers only the effect-row generation loop.
- The displayed rate is 100 / p95 frame-service milliseconds. It should be read as a conservative service-rate bound, not a statistically calculated FPS percentile.
- Raw RX SHA-256 verified: `57a90f37f0b5b9429a1c02fc889e7c76bbed8a42bae77bc2075fdbde54feb710`. Raw bytes, TX/RX event log, CSV, and receipt are retained beside this report.

| Scene | Kernel p95 per cohort (ms, min–median–max) | Completed-frame p95 (ms, min–median–max) | Rate at frame p95 (fps, min–median–max) | Largest DMA block (bytes) | Heap |
|---|---:|---:|---:|---:|---|
| thin_film_moire | 41.520–41.523–41.528 | 46.482–46.488–46.493 | 21.50–21.51–21.51 | 110580–110580 | PASS |

## Raw evidence

- `serial-rx.bin`: exact bytes received from COM28.
- `events.jsonl`: timestamped transmitted commands and received lines.
- `benchmarks.csv`: one raw BENCH row per cohort, with completion tick and digest.
- `receipt.json`: target controls, image and source provenance, cohort count, and RX hash.
- `analysis.json`: validated machine-readable summary.
