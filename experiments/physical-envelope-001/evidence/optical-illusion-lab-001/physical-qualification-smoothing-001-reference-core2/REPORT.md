# Optical-illusion physical qualification

- Status: **PASS** — 18 fixed-control cohorts, 3 repeats × 6 scenes.
- Firmware SHA-256: `14cfb858dda9e1054123c0254e598feaca4a1a5be2f0067563653500542e76e9`.
- Embedded source digest: `58ab9978c1bd96f0cacd3279283bf86a78d3b1aeffd654ca9cfd1d2be0d405c8`.
- Target settings: 240 MHz CPU, 40 MHz ILI9341 write, 320x240 RGB565.
- Controls: mode `augment`, quality `reference`, strength 220, hue 0, phase 64, speed 1, renderer cores 2, radial mode `reference`; 120 frames per cohort.
- Frame time includes rendering, byte swap, SPI command/transfer work, and DMA completion. Kernel time covers only the effect-row generation loop.
- The displayed rate is 100 / p95 frame-service milliseconds. It should be read as a conservative service-rate bound, not a statistically calculated FPS percentile.
- Raw RX SHA-256 verified: `821c68c907080501f1284caac50d0ee7890b36e70e3087e5ab4b92ea7eeb5bfc`. Raw bytes, TX/RX event log, CSV, and receipt are retained beside this report.

| Scene | Kernel p95 per cohort (ms, min–median–max) | Completed-frame p95 (ms, min–median–max) | Rate at frame p95 (fps, min–median–max) | Largest DMA block (bytes) | Heap |
|---|---:|---:|---:|---:|---|
| silk_flow | 44.010–44.039–44.041 | 48.967–48.987–48.989 | 20.41–20.41–20.42 | 110580–110580 | PASS |
| braided_currents | 37.861–37.862–37.863 | 42.812–42.813–42.815 | 23.35–23.35–23.35 | 110580–110580 | PASS |
| pool_caustics | 17.861–17.862–17.864 | 33.009–33.009–33.010 | 30.29–30.29–30.29 | 110580–110580 | PASS |
| turbulent_marble | 18.412–18.413–18.414 | 32.687–32.688–32.688 | 30.59–30.59–30.59 | 110580–110580 | PASS |
| liquid_crystal | 33.110–33.112–33.112 | 38.421–38.425–38.426 | 26.02–26.02–26.02 | 110580–110580 | PASS |
| thin_film_moire | 51.722–51.726–51.726 | 57.085–57.086–57.087 | 17.51–17.51–17.51 | 110580–110580 | PASS |

## Raw evidence

- `serial-rx.bin`: exact bytes received from COM28.
- `events.jsonl`: timestamped transmitted commands and received lines.
- `benchmarks.csv`: one raw BENCH row per cohort, with completion tick and digest.
- `receipt.json`: target controls, image and source provenance, cohort count, and RX hash.
- `analysis.json`: validated machine-readable summary.
