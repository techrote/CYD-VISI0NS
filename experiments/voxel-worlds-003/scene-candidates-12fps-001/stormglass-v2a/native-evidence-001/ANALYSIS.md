# Stormglass native-host analysis

Host-only result. These times are not ESP32 frame times or FPS evidence.

| Preset | Unique RGB565 frame hashes | Samples min / p50 / p95 / max (cap) | Update p50 / p95 / max µs | Raster p50 / p95 / max µs | Combined p50 / p95 / max µs |
|---|---:|---:|---:|---:|---:|
| Cobalt Break / Tidal | 180 | 12916 / 15360 / 15360 / 15360 (15360) | 184 / 288 / 393 | 91 / 190 / 227 | 274 / 467 / 567 |
| Ember Breach / Mineral | 180 | 12916 / 15360 / 15360 / 15360 (15360) | 178 / 279 / 421 | 90 / 157 / 202 | 267 / 449 / 572 |
| Green Tempest / Verdant | 180 | 12916 / 15360 / 15360 / 15360 (15360) | 178 / 287 / 431 | 90 / 150 / 171 | 272 / 437 / 582 |

The frame cap of 15,360 ray/map visits is a source-level upper bound (48 steps × 320 columns).
The 12 FPS complete-frame deadline is 83,333 µs. These host timings do not estimate CYD FPS.
