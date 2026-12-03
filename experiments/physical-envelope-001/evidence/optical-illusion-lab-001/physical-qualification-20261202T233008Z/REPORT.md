# Optical-illusion physical qualification

- Status: **PASS** — 36 fixed-control cohorts, 3 repeats × 12 scenes.
- Firmware SHA-256: `5b2751f068a3ab5d955818375fefe5767f7877aacad52e473e26d409176afce7`.
- Embedded source digest: `663c0c58bbe83ad5bf03ecb289eb716f1c5ba1366d353c721556d76520a09853`.
- Target settings: 240 MHz CPU, 40 MHz ILI9341 write, 320x240 RGB565.
- Controls: mode `augment`, strength 220, phase 64, speed 1, radial mode `reference`; 120 frames per cohort.
- Frame time includes rendering, byte swap, SPI command/transfer work, and DMA completion. Kernel time covers only the effect-row generation loop.
- The displayed rate is 100 / p95 frame-service milliseconds. It should be read as a conservative service-rate bound, not a statistically calculated FPS percentile.
- Raw RX SHA-256 verified: `cdfd49b6705d2fe9fd7444c6b10af30fe82dfd1eb6b043a074fc81d22f943d0d`. Raw bytes, TX/RX event log, CSV, and receipt are retained beside this report.

| Scene | Kernel p95 per cohort (ms, min–median–max) | Completed-frame p95 (ms, min–median–max) | Rate at frame p95 (fps, min–median–max) | Largest DMA block (bytes) | Heap |
|---|---:|---:|---:|---:|---|
| cafe_wall | 8.916–8.916–8.916 | 31.729–31.729–31.729 | 31.51–31.51–31.51 | 110580–110580 | PASS |
| zollner | 22.717–22.717–22.718 | 32.664–32.664–32.664 | 30.61–30.61–30.61 | 110580–110580 | PASS |
| poggendorff | 10.197–10.197–10.197 | 31.702–31.702–31.702 | 31.54–31.54–31.54 | 110580–110580 | PASS |
| moire_bitplanes | 5.059–5.059–5.059 | 31.468–31.468–31.468 | 31.77–31.77–31.77 | 110580–110580 | PASS |
| luminance_drift | 9.399–9.399–9.400 | 31.757–31.757–31.758 | 31.48–31.48–31.48 | 110580–110580 | PASS |
| radial_sequence | 35.613–35.613–35.613 | 40.534–40.534–40.534 | 24.67–24.67–24.67 | 110580–110580 | PASS |
| counterphase_moire | 15.193–15.194–15.196 | 32.316–32.317–32.324 | 30.93–30.94–30.94 | 110580–110580 | PASS |
| cafe_wall_shear | 15.361–15.361–15.362 | 32.127–32.128–32.128 | 31.12–31.12–31.12 | 110580–110580 | PASS |
| invert_mix | 26.621–26.622–26.622 | 32.898–32.899–32.899 | 30.39–30.39–30.39 | 110580–110580 | PASS |
| scintillating_grid | 9.825–9.825–9.826 | 31.795–31.795–31.795 | 31.45–31.45–31.45 | 110580–110580 | PASS |
| simultaneous_contrast | 14.481–14.481–14.485 | 32.134–32.134–32.134 | 31.11–31.11–31.11 | 110580–110580 | PASS |
| cornsweet_edge | 7.929–7.929–7.929 | 31.660–31.660–31.660 | 31.58–31.58–31.58 | 110580–110580 | PASS |

## Raw evidence

- `serial-rx.bin`: exact bytes received from COM28.
- `events.jsonl`: timestamped transmitted commands and received lines.
- `benchmarks.csv`: one raw BENCH row per cohort, with completion tick and digest.
- `receipt.json`: target controls, image and source provenance, cohort count, and RX hash.
- `analysis.json`: validated machine-readable summary.
