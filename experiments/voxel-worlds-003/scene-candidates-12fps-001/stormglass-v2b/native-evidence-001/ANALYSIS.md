# Stormglass V2b native-host analysis

Host-only evidence. These durations are not CYD timings or FPS measurements.

| Preset / palette | Unique RGB565 frame hashes | Samples min / p50 / p95 / max (cap) | Update p50 / p95 / max µs | Render p50 / p95 / max µs | Combined p50 / p95 / max µs |
|---|---:|---:|---:|---:|---:|
| Black Squall / Tidal | 180 | 25600 / 25600 / 25600 / 25600 (25600) | 378 / 589 / 1407 | 81 / 102 / 520 | 464 / 709 / 1927 |
| Cross Swell / Mineral | 180 | 25600 / 25600 / 25600 / 25600 (25600) | 248 / 399 / 562 | 47 / 91 / 114 | 296 / 482 / 606 |
| Blue Hour / Ion | 180 | 25600 / 25600 / 25600 / 25600 (25600) | 262 / 396 / 530 | 54 / 92 / 181 | 323 / 483 / 618 |

The source cap is 25,600 ray/map samples per frame (80 steps × 320 columns).
All 540 captured frames visited the full cap; this version gets no early-coverage skip.
Combined host p50 ranges from 296 to 464 µs; the largest observed single frame was 1,927 µs and is retained in the raw CSVs.
The strict 12 FPS complete-frame deadline is 83,333 µs; these host timings do not estimate CYD FPS.
The measurements exclude target execution, LCD transfer and DMA, so the desktop numbers cannot be converted to CYD FPS.
