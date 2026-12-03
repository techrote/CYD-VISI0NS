# Oil-flow physical timing capture

Receipt, raw SHA-256, event log, identity/runtime image, timing grids and native frame-17 controls validate.

- Firmware SHA-256: 723dccc6b36bceb983beef74970de66074096606486424253baf98d67b25acf2
- PROVENANCE,source_digest=d85669b61e50b9dd3f54a804fa9ff5f4e2d05078291530418f44326d48b5d5e2,sketch_md5=3b5cbf22bd808d5dadca14e33efc8ef0,build=Nov 30 2026 23:07:28
- ROWS 8, 20542 kernel-reported storage bytes; worker0, native RGB565 pingpong.

Kernel storage includes the const cosine lookup table as well as mutable field arrays. Use the target map for SRAM placement and padding.

FLR spans field preparation through DMA drain. FLI measures software completion intervals including the one-millisecond yield. Timings use explicit consecutive ticks; live DEMO has its own wall-time clock. Optical scanout is unmeasured.

| Preset | Samples | FLI mean us | Software FPS | FLI p95 us | FLI max us |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 120 | 104004.3 | 9.615 | 104007 | 104206 |
| 1 | 120 | 104003.6 | 9.615 | 104010 | 104146 |
| 2 | 120 | 104001.6 | 9.615 | 104002 | 104063 |

All scope percentiles/extrema are in summary.csv and summary.json. Native comparison, provenance and heap evidence are in evidence.json.
