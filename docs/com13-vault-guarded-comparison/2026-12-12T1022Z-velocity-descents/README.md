# COM13 · guarded Velocity Descents 2×2

Actual dedicated COM13, guarded #40 source `b5271a652c80dd8f44f04100ce1e496241a8c3b3` image SHA `3ab5b34fab72af35f02e010a23d7ae218e5309131dc479332b6249047febb4ba`. Exact buffered runner blob `1967daa7c95474b934fa308636d76fb2f2959f5f`; only scene name, seed and two expected hashes substituted in memory from the [host preparation](https://github.com/techrote/CYD-VISI0NS/commit/8bed64f8273f28e9ba8d0c15cc122767a7dafa6e). Runtime identity and stored install receipt passed before transient control. Preset 0, seed 1448105540, x/y=.5, stream 8, 40 MHz, adaptive horizon, HUD/damage/cap off, 30 warmups + 48 measured consecutive fixed steps per tuple. No serial commands mid-window.

| Raster worker | Compute worker | Interval p50 / p95 ms | Simulation p50 ms | Raster p50 ms | DMA wait p50 ms |
|---:|---:|---:|---:|---:|---:|
| 0 | 0 | 144.732 / 147.714 | 108.745 | 12.673 | 17.599 |
| 0 | 1 | 91.117 / 93.034 | 55.456 | 12.651 | 17.619 |
| 1 | 1 | 91.037 / 92.914 | 55.437 | 7.226 | 22.880 |
| 1 | 0 | 144.674 / 147.613 | 108.750 | 7.211 | 22.909 |

**Compute lowered the median interval from 144.732 ms to 91.117 ms (37.0%) with raster held serial.** With compute on, adding the raster worker saves 5.425 ms reported raster work but adds 5.261 ms DMA wait; present cadence changes only 0.0795 ms. This is a distinct heavier-effect confirmation, not a global default recommendation. Internal service-gap p95 is 1.127 ms across all windows. All 192 samples admitted; one malformed line excluded. Software post-window state `00b7e53cff498aae` and frame `dd40035293dd3c73` matched in all four windows, with no input/telemetry drops in fixture. Original tuple and private NVS digest equality verified; no flash, reset or optical/touch measurement.

[Sanitized 192 measurements and summaries](receipt.json). Next select an effect with large observed raster bottleneck or use separately reviewed phase instrumentation; don't automatically repeat this eight-row result.
