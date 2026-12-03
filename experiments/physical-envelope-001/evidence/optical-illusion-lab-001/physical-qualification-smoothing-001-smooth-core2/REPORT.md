# Optical-illusion physical qualification

- Status: **PASS** — 54 fixed-control cohorts, 3 repeats × 18 scenes.
- Firmware SHA-256: `14cfb858dda9e1054123c0254e598feaca4a1a5be2f0067563653500542e76e9`.
- Embedded source digest: `58ab9978c1bd96f0cacd3279283bf86a78d3b1aeffd654ca9cfd1d2be0d405c8`.
- Target settings: 240 MHz CPU, 40 MHz ILI9341 write, 320x240 RGB565.
- Controls: mode `augment`, quality `smooth`, strength 220, hue 0, phase 64, speed 1, renderer cores 2, radial mode `reference`; 120 frames per cohort.
- Frame time includes rendering, byte swap, SPI command/transfer work, and DMA completion. Kernel time covers only the effect-row generation loop.
- The displayed rate is 100 / p95 frame-service milliseconds. It should be read as a conservative service-rate bound, not a statistically calculated FPS percentile.
- Raw RX SHA-256 verified: `9a097b7372647f673e760b0a513f2c4c0cc27511a07ecaa4842f14f3738840b9`. Raw bytes, TX/RX event log, CSV, and receipt are retained beside this report.

| Scene | Kernel p95 per cohort (ms, min–median–max) | Completed-frame p95 (ms, min–median–max) | Rate at frame p95 (fps, min–median–max) | Largest DMA block (bytes) | Heap |
|---|---:|---:|---:|---:|---|
| cafe_wall | 3.430–3.430–3.430 | 31.442–31.442–31.442 | 31.80–31.80–31.80 | 110580–110580 | PASS |
| zollner | 12.013–12.013–12.014 | 32.038–32.039–32.039 | 31.21–31.21–31.21 | 110580–110580 | PASS |
| poggendorff | 5.980–5.981–5.981 | 31.541–31.541–31.541 | 31.70–31.70–31.70 | 110580–110580 | PASS |
| moire_bitplanes | 3.316–3.322–3.324 | 31.429–31.430–31.434 | 31.81–31.81–31.81 | 110580–110580 | PASS |
| luminance_drift | 5.100–5.101–5.101 | 31.553–31.553–31.553 | 31.69–31.69–31.69 | 110580–110580 | PASS |
| radial_sequence | 18.236–18.238–18.239 | 32.537–32.540–32.540 | 30.73–30.73–30.73 | 110580–110580 | PASS |
| counterphase_moire | 7.820–7.820–7.820 | 31.734–31.734–31.735 | 31.51–31.51–31.51 | 110580–110580 | PASS |
| cafe_wall_shear | 8.691–8.691–8.691 | 31.802–31.802–31.802 | 31.44–31.44–31.44 | 110580–110580 | PASS |
| invert_mix | 13.743–13.744–13.744 | 32.121–32.122–32.127 | 31.12–31.13–31.13 | 110580–110580 | PASS |
| scintillating_grid | 5.313–5.313–5.314 | 31.569–31.569–31.569 | 31.67–31.67–31.67 | 110580–110580 | PASS |
| simultaneous_contrast | 7.687–7.689–7.689 | 31.741–31.741–31.741 | 31.50–31.50–31.50 | 110580–110580 | PASS |
| cornsweet_edge | 4.358–4.358–4.359 | 31.503–31.504–31.504 | 31.74–31.74–31.74 | 110580–110580 | PASS |
| silk_flow | 25.379–25.379–25.379 | 32.904–32.905–32.905 | 30.39–30.39–30.39 | 110580–110580 | PASS |
| braided_currents | 23.910–23.910–23.912 | 32.806–32.807–32.810 | 30.47–30.48–30.48 | 110580–110580 | PASS |
| pool_caustics | 17.861–17.863–17.864 | 33.009–33.010–33.011 | 30.29–30.29–30.29 | 110580–110580 | PASS |
| turbulent_marble | 18.410–18.411–18.411 | 32.688–32.688–32.688 | 30.59–30.59–30.59 | 110580–110580 | PASS |
| liquid_crystal | 23.067–23.067–23.068 | 32.756–32.756–32.756 | 30.52–30.52–30.52 | 110580–110580 | PASS |
| thin_film_moire | 33.485–33.490–33.490 | 38.444–38.445–38.445 | 26.01–26.01–26.01 | 110580–110580 | PASS |

## Raw evidence

- `serial-rx.bin`: exact bytes received from COM28.
- `events.jsonl`: timestamped transmitted commands and received lines.
- `benchmarks.csv`: one raw BENCH row per cohort, with completion tick and digest.
- `receipt.json`: target controls, image and source provenance, cohort count, and RX hash.
- `analysis.json`: validated machine-readable summary.
