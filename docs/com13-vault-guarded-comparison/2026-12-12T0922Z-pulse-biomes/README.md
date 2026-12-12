# COM13 · guarded Pulse Biomes 2×2

Actual physical COM13, no reflash or reboot. Guarded #40 source `b5271a652c80dd8f44f04100ce1e496241a8c3b3`, installed app SHA-256 `3ab5b34fab72af35f02e010a23d7ae218e5309131dc479332b6249047febb4ba`. Used [complete-line guarded runner](https://github.com/techrote/CYD-VISI0NS/commit/95617d77b75257e1f7e57712c60bcb49ba9a1ce0), with only target scene, seed and expected hashes substituted in memory using [the pinned host control](https://github.com/techrote/CYD-VISI0NS/commit/eda3dbb5e923645a68baccf7f7e98360d92c6f62). Known app receipt and source status matched before transient controls. 40 MHz SPI, stream 8 rows, preset 0, seed 1448104002, x/y=.5, adaptive horizon, HUD/damage/cap off. One fixed step per completed present, 30 warmup + 48 measured frames each, no mid-window commands.

| Raster parallel | Sim compute | Interval p50 / p95 ms | Simulation p50 ms | Raster p50 ms | DMA wait p50 ms |
|---:|---:|---:|---:|---:|---:|
| 0 | 0 | 98.296 / 103.776 | 62.651 | 11.495 | 18.793 |
| 0 | 1 | 68.050 / 70.797 | 32.286 | 11.489 | 18.798 |
| 1 | 1 | 67.966 / 70.699 | 32.296 | 6.590 | 23.535 |
| 1 | 0 | 98.260 / 102.954 | 62.672 | 6.598 | 23.520 |

**Simulation compute shortened the matched interval about 31%, from 98.30 to 68.05 ms with serial raster.** Raster parallel spent ~4.90 ms less raster work, but ~4.74 ms more in transfer wait; the interval hardly moved (<0.13% at either compute setting). This is a useful separate case supporting independent simulation compute and raster controls. It does not qualify changing defaults across effects.

All four end states matched the exact host control: state `c687187c1b83b212`, post-window software raster `a8d568deb3e6454d`. Reported input and telemetry drop counters unchanged at zero. One malformed serial line detected by complete-line reader; verified all 192 sample indices, request identities, zero external commands and final acknowledgements. Original scene/settings restored and private NVS guard matched exactly. [Sanitized raw timings](receipt.json). Bench presented-interval telemetry does not measure optical Hz, live simulation time loss, or finger-to-screen response. No firmware default change. Next compare a demonstrably raster-bound effect or use phase instrumentation rather than repeating this tuple.
