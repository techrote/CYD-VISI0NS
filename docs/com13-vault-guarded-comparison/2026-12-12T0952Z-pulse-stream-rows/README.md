# COM13 Pulse Biomes · 8 vs 16 streaming rows

Physical guarded #40 source `b5271a652c80dd8f44f04100ce1e496241a8c3b3`, app `3ab5b34fab72af35f02e010a23d7ae218e5309131dc479332b6249047febb4ba`. One new transport contrast after the [physical compute/raster study](https://github.com/techrote/CYD-VISI0NS/commit/5c80bcec463710edd73f746ed48ce0e00e879fc8), not a repeat. Used the previously verified [guarded complete-line runner and ABBA order](https://github.com/techrote/CYD-VISI0NS/commit/54c4107906d4025a705d891b27e313cdd78d6728); runner blob `8eaa42fd7854bf4c59d1ec6c662819e6f71abcef`, only scene name, seed and known oracle hashes substituted. 40 MHz, stream, compute ON and raster ON throughout, preset 0/seed 1448104002, x/y=.5, HUD/damage/cap off, 30 warmup and 48 measurements each, no serial commands mid-window.

| Rows | Median interval µs | p95 interval µs | Median raster µs | Internal service-gap p95 µs | LCD submits |
|---:|---:|---:|---:|---:|---:|
| 8 | 67974 | 70695 | 6595 | 1127 | 30 |
| 16 | 68033 | 70685 | 6171.5 | 2236 | 15 |
| 16 | 68013 | 70665 | 6167 | 2236 | 15 |
| 8 | 67977.5 | 70685 | 6591.5 | 1127 | 30 |

**Keep 8 rows as the default for this effect.** 16 halved submissions and saved ~0.42 ms reported raster time, but median full-frame interval stayed around 68 ms and internal p95 service gap almost doubled (1.127→2.236 ms). This is controller telemetry, not finger-to-photon or optical latency. All 192 sample indices admitted. Both software hashes match all windows and the known source; input and telemetry drop counters unchanged at zero. One malformed serial line was excluded by the buffered parser. Original tuple and private NVS equivalence verified, no flash or reset. [Sanitized timing rows](receipt.json). Next distinct comparison needs an actual input/transport trigger or a different transfer-limited scene rather than another Pulse Biomes strip sweep.
