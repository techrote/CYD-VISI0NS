# Richer comparison lineup: native host references

These 114 images are host renders at tick 17. Every source PNG and RGB565 dump is native 320×240. 
The atlas is a thumbnail contact sheet. FPS labels are intended targets; no board timing is claimed here.

![Host contact sheet](atlas-114-host.png)

`frames.csv` records source pack, local ID, scene name, target and frame hash. 
`frames-manifest.json` adds exact SHA-256 values for all raw RGB565 and PNG references.

The integration check compares the 72 HQ scenes with their original pack functions at ticks 17 and 120, 
checks names/targets, exact 4/8/16-row rendering for all scenes, and motion for the 36 new scenes.

| ID | Scene | Pack | Target FPS | Frame 17 |
| ---: | --- | --- | ---: | --- |
| 0 | [silk-lagoon](id000-silk-lagoon-frame17.png) | richer-fields | 30 | `b22e8de4` |
| 1 | [iridescent-chevron](id001-iridescent-chevron-frame17.png) | richer-fields | 30 | `4cc64bae` |
| 2 | [velvet-caustics](id002-velvet-caustics-frame17.png) | richer-fields | 30 | `7e29a380` |
| 3 | [woven-titanium](id003-woven-titanium-frame17.png) | richer-fields | 30 | `7e6a2dd0` |
| 4 | [prism-macrocells](id004-prism-macrocells-frame17.png) | richer-fields | 30 | `1070e6df` |
| 5 | [lenticular-folds](id005-lenticular-folds-frame17.png) | richer-fields | 30 | `3f419f8f` |
| 6 | [contour-aurora](id006-contour-aurora-frame17.png) | richer-fields | 30 | `6239f61c` |
| 7 | [diamond-veins](id007-diamond-veins-frame17.png) | richer-fields | 30 | `142497d2` |
| 8 | [liquid-tartan](id008-liquid-tartan-frame17.png) | richer-fields | 30 | `f64f9303` |
| 9 | [aperture-spiral](id009-aperture-spiral-frame17.png) | richer-fields | 30 | `c2d4f581` |
| 10 | [concentric-membrane](id010-concentric-membrane-frame17.png) | richer-fields | 30 | `8ff97081` |
| 11 | [phase-crystals](id011-phase-crystals-frame17.png) | richer-fields | 30 | `6998fd3c` |
| 12 | [ribbon-garden](id012-ribbon-garden-frame17.png) | richer-fields | 30 | `303064b9` |
| 13 | [magnetic-weave](id013-magnetic-weave-frame17.png) | richer-fields | 30 | `a9c72240` |
| 14 | [relief-chrome](id014-relief-chrome-frame17.png) | richer-fields | 30 | `206d0efe` |
| 15 | [opal-dunes](id015-opal-dunes-frame17.png) | richer-fields | 30 | `c85736e8` |
| 16 | [ember-brocade](id016-ember-brocade-frame17.png) | richer-fields | 30 | `9e107809` |
| 17 | [chromatic-petals](id017-chromatic-petals-frame17.png) | richer-fields | 30 | `b309db38` |
| 18 | [liquid-glass](id018-liquid-glass-frame17.png) | richer-surfaces | 30 | `d4599578` |
| 19 | [abyss-caustics](id019-abyss-caustics-frame17.png) | richer-surfaces | 30 | `ae9c8f63` |
| 20 | [opal-silk](id020-opal-silk-frame17.png) | richer-surfaces | 30 | `8bec44c7` |
| 21 | [molten-chrome](id021-molten-chrome-frame17.png) | richer-surfaces | 30 | `d42e3763` |
| 22 | [petrol-marble](id022-petrol-marble-frame17.png) | richer-surfaces | 30 | `a4d74dd5` |
| 23 | [cobalt-eddies](id023-cobalt-eddies-frame17.png) | richer-surfaces | 30 | `9ff3840a` |
| 24 | [aurora-volume](id024-aurora-volume-frame17.png) | richer-surfaces | 30 | `6e1b57cc` |
| 25 | [jade-cells](id025-jade-cells-frame17.png) | richer-surfaces | 30 | `2eb2dc21` |
| 26 | [ember-continents](id026-ember-continents-frame17.png) | richer-surfaces | 30 | `47d58fe8` |
| 27 | [glacial-fracture](id027-glacial-fracture-frame17.png) | richer-surfaces | 30 | `1f265c70` |
| 28 | [velvet-smoke](id028-velvet-smoke-frame17.png) | richer-surfaces | 30 | `fe3aa548` |
| 29 | [steam-organza](id029-steam-organza-frame17.png) | richer-surfaces | 30 | `24dcb62b` |
| 30 | [copper-braid](id030-copper-braid-frame17.png) | richer-surfaces | 30 | `c55f4419` |
| 31 | [mercury-tide](id031-mercury-tide-frame17.png) | richer-surfaces | 30 | `1980a9c4` |
| 32 | [pearl-shell](id032-pearl-shell-frame17.png) | richer-surfaces | 30 | `779d659b` |
| 33 | [acid-pools](id033-acid-pools-frame17.png) | richer-surfaces | 30 | `dea99225` |
| 34 | [solar-convection](id034-solar-convection-frame17.png) | richer-surfaces | 30 | `34f65c55` |
| 35 | [biolum-current](id035-biolum-current-frame17.png) | richer-surfaces | 30 | `8c1a1ed4` |
| 36 | [hq30-silk-plasma](id036-hq30-silk-plasma-frame17.png) | hq30 | 30 | `734ffc93` |
| 37 | [hq30-polar-tunnel](id037-hq30-polar-tunnel-frame17.png) | hq30 | 30 | `5596a311` |
| 38 | [hq30-zone-plate-duo](id038-hq30-zone-plate-duo-frame17.png) | hq30 | 30 | `525f1826` |
| 39 | [hq30-starburst-sunset](id039-hq30-starburst-sunset-frame17.png) | hq30 | 30 | `73611a86` |
| 40 | [hq30-kaleido-bloom](id040-hq30-kaleido-bloom-frame17.png) | hq30 | 30 | `8d43ca8f` |
| 41 | [hq30-spiral-arms](id041-hq30-spiral-arms-frame17.png) | hq30 | 30 | `58dfd95b` |
| 42 | [hq30-synthwave-grid](id042-hq30-synthwave-grid-frame17.png) | hq30 | 30 | `c3307440` |
| 43 | [hq30-copper-cascade](id043-hq30-copper-cascade-frame17.png) | hq30 | 30 | `56f750fa` |
| 44 | [hq30-roto-checker](id044-hq30-roto-checker-frame17.png) | hq30 | 30 | `2525f9d8` |
| 45 | [hq30-roto-plasma](id045-hq30-roto-plasma-frame17.png) | hq30 | 30 | `b5dec727` |
| 46 | [hq30-dot-matrix-wave](id046-hq30-dot-matrix-wave-frame17.png) | hq30 | 30 | `750c4895` |
| 47 | [hq30-parallax-stars](id047-hq30-parallax-stars-frame17.png) | hq30 | 30 | `bc0f850f` |
| 48 | [hq30-caustic-light](id048-hq30-caustic-light-frame17.png) | hq30 | 30 | `bc6a9f90` |
| 49 | [hq30-aurora-ribbons](id049-hq30-aurora-ribbons-frame17.png) | hq30 | 30 | `3879a572` |
| 50 | [hq30-metaball-trio](id050-hq30-metaball-trio-frame17.png) | hq30 | 30 | `bfbba625` |
| 51 | [hq30-tri-grating](id051-hq30-tri-grating-frame17.png) | hq30 | 30 | `d3df9045` |
| 52 | [hq30-ripple-pool](id052-hq30-ripple-pool-frame17.png) | hq30 | 30 | `9a7c484f` |
| 53 | [hq30-vortex-swirl](id053-hq30-vortex-swirl-frame17.png) | hq30 | 30 | `cb2da122` |
| 54 | [hq30-warp-flow](id054-hq30-warp-flow-frame17.png) | hq30 | 30 | `a186f9a9` |
| 55 | [hq30-lissajous-glow](id055-hq30-lissajous-glow-frame17.png) | hq30 | 30 | `42eecc59` |
| 56 | [hq30-beat-rings](id056-hq30-beat-rings-frame17.png) | hq30 | 30 | `d61061c4` |
| 57 | [hq30-noise-cosmos](id057-hq30-noise-cosmos-frame17.png) | hq30 | 30 | `aa386efd` |
| 58 | [hq30-chevron-flow](id058-hq30-chevron-flow-frame17.png) | hq30 | 30 | `3fd1f33b` |
| 59 | [hq30-orbit-glints](id059-hq30-orbit-glints-frame17.png) | hq30 | 30 | `f9ae56b3` |
| 60 | [hq16-planet-earth](id060-hq16-planet-earth-frame17.png) | hq16 | 16 | `7c841fa0` |
| 61 | [hq16-gas-giant](id061-hq16-gas-giant-frame17.png) | hq16 | 16 | `83d82317` |
| 62 | [hq16-metaball-lava](id062-hq16-metaball-lava-frame17.png) | hq16 | 16 | `d1dbfbdd` |
| 63 | [hq16-brick-tunnel](id063-hq16-brick-tunnel-frame17.png) | hq16 | 16 | `a796b04a` |
| 64 | [hq16-cloud-flight](id064-hq16-cloud-flight-frame17.png) | hq16 | 16 | `599f9915` |
| 65 | [hq16-ink-marble](id065-hq16-ink-marble-frame17.png) | hq16 | 16 | `9f2ac126` |
| 66 | [hq16-julia-drift](id066-hq16-julia-drift-frame17.png) | hq16 | 16 | `dbd5f118` |
| 67 | [hq16-glass-orbs](id067-hq16-glass-orbs-frame17.png) | hq16 | 16 | `601bf696` |
| 68 | [hq16-kaleido-texture](id068-hq16-kaleido-texture-frame17.png) | hq16 | 16 | `182cc1e2` |
| 69 | [hq16-chromatic-zones](id069-hq16-chromatic-zones-frame17.png) | hq16 | 16 | `99e04223` |
| 70 | [hq16-warp-starfield](id070-hq16-warp-starfield-frame17.png) | hq16 | 16 | `5b319f95` |
| 71 | [hq16-aurora-hq](id071-hq16-aurora-hq-frame17.png) | hq16 | 16 | `2eba95b3` |
| 72 | [hq16-ocean-sunset](id072-hq16-ocean-sunset-frame17.png) | hq16 | 16 | `35f4ff8f` |
| 73 | [hq16-synthwave-hq](id073-hq16-synthwave-hq-frame17.png) | hq16 | 16 | `c6a0a82d` |
| 74 | [hq16-plasma-ball](id074-hq16-plasma-ball-frame17.png) | hq16 | 16 | `dd75eabe` |
| 75 | [hq16-fire-noise](id075-hq16-fire-noise-frame17.png) | hq16 | 16 | `39a3d2bf` |
| 76 | [hq16-caustics-rgb](id076-hq16-caustics-rgb-frame17.png) | hq16 | 16 | `743a2386` |
| 77 | [hq16-interference-rgb](id077-hq16-interference-rgb-frame17.png) | hq16 | 16 | `9de01700` |
| 78 | [hq16-twist-tunnel](id078-hq16-twist-tunnel-frame17.png) | hq16 | 16 | `89288069` |
| 79 | [hq16-voronoi-glass](id079-hq16-voronoi-glass-frame17.png) | hq16 | 16 | `d9809aa2` |
| 80 | [hq16-ripple-rain](id080-hq16-ripple-rain-frame17.png) | hq16 | 16 | `4c3299fb` |
| 81 | [hq16-dna-helix](id081-hq16-dna-helix-frame17.png) | hq16 | 16 | `8d99592e` |
| 82 | [hq16-nebula-hq](id082-hq16-nebula-hq-frame17.png) | hq16 | 16 | `b31e6a92` |
| 83 | [hq16-hologram-rings](id083-hq16-hologram-rings-frame17.png) | hq16 | 16 | `0d59e9df` |
| 84 | [hq32-sunflower-spiral](id084-hq32-sunflower-spiral-frame17.png) | hq32 | 32 | `8aeee5c6` |
| 85 | [hq32-twin-plane](id085-hq32-twin-plane-frame17.png) | hq32 | 32 | `5c211af8` |
| 86 | [hq32-lens-ripple-grid](id086-hq32-lens-ripple-grid-frame17.png) | hq32 | 32 | `58c071cc` |
| 87 | [hq32-neon-hexagons](id087-hq32-neon-hexagons-frame17.png) | hq32 | 32 | `eee31a0a` |
| 88 | [hq32-tartan-weave](id088-hq32-tartan-weave-frame17.png) | hq32 | 32 | `b1dbb220` |
| 89 | [hq32-bubble-rise](id089-hq32-bubble-rise-frame17.png) | hq32 | 32 | `8e21b949` |
| 90 | [hq32-neon-ring-tunnel](id090-hq32-neon-ring-tunnel-frame17.png) | hq32 | 32 | `c2390b50` |
| 91 | [hq32-star-pulse](id091-hq32-star-pulse-frame17.png) | hq32 | 32 | `6c09890a` |
| 92 | [hq32-rainbow-wobble](id092-hq32-rainbow-wobble-frame17.png) | hq32 | 32 | `c49b04ad` |
| 93 | [hq32-mandala](id093-hq32-mandala-frame17.png) | hq32 | 32 | `f8c19680` |
| 94 | [hq32-lake-reflection](id094-hq32-lake-reflection-frame17.png) | hq32 | 32 | `21f1b1db` |
| 95 | [hq32-checker-twister](id095-hq32-checker-twister-frame17.png) | hq32 | 32 | `c37d96d3` |
| 96 | [hq32-diamond-rings](id096-hq32-diamond-rings-frame17.png) | hq32 | 32 | `c0cf2dad` |
| 97 | [hq32-spark-grid](id097-hq32-spark-grid-frame17.png) | hq32 | 32 | `c66ecfb7` |
| 98 | [hq32-desert-dunes](id098-hq32-desert-dunes-frame17.png) | hq32 | 32 | `42d1cdce` |
| 99 | [hq32-wave-layers](id099-hq32-wave-layers-frame17.png) | hq32 | 32 | `f031ff6c` |
| 100 | [hq32-polar-checker](id100-hq32-polar-checker-frame17.png) | hq32 | 32 | `c63d6c13` |
| 101 | [hq32-smoke-wisps](id101-hq32-smoke-wisps-frame17.png) | hq32 | 32 | `fa535cf1` |
| 102 | [hq32-digital-rain](id102-hq32-digital-rain-frame17.png) | hq32 | 32 | `f4cae288` |
| 103 | [hq32-mirror-tiles](id103-hq32-mirror-tiles-frame17.png) | hq32 | 32 | `5b42a369` |
| 104 | [hq32-gravity-lens](id104-hq32-gravity-lens-frame17.png) | hq32 | 32 | `f43ea996` |
| 105 | [hq32-radar-sweep](id105-hq32-radar-sweep-frame17.png) | hq32 | 32 | `12fd409d` |
| 106 | [hq32-silk-ribbons](id106-hq32-silk-ribbons-frame17.png) | hq32 | 32 | `37e3e6de` |
| 107 | [hq32-swirl-stripes](id107-hq32-swirl-stripes-frame17.png) | hq32 | 32 | `faab96e7` |
| 108 | [aurora-throne](id108-aurora-throne-frame17.png) | claude-hq30-derivative | 30 | `5ad9a375` |
| 109 | [ecliptic-crown](id109-ecliptic-crown-frame17.png) | claude-hq30-derivative | 30 | `989e6768` |
| 110 | [ringed-world](id110-ringed-world-frame17.png) | claude-hq16-derivative | 16 | `6d530e13` |
| 111 | [supercell-strike](id111-supercell-strike-frame17.png) | claude-hq16-derivative | 16 | `52404e24` |
| 112 | [lensing-crown](id112-lensing-crown-frame17.png) | claude-hq32-derivative | 32 | `3b7ec230` |
| 113 | [silkstorm-vortex](id113-silkstorm-vortex-frame17.png) | claude-hq32-derivative | 32 | `41021bae` |
