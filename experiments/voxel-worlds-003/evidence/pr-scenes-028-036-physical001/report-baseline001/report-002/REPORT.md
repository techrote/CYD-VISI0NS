# PR28 / PR30–36 physical baseline

## Scope and identity

The historical benchmark image was clean source `7d9446cfb691287efe4ccadb7727d6bf0a9dd15c`, firmware-input tree `718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410`, app SHA-256 `0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4` (972,032 B; 600,832 B left in the 1,572,864 B OTA app slot). Build evidence: linked static RAM is 42,876 / 327,680 B; board status identifies ESP32-2432S028R-ILI9341 / ESP32-D0WD-V3, dual-core at 240 MHz, ILI9341 SPI at 40 MHz, 320×240 RGB565, no PSRAM. During capture, this app was running and selected VALID in OTA1 at 0x190000; its retained first-frame self-test had passed. The board now runs the later source-244 / image-a6 build, VALID in OTA0 at 0x10000. That current image is not measured here; every result below remains bound to the historical source-7d image above. The work measures all 24 added families and 72 presets, 96 measured samples per preset after a 30-frame warmup. Across the two separate profiles this is 144 cohorts and 13,824 timed samples; all 144 final software frame/state pairs match their exact native references.

The fixed-work series runs one simulation step per present, cap disabled, batch updates off, and ends at step 126. The ordinary series uses the live accumulator, 30 FPS cap and batch updates off; its actual step counts and software endpoint references are retained per case. These are separate workloads: do not read their FPS delta as an optimisation comparison.

## Ordinary playback by PR

Pooled average FPS uses all measured intervals for the PR. Preset range is the minimum and maximum of each of its nine preset averages. P95/P99 and worst interval use pooled raw intervals. A sample meets a target when its interval is no longer than the corresponding frame time: 50.000 ms for ≥20 FPS, 41.667 ms for ≥24 FPS, and 33.333 ms for ≥30 FPS.

| PR / pack | Samples | Pooled FPS | Preset avg range | Worst interval / min FPS | P95 / P99 | Min free heap | Min largest block | Max used / reserved arena | Min owner / worker stack HWM |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| PR28 Atlas | 864 | 11.00 | 9.04–12.47 | 117.41 ms / 8.52 | 109.96 / 114.41 ms | 123.7 KiB | 84.0 KiB | 99.0 / 99.0 KiB | 3.9 / 3.0 KiB |
| PR30 Strata | 864 | 11.18 | 9.91–11.91 | 106.54 ms / 9.39 | 102.20 / 104.11 ms | 123.7 KiB | 84.0 KiB | 99.0 / 99.0 KiB | 3.9 / 3.0 KiB |
| PR31 Volume | 864 | 5.62 | 4.30–7.09 | 237.60 ms / 4.21 | 232.10 / 236.36 ms | 123.6 KiB | 84.0 KiB | 99.0 / 99.0 KiB | 3.9 / 3.0 KiB |
| PR32 Kinetic | 864 | 6.98 | 5.95–8.17 | 172.06 ms / 5.81 | 168.03 / 170.23 ms | 123.6 KiB | 84.0 KiB | 99.0 / 99.0 KiB | 3.9 / 3.0 KiB |
| PR33 Aether | 864 | 10.91 | 9.87–11.49 | 104.40 ms / 9.58 | 101.10 / 103.22 ms | 123.2 KiB | 84.0 KiB | 96.2 / 99.0 KiB | 3.9 / 3.0 KiB |
| PR34 Hydrosphere | 864 | 6.23 | 5.04–6.92 | 200.10 ms / 5.00 | 198.90 / 199.36 ms | 123.5 KiB | 84.0 KiB | 91.0 / 99.0 KiB | 3.9 / 3.0 KiB |
| PR35 Nimbus | 864 | 6.12 | 5.52–6.64 | 189.06 ms / 5.29 | 181.28 / 188.04 ms | 123.2 KiB | 84.0 KiB | 98.5 / 99.0 KiB | 3.9 / 3.0 KiB |
| PR36 Radiance | 864 | 3.97 | 3.76–4.50 | 268.07 ms / 3.73 | 265.86 / 267.88 ms | 123.6 KiB | 84.0 KiB | 97.0 / 99.0 KiB | 3.9 / 3.0 KiB |

## Threshold observations and operating guidance

| PR / pack | ≥20 FPS samples (interval ≤50.000 ms) | ≥24 FPS samples (interval ≤41.667 ms) | ≥30 FPS samples (interval ≤33.333 ms) |
|---|---:|---:|---:|
| PR28 Atlas | 0/864 (0.0%) | 0/864 (0.0%) | 0/864 (0.0%) |
| PR30 Strata | 0/864 (0.0%) | 0/864 (0.0%) | 0/864 (0.0%) |
| PR31 Volume | 0/864 (0.0%) | 0/864 (0.0%) | 0/864 (0.0%) |
| PR32 Kinetic | 0/864 (0.0%) | 0/864 (0.0%) | 0/864 (0.0%) |
| PR33 Aether | 0/864 (0.0%) | 0/864 (0.0%) | 0/864 (0.0%) |
| PR34 Hydrosphere | 0/864 (0.0%) | 0/864 (0.0%) | 0/864 (0.0%) |
| PR35 Nimbus | 0/864 (0.0%) | 0/864 (0.0%) | 0/864 (0.0%) |
| PR36 Radiance | 0/864 (0.0%) | 0/864 (0.0%) | 0/864 (0.0%) |

Across all 6,912 ordinary samples, the totals meeting ≥20, ≥24 and ≥30 FPS are 0, 0 and 0. The quality-preserving next step is a matched physical comparison against the exact batched implementation that has already been host-tested, built and installed. Its physical performance relative to this baseline remains unmeasured, so no batching gain is claimed here. If that comparison still misses a target, consider lowering simulation update rate or render quality as explicit optional tradeoffs; lowering the display cap alone does not shorten render service. These 96-sample observations support per-preset choices, not a universal rating or long-duration guarantee. Across the 96-frame measured windows, the live accumulator supplied 27,648 steps, dropped 12,262 steps, and clamped 344.8 s of simulation time. Including warmup, whole-trace counters total 15,758 dropped steps and 441.8 s clamped. The 30 FPS display cap did not prevent accumulator drops in these workloads; verify motion coherence in any follow-up comparison.

## Fixed-work and ordinary per-preset detail

Fixed and ordinary measurements remain adjacent for lookup but are not directly comparable as equal-work timing. `fixed_steps` is the actual final App step. Ordinary actual endpoint step/hash proof is in the trace native oracle manifest.

| PR | Preset | Fixed FPS | Ordinary FPS | Ordinary P95/P99/max interval ms | Samples ≥20/≥24/≥30 FPS (intervals ≤50.000/≤41.667/≤33.333 ms; of 96) | Min free heap / largest block KiB |
|---:|---|---:|---:|---:|---:|---:|
| 28 | `atlas-celestial` P0 · Aurora Fjords | 19.234 | 9.550 | 107.050/107.241/107.241 | 0/0/0 of 96 | 123.7/84.0 |
| 28 | `atlas-celestial` P1 · Cinder Caldera | 21.740 | 12.469 | 81.056/81.120/81.120 | 0/0/0 of 96 | 123.7/84.0 |
| 28 | `atlas-celestial` P2 · Pale Ring Basin | 21.734 | 11.904 | 84.068/84.081/84.081 | 0/0/0 of 96 | 123.7/84.0 |
| 28 | `atlas-biomes` P0 · Coral Labyrinth | 18.870 | 9.041 | 115.359/117.406/117.406 | 0/0/0 of 96 | 123.7/84.0 |
| 28 | `atlas-biomes` P1 · Titan Garden | 21.740 | 12.077 | 85.053/85.263/85.263 | 0/0/0 of 96 | 123.7/84.0 |
| 28 | `atlas-biomes` P2 · Electric Badlands | 21.274 | 11.277 | 92.087/92.146/92.146 | 0/0/0 of 96 | 123.7/84.0 |
| 28 | `atlas-voyager` P0 · Terraced Eden | 21.268 | 11.310 | 89.088/89.336/89.336 | 0/0/0 of 96 | 123.7/84.0 |
| 28 | `atlas-voyager` P1 · Megalith Causeway | 21.274 | 11.245 | 89.127/89.160/89.160 | 0/0/0 of 96 | 123.7/84.0 |
| 28 | `atlas-voyager` P2 · Shardfall Pass | 20.834 | 11.169 | 90.163/90.221/90.221 | 0/0/0 of 96 | 123.7/84.0 |
| 30 | `strata-depths` P0 · Lapis Grotto | 21.278 | 11.786 | 86.929/87.168/87.168 | 0/0/0 of 96 | 123.7/84.0 |
| 30 | `strata-depths` P1 · Ember Vault | 21.288 | 11.832 | 87.056/87.319/87.319 | 0/0/0 of 96 | 123.7/84.0 |
| 30 | `strata-depths` P2 · Spore Cathedral | 21.277 | 11.738 | 86.175/86.892/86.892 | 0/0/0 of 96 | 123.7/84.0 |
| 30 | `strata-skyworks` P0 · Celestial Aqueduct | 19.236 | 9.910 | 104.892/106.538/106.538 | 0/0/0 of 96 | 123.7/84.0 |
| 30 | `strata-skyworks` P1 · Glasswood Sanctuary | 19.858 | 9.991 | 101.610/102.103/102.103 | 0/0/0 of 96 | 123.7/84.0 |
| 30 | `strata-skyworks` P2 · Hanging Monastery | 20.847 | 11.233 | 92.403/93.005/93.005 | 0/0/0 of 96 | 123.7/84.0 |
| 30 | `strata-frontier` P0 · Eclipse Expanse | 21.276 | 11.485 | 87.961/88.056/88.056 | 0/0/0 of 96 | 123.7/84.0 |
| 30 | `strata-frontier` P1 · Prismatic Shoals | 20.984 | 11.157 | 91.136/91.197/91.197 | 0/0/0 of 96 | 123.7/84.0 |
| 30 | `strata-frontier` P2 · Saffron Escarpment | 21.496 | 11.905 | 84.127/84.272/84.272 | 0/0/0 of 96 | 123.7/84.0 |
| 31 | `volume-relics` P0 · Aether Arches | 15.024 | 5.549 | 192.127/192.319/192.319 | 0/0/0 of 96 | 123.6/84.0 |
| 31 | `volume-relics` P1 · Floating Citadel | 11.946 | 4.295 | 237.000/237.599/237.599 | 0/0/0 of 96 | 123.6/84.0 |
| 31 | `volume-relics` P2 · Halo Gate | 14.291 | 5.609 | 182.169/183.221/183.221 | 0/0/0 of 96 | 123.6/84.0 |
| 31 | `volume-life` P0 · Lantern Forest | 16.109 | 7.094 | 150.423/153.138/153.138 | 0/0/0 of 96 | 123.6/84.0 |
| 31 | `volume-life` P1 · Coral Vaults | 14.696 | 5.909 | 195.293/196.343/196.343 | 0/0/0 of 96 | 123.6/84.0 |
| 31 | `volume-life` P2 · Bioluminescent Drift | 13.158 | 5.009 | 202.013/202.269/202.269 | 0/0/0 of 96 | 123.6/84.0 |
| 31 | `volume-horizons` P0 · Cobalt Viaduct | 15.655 | 6.336 | 167.850/168.388/168.388 | 0/0/0 of 96 | 123.6/84.0 |
| 31 | `volume-horizons` P1 · Hollow Mountain | 14.944 | 6.038 | 168.005/168.236/168.236 | 0/0/0 of 96 | 123.6/84.0 |
| 31 | `volume-horizons` P2 · Ember Descent | 14.890 | 5.660 | 195.405/196.404/196.404 | 0/0/0 of 96 | 123.6/84.0 |
| 32 | `kinetic-cosmos` P0 · Astral Orrery | 15.865 | 6.652 | 153.846/155.523/155.523 | 0/0/0 of 96 | 123.6/84.0 |
| 32 | `kinetic-cosmos` P1 · Tesseract Garden | 16.777 | 7.331 | 139.225/140.302/140.302 | 0/0/0 of 96 | 123.6/84.0 |
| 32 | `kinetic-cosmos` P2 · Gyre Cathedral | 18.039 | 8.167 | 126.330/126.828/126.828 | 0/0/0 of 96 | 123.6/84.0 |
| 32 | `kinetic-life` P0 · Medusa Sea | 15.501 | 6.372 | 159.171/160.159/160.159 | 0/0/0 of 96 | 123.6/84.0 |
| 32 | `kinetic-life` P1 · Helix Gardens | 16.914 | 7.374 | 139.177/140.508/140.508 | 0/0/0 of 96 | 123.6/84.0 |
| 32 | `kinetic-life` P2 · Manta Drift | 14.678 | 5.954 | 171.625/172.061/172.061 | 0/0/0 of 96 | 123.6/84.0 |
| 32 | `kinetic-machina` P0 · Clockwork Viaduct | 17.099 | 7.442 | 136.273/137.685/137.685 | 0/0/0 of 96 | 123.6/84.0 |
| 32 | `kinetic-machina` P1 · Monsoon Lanterns | 15.300 | 6.245 | 162.750/163.009/163.009 | 0/0/0 of 96 | 123.6/84.0 |
| 32 | `kinetic-machina` P2 · Furnace Run | 17.823 | 7.932 | 130.129/130.649/130.649 | 0/0/0 of 96 | 123.6/84.0 |
| 33 | `aether-storm` P0 · Rainlit Coast | 19.999 | 9.871 | 103.971/104.400/104.400 | 0/0/0 of 96 | 123.2/84.0 |
| 33 | `aether-storm` P1 · Blizzard Basin | 21.277 | 11.336 | 89.968/90.041/90.041 | 0/0/0 of 96 | 123.2/84.0 |
| 33 | `aether-storm` P2 · Sirocco Dunes | 20.833 | 10.873 | 93.061/93.369/93.369 | 0/0/0 of 96 | 123.2/84.0 |
| 33 | `aether-ecology` P0 · Firefly Fen | 19.608 | 10.206 | 100.960/101.041/101.041 | 0/0/0 of 96 | 123.2/84.0 |
| 33 | `aether-ecology` P1 · Spore Bloom | 21.277 | 11.494 | 87.110/87.145/87.145 | 0/0/0 of 96 | 123.2/84.0 |
| 33 | `aether-ecology` P2 · Pelagic Drift | 21.030 | 11.255 | 89.980/90.144/90.144 | 0/0/0 of 96 | 123.2/84.0 |
| 33 | `aether-cosmos` P0 · Meteor Dusk | 20.834 | 11.282 | 89.215/89.331/89.331 | 0/0/0 of 96 | 123.2/84.0 |
| 33 | `aether-cosmos` P1 · Ion Vortex | 20.834 | 10.938 | 93.122/93.189/93.189 | 0/0/0 of 96 | 123.2/84.0 |
| 33 | `aether-cosmos` P2 · Ashfall Descent | 20.834 | 11.144 | 90.186/90.238/90.238 | 0/0/0 of 96 | 123.2/84.0 |
| 34 | `hydro-mirror` P0 · Mirror Fjords | 16.130 | 6.857 | 146.992/147.042/147.042 | 0/0/0 of 96 | 123.5/84.0 |
| 34 | `hydro-mirror` P1 · Sunfire Lagoon | 16.129 | 6.907 | 145.077/145.153/145.153 | 0/0/0 of 96 | 123.5/84.0 |
| 34 | `hydro-mirror` P2 · Moonlit Tides | 16.129 | 6.819 | 147.151/147.228/147.228 | 0/0/0 of 96 | 123.5/84.0 |
| 34 | `hydro-shoals` P0 · Glass Reef | 16.128 | 6.826 | 148.024/148.077/148.077 | 0/0/0 of 96 | 123.5/84.0 |
| 34 | `hydro-shoals` P1 · Kelp Estuary | 16.129 | 6.919 | 146.007/146.065/146.065 | 0/0/0 of 96 | 123.5/84.0 |
| 34 | `hydro-shoals` P2 · Bioluminescent Bay | 16.129 | 6.838 | 147.025/147.101/147.101 | 0/0/0 of 96 | 123.5/84.0 |
| 34 | `hydro-rivers` P0 · Torrent Gorge | 13.515 | 5.115 | 196.217/196.555/196.555 | 0/0/0 of 96 | 123.5/84.0 |
| 34 | `hydro-rivers` P1 · Obsidian Rapids | 13.513 | 5.040 | 199.719/200.102/200.102 | 0/0/0 of 96 | 123.5/84.0 |
| 34 | `hydro-rivers` P2 · Celestial Delta | 14.491 | 5.685 | 176.997/177.070/177.070 | 0/0/0 of 96 | 123.5/84.0 |
| 35 | `nimbus-skies` P0 · Silver Cloudsea | 14.924 | 6.419 | 163.928/165.010/165.010 | 0/0/0 of 96 | 123.2/84.0 |
| 35 | `nimbus-skies` P1 · Sunset Anvil | 14.925 | 6.181 | 164.007/164.162/164.162 | 0/0/0 of 96 | 123.2/84.0 |
| 35 | `nimbus-skies` P2 · Boreal Cirrus | 15.150 | 6.163 | 164.150/165.061/165.061 | 0/0/0 of 96 | 123.2/84.0 |
| 35 | `nimbus-climes` P0 · Skyglass Archipelago | 14.492 | 5.523 | 188.278/189.065/189.065 | 0/0/0 of 96 | 123.2/84.0 |
| 35 | `nimbus-climes` P1 · Thunderhead Basin | 14.919 | 6.088 | 165.057/165.070/165.070 | 0/0/0 of 96 | 123.2/84.0 |
| 35 | `nimbus-climes` P2 · Emerald Stratus | 14.706 | 6.033 | 167.115/167.998/167.998 | 0/0/0 of 96 | 123.2/84.0 |
| 35 | `nimbus-expeditions` P0 · Veilfall Gorge | 15.151 | 6.253 | 161.192/162.034/162.034 | 0/0/0 of 96 | 123.2/84.0 |
| 35 | `nimbus-expeditions` P1 · Tempest Run | 15.533 | 6.640 | 151.931/152.085/152.085 | 0/0/0 of 96 | 123.2/84.0 |
| 35 | `nimbus-expeditions` P2 · Sunlit Cloudpass | 14.677 | 5.891 | 170.329/170.953/170.953 | 0/0/0 of 96 | 123.2/84.0 |
| 36 | `radiance-polar` P0 · Verdigris Aurora | 11.431 | 3.855 | 263.193/264.094/264.094 | 0/0/0 of 96 | 123.6/84.0 |
| 36 | `radiance-polar` P1 · Magenta Veil | 11.347 | 3.988 | 251.595/252.191/252.191 | 0/0/0 of 96 | 123.6/84.0 |
| 36 | `radiance-polar` P2 · Polar Crown | 11.804 | 4.496 | 234.975/235.850/235.850 | 0/0/0 of 96 | 123.6/84.0 |
| 36 | `radiance-nebula` P0 · Helium Gardens | 11.627 | 4.173 | 241.985/242.979/242.979 | 0/0/0 of 96 | 123.6/84.0 |
| 36 | `radiance-nebula` P1 · Violet Nebula | 11.263 | 3.942 | 255.152/255.320/255.320 | 0/0/0 of 96 | 123.6/84.0 |
| 36 | `radiance-nebula` P2 · Stellar Estuary | 10.812 | 3.764 | 268.003/268.073/268.073 | 0/0/0 of 96 | 123.6/84.0 |
| 36 | `radiance-expeditions` P0 · Aurora Chasm | 11.129 | 3.921 | 256.989/257.236/257.236 | 0/0/0 of 96 | 123.6/84.0 |
| 36 | `radiance-expeditions` P1 · Ionfall Run | 10.878 | 3.807 | 264.347/265.210/265.210 | 0/0/0 of 96 | 123.6/84.0 |
| 36 | `radiance-expeditions` P2 · Amberlight Descent | 11.097 | 3.888 | 259.892/260.317/260.317 | 0/0/0 of 96 | 123.6/84.0 |

## Phase budgets

Times below are pooled sample percentiles in milliseconds. `present_us` is the full observed presentation service interval and includes raster/SPI overlap; raster, prepare, wait and present are overlapping or nested observations. Do not add phase columns to estimate frame time. Fixed and ordinary rows are reported separately.

| Profile | PR / pack | Sim P50/P95 | Raster P50/P95 | Prepare P50/P95 | Wait P50/P95 | Present P50/P95 |
|---|---|---:|---:|---:|---:|---:|
| fixed | PR28 Atlas | 13.537/19.517 | 7.985/8.594 | 2.779/2.889 | 20.169/21.040 | 32.281/32.522 |
| trace | PR28 Atlas | 55.099/76.361 | 8.046/8.700 | 2.747/2.899 | 20.158/21.230 | 32.292/32.504 |
| fixed | PR30 Strata | 13.425/18.167 | 8.539/10.524 | 2.731/2.764 | 19.561/20.969 | 32.215/32.419 |
| trace | PR30 Strata | 53.269/68.853 | 8.809/10.302 | 2.736/2.800 | 19.451/21.210 | 32.153/32.334 |
| fixed | PR31 Volume | 33.778/50.489 | 7.029/8.706 | 2.734/2.784 | 21.150/22.717 | 31.978/32.158 |
| trace | PR31 Volume | 138.667/198.970 | 6.826/8.422 | 2.739/2.786 | 21.413/22.873 | 31.979/32.205 |
| fixed | PR32 Kinetic | 25.525/34.268 | 8.031/9.939 | 2.732/2.783 | 20.199/21.049 | 32.527/32.821 |
| trace | PR32 Kinetic | 103.435/134.392 | 7.814/9.503 | 2.733/2.805 | 20.527/21.185 | 32.493/32.777 |
| fixed | PR33 Aether | 14.101/16.979 | 8.640/10.232 | 2.762/2.812 | 19.710/21.364 | 32.362/32.507 |
| trace | PR33 Aether | 55.912/67.356 | 8.700/10.219 | 2.729/2.806 | 19.796/21.558 | 32.366/32.515 |
| fixed | PR34 Hydrosphere | 28.388/40.411 | 6.413/11.907 | 2.704/2.750 | 21.827/22.964 | 32.268/32.380 |
| trace | PR34 Hydrosphere | 112.804/165.241 | 6.420/11.967 | 2.711/2.760 | 21.897/23.163 | 32.234/32.338 |
| fixed | PR35 Nimbus | 32.580/35.088 | 10.397/13.011 | 2.733/2.813 | 18.763/20.007 | 33.024/33.495 |
| trace | PR35 Nimbus | 128.779/147.028 | 9.915/12.842 | 2.723/2.779 | 19.338/20.535 | 32.907/33.414 |
| fixed | PR36 Radiance | 54.530/58.629 | 7.959/9.816 | 2.775/2.819 | 20.286/22.303 | 32.476/32.650 |
| trace | PR36 Radiance | 220.683/231.864 | 8.146/10.048 | 2.772/2.813 | 20.248/22.359 | 32.454/32.632 |

## Atlas and evidence boundaries

The native FX atlas has one full 320×240 RGB565-derived software image per cell. `atlas-fixed-n126` shows the standardized fixed-work references. `atlas-trace-endpoints` shows the exact final software raster for each ordinary trace endpoint. Both are native host references checked against the target software frame/state hashes; they are not LCD GRAM captures and say nothing about optical refresh, scanout, touch-to-photon latency, motion quality, or viewing-angle effects.

- [PR review/catalog and source lineage](../../../../research/pr-scenes-028-036/README.md): exact PR heads, donor pack names and adopted-file review links.
- [Native qualification](../../native-qualification-001.json): the initial legacy Amber roster assertion failed after the gated roster grew from 42 to 66; the two roster fixtures were corrected test-only and 64 distinct checks pass. Firmware source/image inputs were unchanged.
- [Packet notes](../../README.md): build/install scope and baseline setup.
- [Source review caveats](../../../../research/pr-scenes-028-036/agent-a/README.md), [PR32–34 review](../../../../research/pr-scenes-028-036/agent-b/FINAL-REVIEW.md), and [PR35–36 import audit](../../../../research/pr-scenes-028-036/agent-c/BASELINE-IMPORT-001.json).

The fixed process has an additional runtime-tool attribution limit. The peer replay concludes that the process-start timestamps support attribution to the recovered pre-edit modules as a strong inference, not a prelaunch snapshot. Completion-time tool hashes still identify later file bytes; raw UART, results and final-time hashes remain unchanged. See the [source-binding peer addendum](../../../../research/pr-scenes-028-036/rig-peer-review-001/REVIEW.md), [independent fixed replay](../../../../research/pr-scenes-028-036/rig-peer-review-001/fixed-replay-001.json), and [exact runtime-tool recovery](../../../../research/pr-scenes-028-036/agent-c/smoke-runtime-recovery-001/README.md). The peer also identifies an analyzer integer-type hardening gap; its separate guard rejects ten synthetic mutations across every fixed cohort, while real MCU counters are integers and saved timings are unchanged.

The ordinary trace independently passed all 72 raw/native cohorts. Its frozen launcher snapshotted 11 Python/metadata inputs and verified source bytes, mtimes and the clean firmware fingerprint after exit. See the [trace peer replay](../../../../research/pr-scenes-028-036/rig-peer-review-001/trace-replay-001.json), [source-freeze replay](../../../../research/pr-scenes-028-036/rig-peer-review-001/trace-source-freeze-replay-001.json), [wrapper receipt](../../trace-072-001-tools/receipt.json), and [peer review](../../../../research/pr-scenes-028-036/rig-peer-review-001/REVIEW.md).

Software frame equality validates the pixel buffer after rasterization only. The physical samples do not prove how the LCD glass emits or when the viewer sees a pixel. This campaign does not cover long endurance, thermal stability, touch interaction, or other panel variants.

## Reproduction and provenance

Re-run the strict close analysis first. From the parent `report-baseline001` directory, reproduce this report with the archived closed artifacts:

```powershell
python report.py report `
  --fixed-capture ..\fixed-072-001 `
  --fixed-analysis ..\fixed-analysis001\analysis.json `
  --fixed-oracles ..\fixed-oracles-001\manifest.json `
  --trace-capture ..\trace-072-001 `
  --trace-analysis ..\trace-analysis001\analysis.json `
  --trace-oracles ..\trace-oracles001\manifest.json `
  --output report-002
```

The generator refuses partial captures and checks the closed analysis/raw UART hashes, 72×96 cohort counts, package identity, native manifest identity, and trace-oracle capture binding. See the [fixed N1 atlas](atlas-fixed-n126/all-72-native.png) and [ordinary endpoint atlas](atlas-trace-endpoints/all-72-native.png). Per-PR native sheets:

| PR | Fixed N1 | Ordinary endpoint |
|---|---|---|
| PR28 | [fixed](atlas-fixed-n126/pr-28-atlas.png) | [trace](atlas-trace-endpoints/pr-28-atlas.png) |
| PR30 | [fixed](atlas-fixed-n126/pr-30-strata.png) | [trace](atlas-trace-endpoints/pr-30-strata.png) |
| PR31 | [fixed](atlas-fixed-n126/pr-31-volume.png) | [trace](atlas-trace-endpoints/pr-31-volume.png) |
| PR32 | [fixed](atlas-fixed-n126/pr-32-kinetic.png) | [trace](atlas-trace-endpoints/pr-32-kinetic.png) |
| PR33 | [fixed](atlas-fixed-n126/pr-33-aether.png) | [trace](atlas-trace-endpoints/pr-33-aether.png) |
| PR34 | [fixed](atlas-fixed-n126/pr-34-hydrosphere.png) | [trace](atlas-trace-endpoints/pr-34-hydrosphere.png) |
| PR35 | [fixed](atlas-fixed-n126/pr-35-nimbus.png) | [trace](atlas-trace-endpoints/pr-35-nimbus.png) |
| PR36 | [fixed](atlas-fixed-n126/pr-36-radiance.png) | [trace](atlas-trace-endpoints/pr-36-radiance.png) |

[Complete 72-row detail](preset-detail.csv), [PR summaries](pr-summary.csv), and [phase budgets](phase-budgets.csv) are machine-readable. The standalone [report and atlas generator](../report.py) refuses partial captures. Exact hashes for inputs, generator, and generated outputs are in `manifest.json`.
