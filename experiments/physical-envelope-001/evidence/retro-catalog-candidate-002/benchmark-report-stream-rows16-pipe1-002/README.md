# Retro catalog physical benchmark

Native 320×240 RGB565, row-16 ping-pong DMA, transfer `stream`, pipe 1; three repetitions of 40 timed frames per scene.
With pipe 1, the next frame's first tile renders while the previous frame's final DMA drains; "render" then excludes that final drain, and the interval is the authoritative frame-service time.
Frame interval includes a cooperative task yield, not a forced 1 ms sleep. It measures completed-frame service, not optical scanout.

Firmware SHA-256: `9b9bfb77c28b168262cbb149680138cb45eeecaada358bb8e5ecd84d560ead6c`  
Source digest: `6ff500db40d3b4e62cc4a42cbd60146606fd905acca4945bd820a24c4563403d`  
Serial evidence SHA-256: `4325e4b121d427e9e6b25888b2d05e22094e89ecc4ad928a06ed1cb9a01befa5`

| Target cohort | p95 passes | Median p50 service rate | Lowest rate at p95 interval | Slowest p95 interval |
| ---: | ---: | ---: | ---: | ---: |
| 32 fps | 36/36 | 32.50 fps | 32.49 fps | 30,776 µs |

| ID | Scene | Target | Render p50/p95 (µs) | Interval p50/p95 (µs) | p95 target |
| ---: | --- | ---: | ---: | ---: | :---: |
| 104 | retro32-ultraviolet-cross-current | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 105 | retro32-pixel-rainbow | 32 | 30,760/30,767 | 30,766/30,773 | PASS |
| 106 | retro32-diamond-sun | 32 | 30,759/30,768 | 30,766/30,773 | PASS |
| 107 | retro32-sawtooth-ribbons | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 108 | retro32-bitplane-loom | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 109 | retro32-cobalt-stair-raster | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 110 | retro32-acid-honeycomb | 32 | 30,760/30,767 | 30,766/30,773 | PASS |
| 111 | retro32-ember-barber-pole | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 112 | retro32-aqua-interference | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 113 | retro32-rose-phase-raster | 32 | 30,760/30,767 | 30,766/30,773 | PASS |
| 114 | retro32-lemon-checkerflow | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 115 | retro32-violet-zipper | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 116 | retro32-polar-pinwheel | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 117 | retro32-forest-steps | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 118 | retro32-crimson-xray | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 119 | retro32-glacier-grids | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 120 | retro32-solar-raster-fan | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 121 | retro32-cyan-scan-weft | 32 | 30,760/30,767 | 30,766/30,773 | PASS |
| 122 | retro32-opal-staircase | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 123 | retro32-scarlet-bitfan | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 124 | retro32-amber-lattice | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 125 | retro32-mirror-lake | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 126 | retro32-sapphire-grain | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 127 | retro32-opal-moire | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 128 | retro32-magenta-phase-lattice | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 129 | retro32-sea-glass | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 130 | retro32-citrine-pillars | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 131 | retro32-blacklight-checker | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 132 | retro32-split-prism | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 133 | retro32-shattered-halo | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 134 | retro32-frost-lace | 32 | 30,760/30,767 | 30,766/30,773 | PASS |
| 135 | retro32-redshift | 32 | 30,763/30,769 | 30,770/30,776 | PASS |
| 136 | retro32-arctic-bitplane-veil | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 137 | retro32-candy-fractures | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 138 | retro32-emerald-fanfold | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 139 | retro32-midnight-scanlines | 32 | 30,759/30,767 | 30,766/30,774 | PASS |

Raw serial samples are in `serial-rx.bin` in the capture directory; `scenes.csv` and `summary.json` provide the per-scene and aggregate results.
