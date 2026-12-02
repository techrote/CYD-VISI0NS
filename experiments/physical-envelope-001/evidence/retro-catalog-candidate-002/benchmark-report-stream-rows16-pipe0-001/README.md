# Retro catalog physical benchmark

Native 320×240 RGB565, row-16 ping-pong DMA, transfer `stream`, pipe 0; three repetitions of 40 timed frames per scene.
Render time includes the final DMA drain.
Frame interval includes a cooperative task yield, not a forced 1 ms sleep. It measures completed-frame service, not optical scanout.

Firmware SHA-256: `9b9bfb77c28b168262cbb149680138cb45eeecaada358bb8e5ecd84d560ead6c`  
Source digest: `6ff500db40d3b4e62cc4a42cbd60146606fd905acca4945bd820a24c4563403d`  
Serial evidence SHA-256: `29633cb5a53289cfbb40e8380a162765d539f77fc38e44ad95c90307628e2d23`

| Target cohort | p95 passes | Median p50 service rate | Lowest rate at p95 interval | Slowest p95 interval |
| ---: | ---: | ---: | ---: | ---: |
| 32 fps | 5/36 | 31.87 fps | 31.70 fps | 31,543 µs |

| ID | Scene | Target | Render p50/p95 (µs) | Interval p50/p95 (µs) | p95 target |
| ---: | --- | ---: | ---: | ---: | :---: |
| 104 | retro32-ultraviolet-cross-current | 32 | 31,383/31,385 | 31,389/31,395 | MISS |
| 105 | retro32-pixel-rainbow | 32 | 31,298/31,299 | 31,304/31,305 | MISS |
| 106 | retro32-diamond-sun | 32 | 31,533/31,537 | 31,539/31,543 | MISS |
| 107 | retro32-sawtooth-ribbons | 32 | 31,185/31,195 | 31,191/31,201 | PASS |
| 108 | retro32-bitplane-loom | 32 | 31,361/31,370 | 31,368/31,376 | MISS |
| 109 | retro32-cobalt-stair-raster | 32 | 31,361/31,370 | 31,368/31,376 | MISS |
| 110 | retro32-acid-honeycomb | 32 | 31,340/31,343 | 31,346/31,348 | MISS |
| 111 | retro32-ember-barber-pole | 32 | 31,293/31,298 | 31,301/31,305 | MISS |
| 112 | retro32-aqua-interference | 32 | 31,254/31,256 | 31,260/31,262 | MISS |
| 113 | retro32-rose-phase-raster | 32 | 31,425/31,433 | 31,432/31,439 | MISS |
| 114 | retro32-lemon-checkerflow | 32 | 31,229/31,240 | 31,236/31,246 | PASS |
| 115 | retro32-violet-zipper | 32 | 31,297/31,298 | 31,303/31,304 | MISS |
| 116 | retro32-polar-pinwheel | 32 | 31,447/31,454 | 31,453/31,460 | MISS |
| 117 | retro32-forest-steps | 32 | 31,362/31,370 | 31,368/31,376 | MISS |
| 118 | retro32-crimson-xray | 32 | 31,510/31,518 | 31,517/31,524 | MISS |
| 119 | retro32-glacier-grids | 32 | 31,340/31,343 | 31,346/31,348 | MISS |
| 120 | retro32-solar-raster-fan | 32 | 31,384/31,390 | 31,390/31,396 | MISS |
| 121 | retro32-cyan-scan-weft | 32 | 31,212/31,214 | 31,217/31,220 | PASS |
| 122 | retro32-opal-staircase | 32 | 31,276/31,280 | 31,282/31,290 | MISS |
| 123 | retro32-scarlet-bitfan | 32 | 31,341/31,342 | 31,347/31,349 | MISS |
| 124 | retro32-amber-lattice | 32 | 31,318/31,320 | 31,325/31,326 | MISS |
| 125 | retro32-mirror-lake | 32 | 31,448/31,453 | 31,454/31,459 | MISS |
| 126 | retro32-sapphire-grain | 32 | 31,361/31,369 | 31,368/31,376 | MISS |
| 127 | retro32-opal-moire | 32 | 31,383/31,384 | 31,389/31,394 | MISS |
| 128 | retro32-magenta-phase-lattice | 32 | 31,383/31,388 | 31,389/31,394 | MISS |
| 129 | retro32-sea-glass | 32 | 31,210/31,214 | 31,215/31,220 | PASS |
| 130 | retro32-citrine-pillars | 32 | 31,319/31,324 | 31,325/31,330 | MISS |
| 131 | retro32-blacklight-checker | 32 | 31,447/31,448 | 31,453/31,454 | MISS |
| 132 | retro32-split-prism | 32 | 31,298/31,299 | 31,304/31,305 | MISS |
| 133 | retro32-shattered-halo | 32 | 31,533/31,536 | 31,539/31,543 | MISS |
| 134 | retro32-frost-lace | 32 | 31,341/31,343 | 31,347/31,349 | MISS |
| 135 | retro32-redshift | 32 | 31,377/31,384 | 31,383/31,391 | MISS |
| 136 | retro32-arctic-bitplane-veil | 32 | 31,384/31,389 | 31,390/31,398 | MISS |
| 137 | retro32-candy-fractures | 32 | 31,362/31,369 | 31,368/31,376 | MISS |
| 138 | retro32-emerald-fanfold | 32 | 31,230/31,237 | 31,236/31,243 | PASS |
| 139 | retro32-midnight-scanlines | 32 | 31,447/31,449 | 31,453/31,458 | MISS |

Raw serial samples are in `serial-rx.bin` in the capture directory; `scenes.csv` and `summary.json` provide the per-scene and aggregate results.
