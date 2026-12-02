# Retro catalog physical benchmark

Native 320×240 RGB565, row-4 ping-pong DMA, transfer `direct`, pipe 0; three repetitions of 40 timed frames per scene.
Render time includes the final DMA drain.
Frame interval includes a cooperative task yield, not a forced 1 ms sleep. It measures completed-frame service, not optical scanout.

Firmware SHA-256: `9b9bfb77c28b168262cbb149680138cb45eeecaada358bb8e5ecd84d560ead6c`  
Source digest: `6ff500db40d3b4e62cc4a42cbd60146606fd905acca4945bd820a24c4563403d`  
Serial evidence SHA-256: `c4b177e33a1225390efe83329ba674864a4bdc14dc81d2fd86a7296f019a9877`

| Target cohort | p95 passes | Median p50 service rate | Lowest rate at p95 interval | Slowest p95 interval |
| ---: | ---: | ---: | ---: | ---: |
| 32 fps | 32/36 | 32.03 fps | 31.76 fps | 31,479 µs |

| ID | Scene | Target | Render p50/p95 (µs) | Interval p50/p95 (µs) | p95 target |
| ---: | --- | ---: | ---: | ---: | :---: |
| 104 | retro32-ultraviolet-cross-current | 32 | 31,218/31,227 | 31,225/31,234 | PASS |
| 105 | retro32-pixel-rainbow | 32 | 31,200/31,204 | 31,206/31,211 | PASS |
| 106 | retro32-diamond-sun | 32 | 31,252/31,264 | 31,259/31,270 | MISS |
| 107 | retro32-sawtooth-ribbons | 32 | 31,169/31,181 | 31,175/31,188 | PASS |
| 108 | retro32-bitplane-loom | 32 | 31,214/31,223 | 31,220/31,230 | PASS |
| 109 | retro32-cobalt-stair-raster | 32 | 31,215/31,223 | 31,221/31,230 | PASS |
| 110 | retro32-acid-honeycomb | 32 | 31,208/31,219 | 31,215/31,225 | PASS |
| 111 | retro32-ember-barber-pole | 32 | 31,200/31,205 | 31,206/31,211 | PASS |
| 112 | retro32-aqua-interference | 32 | 31,187/31,194 | 31,193/31,200 | PASS |
| 113 | retro32-rose-phase-raster | 32 | 31,231/31,239 | 31,237/31,245 | PASS |
| 114 | retro32-lemon-checkerflow | 32 | 31,177/31,186 | 31,183/31,193 | PASS |
| 115 | retro32-violet-zipper | 32 | 31,200/31,204 | 31,207/31,210 | PASS |
| 116 | retro32-polar-pinwheel | 32 | 31,236/31,237 | 31,242/31,244 | PASS |
| 117 | retro32-forest-steps | 32 | 31,213/31,223 | 31,219/31,230 | PASS |
| 118 | retro32-crimson-xray | 32 | 31,250/31,262 | 31,256/31,268 | MISS |
| 119 | retro32-glacier-grids | 32 | 31,209/31,220 | 31,215/31,225 | PASS |
| 120 | retro32-solar-raster-fan | 32 | 31,219/31,229 | 31,225/31,235 | PASS |
| 121 | retro32-cyan-scan-weft | 32 | 31,171/31,185 | 31,178/31,191 | PASS |
| 122 | retro32-opal-staircase | 32 | 31,195/31,197 | 31,201/31,203 | PASS |
| 123 | retro32-scarlet-bitfan | 32 | 31,204/31,218 | 31,211/31,224 | PASS |
| 124 | retro32-amber-lattice | 32 | 31,201/31,205 | 31,207/31,212 | PASS |
| 125 | retro32-mirror-lake | 32 | 31,236/31,238 | 31,243/31,244 | PASS |
| 126 | retro32-sapphire-grain | 32 | 31,212/31,223 | 31,219/31,230 | PASS |
| 127 | retro32-opal-moire | 32 | 31,219/31,229 | 31,225/31,235 | PASS |
| 128 | retro32-magenta-phase-lattice | 32 | 31,220/31,229 | 31,226/31,235 | PASS |
| 129 | retro32-sea-glass | 32 | 31,172/31,185 | 31,179/31,191 | PASS |
| 130 | retro32-citrine-pillars | 32 | 31,202/31,205 | 31,208/31,212 | PASS |
| 131 | retro32-blacklight-checker | 32 | 31,236/31,238 | 31,242/31,244 | PASS |
| 132 | retro32-split-prism | 32 | 31,200/31,204 | 31,206/31,211 | PASS |
| 133 | retro32-shattered-halo | 32 | 31,254/31,263 | 31,260/31,269 | MISS |
| 134 | retro32-frost-lace | 32 | 31,209/31,220 | 31,215/31,226 | PASS |
| 135 | retro32-redshift | 32 | 31,472/31,473 | 31,479/31,479 | MISS |
| 136 | retro32-arctic-bitplane-veil | 32 | 31,218/31,229 | 31,224/31,235 | PASS |
| 137 | retro32-candy-fractures | 32 | 31,213/31,223 | 31,219/31,230 | PASS |
| 138 | retro32-emerald-fanfold | 32 | 31,180/31,185 | 31,187/31,192 | PASS |
| 139 | retro32-midnight-scanlines | 32 | 31,236/31,238 | 31,243/31,244 | PASS |

Raw serial samples are in `serial-rx.bin` in the capture directory; `scenes.csv` and `summary.json` provide the per-scene and aggregate results.
