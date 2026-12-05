# Stormglass native-host analysis

Host-only result. These times are not ESP32 frame times or FPS evidence.

| Preset | Unique RGB565 frame hashes | Samples min / p50 / p95 / max (cap) | Update p50 / p95 / max µs | Raster p50 / p95 / max µs | Combined p50 / p95 / max µs |
|---|---:|---:|---:|---:|---:|
| Ember Tidelands / Tidal | 180 | 25600 / 25600 / 25600 / 25600 (25600) | 276 / 442 / 572 | 70 / 152 / 192 | 349 / 588 / 643 |
| Glacial Passage / Mineral | 180 | 25600 / 25600 / 25600 / 25600 (25600) | 273 / 395 / 445 | 70 / 150 / 263 | 344 / 549 / 623 |
| Verdant Reach / Verdant | 180 | 25600 / 25600 / 25600 / 25600 (25600) | 272 / 419 / 459 | 70 / 148 / 163 | 343 / 573 / 607 |

The frame cap of 25,600 ray/map visits is a source-level upper bound (80 steps × 320 columns).
The 12 FPS complete-frame deadline is 83,333 µs. No target frame was measured by this harness.
