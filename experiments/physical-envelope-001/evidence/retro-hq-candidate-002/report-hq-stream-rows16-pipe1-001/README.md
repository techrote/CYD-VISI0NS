# HQ effect packs: physical benchmark

Transport `stream`, rows 16, pipe 1. Firmware `3d59cc11cb550a4f452d018133c9a82ef4b025bdd0becde8219d19368eb56300`.

| Target | p95 passes | Median p50 rate | Slowest p95 interval |
| ---: | ---: | ---: | ---: |
| 30 fps | 17/24 | 32.50 fps | 44,102 µs |
| 16 fps | 22/24 | 22.77 fps | 69,757 µs |

| ID | Scene | Target | Render p50/p95 (µs) | Interval p50/p95 (µs) | p95 target |
| ---: | --- | ---: | ---: | ---: | :---: |
| 140 | hq30-silk-plasma | 30 | 30,759/30,767 | 30,766/30,774 | PASS |
| 141 | hq30-polar-tunnel | 30 | 40,323/40,424 | 40,345/40,445 | MISS |
| 142 | hq30-zone-plate-duo | 30 | 30,759/30,766 | 30,765/30,773 | PASS |
| 143 | hq30-starburst-sunset | 30 | 42,026/42,226 | 42,048/42,248 | MISS |
| 144 | hq30-kaleido-bloom | 30 | 42,418/42,450 | 42,441/42,473 | MISS |
| 145 | hq30-spiral-arms | 30 | 41,136/41,172 | 41,158/41,194 | MISS |
| 146 | hq30-synthwave-grid | 30 | 30,759/30,766 | 30,765/30,773 | PASS |
| 147 | hq30-copper-cascade | 30 | 30,760/30,767 | 30,766/30,774 | PASS |
| 148 | hq30-roto-checker | 30 | 30,802/30,822 | 30,813/30,833 | PASS |
| 149 | hq30-roto-plasma | 30 | 30,759/30,761 | 30,765/30,769 | PASS |
| 150 | hq30-dot-matrix-wave | 30 | 31,359/31,366 | 31,365/31,373 | PASS |
| 151 | hq30-parallax-stars | 30 | 30,759/30,767 | 30,766/30,774 | PASS |
| 152 | hq30-caustic-light | 30 | 30,758/30,762 | 30,769/30,773 | PASS |
| 153 | hq30-aurora-ribbons | 30 | 30,758/30,765 | 30,764/30,771 | PASS |
| 154 | hq30-metaball-trio | 30 | 31,193/31,194 | 31,199/31,201 | PASS |
| 155 | hq30-tri-grating | 30 | 30,759/30,767 | 30,765/30,773 | PASS |
| 156 | hq30-ripple-pool | 30 | 41,162/41,210 | 41,184/41,233 | MISS |
| 157 | hq30-vortex-swirl | 30 | 43,120/43,548 | 43,142/43,570 | MISS |
| 158 | hq30-warp-flow | 30 | 30,872/30,880 | 30,878/30,887 | PASS |
| 159 | hq30-lissajous-glow | 30 | 30,762/30,768 | 30,768/30,774 | PASS |
| 160 | hq30-beat-rings | 30 | 30,759/30,762 | 30,765/30,769 | PASS |
| 161 | hq30-noise-cosmos | 30 | 30,756/30,757 | 30,763/30,764 | PASS |
| 162 | hq30-chevron-flow | 30 | 30,759/30,762 | 30,765/30,769 | PASS |
| 163 | hq30-orbit-glints | 30 | 44,061/44,081 | 44,083/44,102 | MISS |
| 164 | hq16-planet-earth | 16 | 43,876/43,929 | 43,890/43,943 | PASS |
| 165 | hq16-gas-giant | 16 | 44,110/44,139 | 44,125/44,159 | PASS |
| 166 | hq16-metaball-lava | 16 | 44,951/45,238 | 44,957/45,243 | PASS |
| 167 | hq16-brick-tunnel | 16 | 51,339/51,506 | 51,361/51,529 | PASS |
| 168 | hq16-cloud-flight | 16 | 63,455/63,630 | 63,460/63,637 | MISS |
| 169 | hq16-ink-marble | 16 | 35,814/35,837 | 35,821/35,843 | PASS |
| 170 | hq16-julia-drift | 16 | 37,664/39,275 | 37,670/39,280 | PASS |
| 171 | hq16-glass-orbs | 16 | 38,521/39,138 | 38,528/39,145 | PASS |
| 172 | hq16-kaleido-texture | 16 | 50,501/50,708 | 50,522/50,731 | PASS |
| 173 | hq16-chromatic-zones | 16 | 30,758/30,765 | 30,764/30,772 | PASS |
| 174 | hq16-warp-starfield | 16 | 47,645/47,671 | 47,667/47,693 | PASS |
| 175 | hq16-aurora-hq | 16 | 35,390/35,402 | 35,396/35,408 | PASS |
| 176 | hq16-ocean-sunset | 16 | 30,763/30,766 | 30,769/30,773 | PASS |
| 177 | hq16-synthwave-hq | 16 | 30,853/30,861 | 30,859/30,868 | PASS |
| 178 | hq16-plasma-ball | 16 | 43,895/43,932 | 43,917/43,952 | PASS |
| 179 | hq16-fire-noise | 16 | 46,780/46,782 | 46,786/46,788 | PASS |
| 180 | hq16-caustics-rgb | 16 | 32,180/32,188 | 32,186/32,194 | PASS |
| 181 | hq16-interference-rgb | 16 | 30,757/30,765 | 30,764/30,771 | PASS |
| 182 | hq16-twist-tunnel | 16 | 45,511/45,623 | 45,534/45,644 | PASS |
| 183 | hq16-voronoi-glass | 16 | 69,663/69,743 | 69,678/69,757 | MISS |
| 184 | hq16-ripple-rain | 16 | 40,017/43,764 | 40,026/43,774 | PASS |
| 185 | hq16-dna-helix | 16 | 34,785/34,786 | 34,791/34,792 | PASS |
| 186 | hq16-nebula-hq | 16 | 55,467/55,504 | 55,473/55,511 | PASS |
| 187 | hq16-hologram-rings | 16 | 55,523/55,547 | 55,544/55,566 | PASS |
