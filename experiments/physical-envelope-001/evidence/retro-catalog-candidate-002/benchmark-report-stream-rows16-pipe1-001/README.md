# Retro catalog physical benchmark

Native 320×240 RGB565, row-16 ping-pong DMA, transfer `stream`, pipe 1; three repetitions of 40 timed frames per scene.
With pipe 1, the next frame's first tile renders while the previous frame's final DMA drains; "render" then excludes that final drain, and the interval is the authoritative frame-service time.
Frame interval includes a cooperative task yield, not a forced 1 ms sleep. It measures completed-frame service, not optical scanout.

Firmware SHA-256: `9b9bfb77c28b168262cbb149680138cb45eeecaada358bb8e5ecd84d560ead6c`  
Source digest: `6ff500db40d3b4e62cc4a42cbd60146606fd905acca4945bd820a24c4563403d`  
Serial evidence SHA-256: `f0cb43d75eb6d43c73d915cabbdfac26a262cdad18fa8e1deed9e186d272300e`

| Target cohort | p95 passes | Median p50 service rate | Lowest rate at p95 interval | Slowest p95 interval |
| ---: | ---: | ---: | ---: | ---: |
| 24 fps | 16/16 | 32.50 fps | 32.49 fps | 30,774 µs |
| 30 fps | 16/16 | 32.50 fps | 32.49 fps | 30,774 µs |
| 18 fps | 36/36 | 32.50 fps | 32.49 fps | 30,774 µs |
| 26 fps | 36/36 | 32.50 fps | 32.49 fps | 30,774 µs |
| 32 fps | 36/36 | 32.50 fps | 32.49 fps | 30,774 µs |

| ID | Scene | Target | Render p50/p95 (µs) | Interval p50/p95 (µs) | p95 target |
| ---: | --- | ---: | ---: | ---: | :---: |
| 0 | violet-plasma | 24 | 30,759/30,767 | 30,766/30,773 | PASS |
| 1 | prism-moire | 24 | 30,759/30,767 | 30,766/30,773 | PASS |
| 2 | orbit-moire | 24 | 30,758/30,765 | 30,764/30,772 | PASS |
| 3 | four-plane-garden | 24 | 30,759/30,767 | 30,766/30,774 | PASS |
| 4 | cobalt-vectorwell | 24 | 30,757/30,763 | 30,763/30,769 | PASS |
| 5 | amber-tide | 24 | 30,759/30,767 | 30,765/30,773 | PASS |
| 6 | bitplane-current | 24 | 30,759/30,768 | 30,766/30,773 | PASS |
| 7 | rgb-memory | 24 | 30,759/30,762 | 30,765/30,770 | PASS |
| 8 | prism-plasma | 24 | 30,760/30,767 | 30,766/30,774 | PASS |
| 9 | lattice-moire | 24 | 30,759/30,767 | 30,766/30,773 | PASS |
| 10 | diamond-ripple | 24 | 30,760/30,767 | 30,766/30,773 | PASS |
| 11 | rgb222-spectrum | 24 | 30,759/30,767 | 30,766/30,773 | PASS |
| 12 | argb-mask-bloom | 24 | 30,759/30,768 | 30,766/30,773 | PASS |
| 13 | aurora-curtains | 24 | 30,759/30,767 | 30,766/30,773 | PASS |
| 14 | diamond-rayfield | 24 | 30,759/30,767 | 30,765/30,774 | PASS |
| 15 | bitplane-mosaic | 24 | 30,759/30,767 | 30,766/30,773 | PASS |
| 16 | violet-meridians | 30 | 30,760/30,767 | 30,766/30,774 | PASS |
| 17 | aurora-sweep | 30 | 30,760/30,767 | 30,766/30,774 | PASS |
| 18 | lemniscate | 30 | 30,760/30,767 | 30,766/30,773 | PASS |
| 19 | vector-gate | 30 | 30,759/30,767 | 30,766/30,774 | PASS |
| 20 | copper-rasters | 30 | 30,759/30,767 | 30,766/30,774 | PASS |
| 21 | chevron-loom | 30 | 30,759/30,767 | 30,766/30,774 | PASS |
| 22 | moire-shards | 30 | 30,760/30,767 | 30,766/30,774 | PASS |
| 23 | binary-silk | 30 | 30,760/30,767 | 30,766/30,774 | PASS |
| 24 | pearl-current | 30 | 30,759/30,767 | 30,766/30,774 | PASS |
| 25 | sunset-comet | 30 | 30,759/30,767 | 30,766/30,774 | PASS |
| 26 | raster-cathedral | 30 | 30,760/30,767 | 30,766/30,774 | PASS |
| 27 | tidal-mosaic | 30 | 30,759/30,767 | 30,766/30,773 | PASS |
| 28 | emerald-shear | 30 | 30,759/30,767 | 30,766/30,773 | PASS |
| 29 | binary-halo | 30 | 30,759/30,767 | 30,766/30,774 | PASS |
| 30 | prism-ribbons | 30 | 30,759/30,767 | 30,766/30,774 | PASS |
| 31 | blue-shift | 30 | 30,759/30,767 | 30,766/30,774 | PASS |
| 32 | retro18-four-wave-plasma | 18 | 30,760/30,767 | 30,766/30,774 | PASS |
| 33 | retro18-diagonal-moire | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 34 | retro18-twin-orbits | 18 | 30,759/30,762 | 30,765/30,768 | PASS |
| 35 | retro18-bowed-rasters | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 36 | retro18-cross-vector | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 37 | retro18-checker-warp | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 38 | retro18-hex-lattice | 18 | 30,760/30,767 | 30,766/30,774 | PASS |
| 39 | retro18-bitplane-current | 18 | 30,759/30,768 | 30,766/30,774 | PASS |
| 40 | retro18-prism-caustics | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 41 | retro18-cellular-cameos | 18 | 30,758/30,764 | 30,765/30,771 | PASS |
| 42 | retro18-spiro-weave | 18 | 30,760/30,767 | 30,766/30,774 | PASS |
| 43 | retro18-lagoon-strata | 18 | 30,760/30,767 | 30,766/30,773 | PASS |
| 44 | retro18-binary-caustic | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 45 | retro18-bit-river | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 46 | retro18-cell-lattice | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 47 | retro18-raster-waterfall | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 48 | retro18-magnetic-ribbons | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 49 | retro18-spectral-curtains | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 50 | retro18-ordered-dither | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 51 | retro18-broken-chevron | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 52 | retro18-lattice-drift | 18 | 30,760/30,767 | 30,766/30,774 | PASS |
| 53 | retro18-shadow-waves | 18 | 30,759/30,768 | 30,766/30,773 | PASS |
| 54 | retro18-woven-twill | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 55 | retro18-folded-interference | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 56 | retro18-prism-beams | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 57 | retro18-rolling-wave | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 58 | retro18-rgb222-raster | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 59 | retro18-liquid-strata | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 60 | retro18-orbiting-cells | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 61 | retro18-color-echo | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 62 | retro18-tidal-terraces | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 63 | retro18-oceanic-weft | 18 | 30,759/30,767 | 30,766/30,773 | PASS |
| 64 | retro18-cross-shear | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 65 | retro18-colored-scanweave | 18 | 30,760/30,767 | 30,766/30,774 | PASS |
| 66 | retro18-interference-dust | 18 | 30,760/30,767 | 30,766/30,774 | PASS |
| 67 | retro18-prism-curtains | 18 | 30,759/30,767 | 30,766/30,774 | PASS |
| 68 | retro26-violet-pulse | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 69 | retro26-amber-crossfield | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 70 | retro26-blue-loom | 26 | 30,759/30,767 | 30,766/30,773 | PASS |
| 71 | retro26-ruby-diamond | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 72 | retro26-aurora-fold | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 73 | retro26-prism-bloom | 26 | 30,759/30,767 | 30,766/30,773 | PASS |
| 74 | retro26-copper-saw | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 75 | retro26-binary-parallax | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 76 | retro26-pixel-cellular | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 77 | retro26-bayer-shimmer | 26 | 30,760/30,767 | 30,766/30,773 | PASS |
| 78 | retro26-cyan-garden | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 79 | retro26-mosaic-current | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 80 | retro26-noise-atlas | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 81 | retro26-ripple-grid | 26 | 30,759/30,768 | 30,766/30,773 | PASS |
| 82 | retro26-arctic-weave | 26 | 30,759/30,767 | 30,766/30,773 | PASS |
| 83 | retro26-magenta-steps | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 84 | retro26-raster-spectrum | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 85 | retro26-rainbow-staircase | 26 | 30,760/30,767 | 30,766/30,773 | PASS |
| 86 | retro26-prism-oscillator | 26 | 30,760/30,767 | 30,766/30,773 | PASS |
| 87 | retro26-amethyst-lattice | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 88 | retro26-walsh-wire | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 89 | retro26-dune-fold | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 90 | retro26-scanline-displace | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 91 | retro26-fireglass | 26 | 30,759/30,767 | 30,766/30,773 | PASS |
| 92 | retro26-tidal-glass | 26 | 30,759/30,767 | 30,766/30,773 | PASS |
| 93 | retro26-phosphor-rows | 26 | 30,760/30,767 | 30,766/30,773 | PASS |
| 94 | retro26-pinwheel | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 95 | retro26-glass-dunes | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 96 | retro26-binary-pulse | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 97 | retro26-tessellate | 26 | 30,759/30,767 | 30,766/30,774 | PASS |
| 98 | retro26-cellular-multiply | 26 | 30,759/30,767 | 30,766/30,773 | PASS |
| 99 | retro26-silk-cross | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 100 | retro26-opal-foil | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 101 | retro26-grain-cloud | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 102 | retro26-staggered-bars | 26 | 30,760/30,767 | 30,766/30,774 | PASS |
| 103 | retro26-chromatic-wake | 26 | 30,759/30,767 | 30,766/30,773 | PASS |
| 104 | retro32-ultraviolet-cross-current | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 105 | retro32-pixel-rainbow | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 106 | retro32-diamond-sun | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 107 | retro32-sawtooth-ribbons | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 108 | retro32-bitplane-loom | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 109 | retro32-cobalt-stair-raster | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 110 | retro32-acid-honeycomb | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 111 | retro32-ember-barber-pole | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 112 | retro32-aqua-interference | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 113 | retro32-rose-phase-raster | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 114 | retro32-lemon-checkerflow | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 115 | retro32-violet-zipper | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 116 | retro32-polar-pinwheel | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 117 | retro32-forest-steps | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 118 | retro32-crimson-xray | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 119 | retro32-glacier-grids | 32 | 30,760/30,767 | 30,766/30,773 | PASS |
| 120 | retro32-solar-raster-fan | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 121 | retro32-cyan-scan-weft | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 122 | retro32-opal-staircase | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 123 | retro32-scarlet-bitfan | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 124 | retro32-amber-lattice | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 125 | retro32-mirror-lake | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 126 | retro32-sapphire-grain | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 127 | retro32-opal-moire | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 128 | retro32-magenta-phase-lattice | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 129 | retro32-sea-glass | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 130 | retro32-citrine-pillars | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 131 | retro32-blacklight-checker | 32 | 30,760/30,767 | 30,766/30,773 | PASS |
| 132 | retro32-split-prism | 32 | 30,760/30,767 | 30,766/30,774 | PASS |
| 133 | retro32-shattered-halo | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 134 | retro32-frost-lace | 32 | 30,759/30,767 | 30,766/30,773 | PASS |
| 135 | retro32-redshift | 32 | 30,763/30,767 | 30,770/30,774 | PASS |
| 136 | retro32-arctic-bitplane-veil | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 137 | retro32-candy-fractures | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 138 | retro32-emerald-fanfold | 32 | 30,759/30,767 | 30,766/30,774 | PASS |
| 139 | retro32-midnight-scanlines | 32 | 30,759/30,767 | 30,766/30,774 | PASS |

Raw serial samples are in `serial-rx.bin` in the capture directory; `scenes.csv` and `summary.json` provide the per-scene and aggregate results.
