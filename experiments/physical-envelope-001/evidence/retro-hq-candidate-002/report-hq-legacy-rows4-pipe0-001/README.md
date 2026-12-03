# HQ effect packs: physical benchmark

Transport `legacy`, rows 4, pipe 0. Firmware `3d59cc11cb550a4f452d018133c9a82ef4b025bdd0becde8219d19368eb56300`.

| Target | p95 passes | Median p50 rate | Slowest p95 interval |
| ---: | ---: | ---: | ---: |
| 30 fps | 9/24 | 27.51 fps | 57,269 µs |
| 16 fps | 17/24 | 18.13 fps | 84,285 µs |

| ID | Scene | Target | Render p50/p95 (µs) | Interval p50/p95 (µs) | p95 target |
| ---: | --- | ---: | ---: | ---: | :---: |
| 140 | hq30-silk-plasma | 30 | 32,146/32,170 | 32,160/32,185 | PASS |
| 141 | hq30-polar-tunnel | 30 | 52,179/52,314 | 52,194/52,328 | MISS |
| 142 | hq30-zone-plate-duo | 30 | 32,323/32,332 | 32,333/32,339 | PASS |
| 143 | hq30-starburst-sunset | 30 | 55,930/56,066 | 55,945/56,087 | MISS |
| 144 | hq30-kaleido-bloom | 30 | 54,482/54,568 | 54,505/54,585 | MISS |
| 145 | hq30-spiral-arms | 30 | 52,746/52,822 | 52,760/52,836 | MISS |
| 146 | hq30-synthwave-grid | 30 | 32,180/32,188 | 32,186/32,194 | PASS |
| 147 | hq30-copper-cascade | 30 | 32,110/32,116 | 32,124/32,130 | PASS |
| 148 | hq30-roto-checker | 30 | 32,385/32,457 | 32,394/32,463 | PASS |
| 149 | hq30-roto-plasma | 30 | 32,445/32,459 | 32,451/32,466 | PASS |
| 150 | hq30-dot-matrix-wave | 30 | 44,994/45,013 | 45,000/45,019 | MISS |
| 151 | hq30-parallax-stars | 30 | 32,118/32,125 | 32,124/32,132 | PASS |
| 152 | hq30-caustic-light | 30 | 32,932/32,950 | 32,940/32,956 | PASS |
| 153 | hq30-aurora-ribbons | 30 | 34,277/34,330 | 34,283/34,335 | MISS |
| 154 | hq30-metaball-trio | 30 | 50,396/50,495 | 50,403/50,501 | MISS |
| 155 | hq30-tri-grating | 30 | 34,120/34,128 | 34,125/34,134 | MISS |
| 156 | hq30-ripple-pool | 30 | 55,003/55,267 | 55,017/55,282 | MISS |
| 157 | hq30-vortex-swirl | 30 | 55,242/55,780 | 55,256/55,795 | MISS |
| 158 | hq30-warp-flow | 30 | 38,649/38,788 | 38,656/38,793 | MISS |
| 159 | hq30-lissajous-glow | 30 | 39,905/40,082 | 39,910/40,089 | MISS |
| 160 | hq30-beat-rings | 30 | 34,249/34,257 | 34,255/34,265 | MISS |
| 161 | hq30-noise-cosmos | 30 | 40,890/40,908 | 40,896/40,914 | MISS |
| 162 | hq30-chevron-flow | 30 | 32,398/32,451 | 32,413/32,465 | PASS |
| 163 | hq30-orbit-glints | 30 | 57,226/57,255 | 57,241/57,269 | MISS |
| 164 | hq16-planet-earth | 16 | 57,495/57,617 | 57,510/57,630 | PASS |
| 165 | hq16-gas-giant | 16 | 54,883/54,938 | 54,897/54,952 | PASS |
| 166 | hq16-metaball-lava | 16 | 65,509/65,826 | 65,515/65,832 | MISS |
| 167 | hq16-brick-tunnel | 16 | 65,294/66,102 | 65,308/66,116 | MISS |
| 168 | hq16-cloud-flight | 16 | 77,345/77,524 | 77,350/77,529 | MISS |
| 169 | hq16-ink-marble | 16 | 46,789/46,873 | 46,795/46,879 | PASS |
| 170 | hq16-julia-drift | 16 | 48,405/49,844 | 48,410/49,851 | PASS |
| 171 | hq16-glass-orbs | 16 | 51,333/52,169 | 51,351/52,184 | PASS |
| 172 | hq16-kaleido-texture | 16 | 64,114/64,296 | 64,129/64,311 | MISS |
| 173 | hq16-chromatic-zones | 16 | 36,373/36,387 | 36,379/36,394 | PASS |
| 174 | hq16-warp-starfield | 16 | 62,326/62,349 | 62,340/62,363 | PASS |
| 175 | hq16-aurora-hq | 16 | 43,091/43,109 | 43,098/43,116 | PASS |
| 176 | hq16-ocean-sunset | 16 | 34,145/34,170 | 34,152/34,177 | PASS |
| 177 | hq16-synthwave-hq | 16 | 35,419/35,443 | 35,425/35,450 | PASS |
| 178 | hq16-plasma-ball | 16 | 55,337/55,406 | 55,351/55,420 | PASS |
| 179 | hq16-fire-noise | 16 | 57,753/57,803 | 57,759/57,809 | PASS |
| 180 | hq16-caustics-rgb | 16 | 42,994/42,996 | 43,000/43,002 | PASS |
| 181 | hq16-interference-rgb | 16 | 37,356/37,370 | 37,363/37,377 | PASS |
| 182 | hq16-twist-tunnel | 16 | 58,111/58,243 | 58,125/58,256 | PASS |
| 183 | hq16-voronoi-glass | 16 | 83,395/84,270 | 83,409/84,285 | MISS |
| 184 | hq16-ripple-rain | 16 | 51,789/55,643 | 51,796/55,650 | PASS |
| 185 | hq16-dna-helix | 16 | 45,586/45,620 | 45,593/45,627 | PASS |
| 186 | hq16-nebula-hq | 16 | 67,297/67,346 | 67,303/67,352 | MISS |
| 187 | hq16-hologram-rings | 16 | 70,252/70,342 | 70,266/70,355 | MISS |
