# Retro catalog physical benchmark

Native 320×240 RGB565, row-4 ping-pong DMA, transfer `direct`, pipe 1; three repetitions of 40 timed frames per scene.
With pipe 1, the next frame's first tile renders while the previous frame's final DMA drains; "render" then excludes that final drain, and the interval is the authoritative frame-service time.
Frame interval includes a cooperative task yield, not a forced 1 ms sleep. It measures completed-frame service, not optical scanout.

Firmware SHA-256: `9b9bfb77c28b168262cbb149680138cb45eeecaada358bb8e5ecd84d560ead6c`  
Source digest: `6ff500db40d3b4e62cc4a42cbd60146606fd905acca4945bd820a24c4563403d`  
Serial evidence SHA-256: `9758b56cd2999002f839911402ba20ae1db3a3b1919a4b013504f51fe48b1d1f`

| Target cohort | p95 passes | Median p50 service rate | Lowest rate at p95 interval | Slowest p95 interval |
| ---: | ---: | ---: | ---: | ---: |
| 32 fps | 35/36 | 32.19 fps | 31.94 fps | 31,307 µs |

| ID | Scene | Target | Render p50/p95 (µs) | Interval p50/p95 (µs) | p95 target |
| ---: | --- | ---: | ---: | ---: | :---: |
| 104 | retro32-ultraviolet-cross-current | 32 | 31,051/31,055 | 31,058/31,061 | PASS |
| 105 | retro32-pixel-rainbow | 32 | 31,054/31,055 | 31,060/31,062 | PASS |
| 106 | retro32-diamond-sun | 32 | 31,052/31,054 | 31,058/31,061 | PASS |
| 107 | retro32-sawtooth-ribbons | 32 | 31,054/31,055 | 31,060/31,062 | PASS |
| 108 | retro32-bitplane-loom | 32 | 31,052/31,054 | 31,059/31,061 | PASS |
| 109 | retro32-cobalt-stair-raster | 32 | 31,052/31,054 | 31,059/31,061 | PASS |
| 110 | retro32-acid-honeycomb | 32 | 31,055/31,055 | 31,061/31,062 | PASS |
| 111 | retro32-ember-barber-pole | 32 | 31,053/31,055 | 31,060/31,061 | PASS |
| 112 | retro32-aqua-interference | 32 | 31,053/31,055 | 31,059/31,061 | PASS |
| 113 | retro32-rose-phase-raster | 32 | 31,051/31,054 | 31,057/31,061 | PASS |
| 114 | retro32-lemon-checkerflow | 32 | 31,054/31,055 | 31,060/31,061 | PASS |
| 115 | retro32-violet-zipper | 32 | 31,055/31,055 | 31,061/31,062 | PASS |
| 116 | retro32-polar-pinwheel | 32 | 31,052/31,054 | 31,058/31,060 | PASS |
| 117 | retro32-forest-steps | 32 | 31,052/31,054 | 31,059/31,061 | PASS |
| 118 | retro32-crimson-xray | 32 | 31,052/31,054 | 31,058/31,061 | PASS |
| 119 | retro32-glacier-grids | 32 | 31,055/31,055 | 31,061/31,062 | PASS |
| 120 | retro32-solar-raster-fan | 32 | 31,051/31,054 | 31,057/31,061 | PASS |
| 121 | retro32-cyan-scan-weft | 32 | 31,052/31,055 | 31,058/31,061 | PASS |
| 122 | retro32-opal-staircase | 32 | 31,055/31,055 | 31,061/31,062 | PASS |
| 123 | retro32-scarlet-bitfan | 32 | 31,052/31,054 | 31,058/31,061 | PASS |
| 124 | retro32-amber-lattice | 32 | 31,052/31,055 | 31,060/31,061 | PASS |
| 125 | retro32-mirror-lake | 32 | 31,052/31,055 | 31,059/31,061 | PASS |
| 126 | retro32-sapphire-grain | 32 | 31,052/31,054 | 31,059/31,061 | PASS |
| 127 | retro32-opal-moire | 32 | 31,051/31,054 | 31,058/31,061 | PASS |
| 128 | retro32-magenta-phase-lattice | 32 | 31,053/31,055 | 31,060/31,061 | PASS |
| 129 | retro32-sea-glass | 32 | 31,053/31,055 | 31,059/31,061 | PASS |
| 130 | retro32-citrine-pillars | 32 | 31,052/31,055 | 31,058/31,061 | PASS |
| 131 | retro32-blacklight-checker | 32 | 31,052/31,055 | 31,058/31,061 | PASS |
| 132 | retro32-split-prism | 32 | 31,053/31,055 | 31,059/31,061 | PASS |
| 133 | retro32-shattered-halo | 32 | 31,050/31,053 | 31,057/31,060 | PASS |
| 134 | retro32-frost-lace | 32 | 31,055/31,055 | 31,061/31,062 | PASS |
| 135 | retro32-redshift | 32 | 31,300/31,301 | 31,306/31,307 | MISS |
| 136 | retro32-arctic-bitplane-veil | 32 | 31,051/31,054 | 31,057/31,060 | PASS |
| 137 | retro32-candy-fractures | 32 | 31,052/31,054 | 31,058/31,061 | PASS |
| 138 | retro32-emerald-fanfold | 32 | 31,055/31,055 | 31,061/31,062 | PASS |
| 139 | retro32-midnight-scanlines | 32 | 31,051/31,055 | 31,058/31,061 | PASS |

Raw serial samples are in `serial-rx.bin` in the capture directory; `scenes.csv` and `summary.json` provide the per-scene and aggregate results.
