# HQ effect packs 001: 24 effects at ~30 fps and 24 at ~16 fps

**For:** Luna (physical qualification on the COM28 mission CYD)
**Branch:** `lab/cyd-retro-hq-001`, stacked on `lab/cyd-retro-perf-016` (zero-copy DMA transport)
**Candidate:** [`evidence/retro-hq-candidate-001/`](evidence/retro-hq-candidate-001/README.md)
**Status:** host-validated and target-built. **No physical result exists yet.** Every frame-rate figure below is a host-calibrated estimate until BENCHHQ runs on the board.

![HQ30 contact sheet](evidence/retro-hq-candidate-001/previews/hq30-contact.png)
![HQ16 contact sheet](evidence/retro-hq-candidate-001/previews/hq16-contact.png)

*Native host renders at tick 17, downscaled 2×. They are not LCD photographs.*

## What this adds

- **48 new scenes (IDs 140–187).** They are appended to the 140-scene retro catalog under a new firmware flag, `VLAB_RETRO_HQ`, with envs `cyd-retro-hq-o2` and `cyd-retro-hq-o3`. The existing `cyd-retro-catalog-*` builds and their 140-scene reports are unchanged; the O3 catalog build still reports 29,592 B static RAM.
  - IDs 140–163 (`hq30-*`) target 30 fps (p95 interval ≤ 33,333 µs).
  - IDs 164–187 (`hq16-*`) target 16 fps (p95 interval ≤ 62,500 µs).
- **New commands:**
  - `BENCHHQ30`, `BENCHHQ16` and `BENCHHQ` (both). They use the same 3 × 40-frame protocol as the catalog benches.
  - `DEMO galleryhq30`, `DEMO galleryhq16` and `DEMO galleryhq` (2.5 s per scene). `DEMO <id or name>`, `SNAP`, `LIST` and `SELFTEST` cover all 188 scenes.
  - The transport commands from candidate 002 also apply: `XFER legacy|direct|stream`, `ROWS 4|8|16` and `PIPE 0|1`.
- **New report tool:** `tools/retro_hq_report.py` summarises a BENCHHQ capture, including the transport that was active.

## Fidelity toolkit (`src/hq_kit.h`, `src/hq_tables.cpp`)

- **Ordered dithering, RGB888 → RGB565.**
  - Effects compute a smooth 8-bit palette index or an RGB888 colour, and a 4×4 Bayer offset is added before quantising.
  - Colours use a "spaced" 32-bit layout (R bits 21–28, G bits 10–17, B bits 0–7). One integer add applies the dither to all three channels, and the pack is three shift/mask pairs.
  - This removes the 5/6-bit banding of plain RGB565 gradients for about 10 integer operations per pixel.
- **22 palettes of 256 entries each.** Some are cosine gradients and some are linear-light gradient stops: aurora, prism, ocean, candy, mint, ultraviolet, opal, sherbet, fire, ice, sunset, neon, emerald, gold, magma, steel, nebula, copper, synthwave, deepsea, earth and twilight.
- **Lookup tables** (all integer constants in flash, about 150 KB):
  - Q12 sine with 1024 entries.
  - Polar quadrant (radius, angle, 2048/r) about the screen centre, 160 × 120 entries.
  - Smooth inverse falloff, 1,024 entries.
  - Sphere quadrant (longitude, normal z) for radius 100, plus a latitude row.
  - Tileable 64 × 64 value noise.
- **Generation.** `tools/gen_hq_tables.py` builds every table, and `--check` verifies the committed file. There is no floating point or libm at runtime, so host references and the ESP32 build are bit-identical.
- **Row helpers.** `polarRow()` walks a polar table row contiguously. `NoiseWalker` caches noise corners per cell and evaluates the bilinear value as `A + B·fu`, an exact integer identity that costs one multiply.
- **Per-frame caches.** Column and filament caches are keyed by `(scene, tick)` and filled for the full width on a miss, so any tile split reads identical values. Effects that use them: aurora-ribbons, warp-flow, aurora-hq, synthwave-hq, dna-helix and plasma-ball.
- **Animation time.** Time is the low 20 bits of `tick` (about 9.7 h at 30 fps), which keeps every signed phase product inside int32. The animation restarts at the wrap.

## Budgets and how they were set

From Luna's candidate-001 BENCH140 numbers, device render time on this code base is about 45–60× host time (x86, `-O3`). The estimates here use 60×.

| Set | Design budget (host µs per 4-row tile) | Est. device µs / tile | With `stream` + `PIPE 1` | With `legacy` transport |
| --- | ---: | ---: | --- | --- |
| HQ30 | ≤ 5 (all measured ≤ 3.8) | ≤ ~230 | Bus-bound at ~31 ms; render hides inside the 512 µs-per-tile DMA | Not expected to reach 30 fps. Legacy overlaps only ~115 µs per tile, so it gives roughly 37–38 ms (~26 fps) |
| HQ16 | ≤ 9 (three tightest at 9.1–9.9) | ≤ ~600 | 36–37 ms worst (~27 fps) | ~59–60 ms for the tightest three, so they are marginal for 16 fps |

**The HQ30 set needs the zero-copy transport** (candidate 002: `XFER stream`, `PIPE 1`; `ROWS 16` is expected to be best) to reach 30 fps. This is by design. With legacy transport, LovyanGFX's chunked byte swap leaves too little overlap for any rich effect.

The HQ16 set should pass 16 fps with either transport. The exceptions are cloud-flight, voronoi-glass and nebula-hq, which are tight with legacy transport.

Host timing noise is ±30% (the same code varied between 2.0 and 3.3 µs per tile between runs). The device ratio is the larger uncertainty. **Treat every estimate column as unverified until BENCHHQ runs.**

## HQ30 effects (IDs 140–163, target 30 fps)

| ID | Scene | Palette | Technique | Host µs / 4-row tile | Est. device µs / tile | Est. frame, stream+pipe | Meets target (est.) |
| ---: | --- | --- | --- | ---: | ---: | ---: | :---: |
| 140 | `hq30-silk-plasma` | prism | Three travelling sine sheets, row-warped; incremental phases. | 2.0 | ~119 | ~31.0 ms | tight |
| 141 | `hq30-polar-tunnel` | neon | Angle/inverse-depth lattice tunnel with distance fog (polar table). | 3.5 | ~213 | ~31.0 ms | tight |
| 142 | `hq30-zone-plate-duo` | opal | Two drifting Fresnel zone plates (squared-distance phase, no sqrt). | 2.6 | ~156 | ~31.0 ms | tight |
| 143 | `hq30-starburst-sunset` | sunset | Twelve curling rays and glow over a dusk gradient. | 3.5 | ~211 | ~31.0 ms | tight |
| 144 | `hq30-kaleido-bloom` | candy | Eight mirrored sectors of rings and petals. | 3.5 | ~210 | ~31.0 ms | tight |
| 145 | `hq30-spiral-arms` | nebula | Two-armed galaxy spiral with core glow and fade. | 3.8 | ~226 | ~31.0 ms | tight |
| 146 | `hq30-synthwave-grid` | synthwave | Striped sun over a perspective neon floor (per-row depth). | 1.6 | ~95 | ~31.0 ms | tight |
| 147 | `hq30-copper-cascade` | copper | Five overlapping copper bars with a horizontal sheen. | 2.1 | ~127 | ~31.0 ms | tight |
| 148 | `hq30-roto-checker` | ice | Rotating, zooming smooth checkerboard (product of sines). | 2.4 | ~144 | ~31.0 ms | tight |
| 149 | `hq30-roto-plasma` | aurora | Rotating, zooming three-wave plasma. | 2.6 | ~155 | ~31.0 ms | tight |
| 150 | `hq30-dot-matrix-wave` | mint | Anti-aliased dot grid whose radii ride a travelling wave. | 2.9 | ~172 | ~31.0 ms | tight |
| 151 | `hq30-parallax-stars` | nebula | Three hashed star layers stamped per row over a nebula wash. | 1.8 | ~106 | ~31.0 ms | tight |
| 152 | `hq30-caustic-light` | deepsea | Folded sine sums sharpened into caustic filaments. | 3.4 | ~205 | ~31.0 ms | tight |
| 153 | `hq30-aurora-ribbons` | aurora | Per-column curtain heights (frame column cache), soft bands, stars. | 2.0 | ~121 | ~31.0 ms | tight |
| 154 | `hq30-metaball-trio` | magma | Three orbiting metaballs (falloff table). | 3.1 | ~188 | ~31.0 ms | tight |
| 155 | `hq30-tri-grating` | opal | Three rotated gratings interfering into a silk moire. | 2.2 | ~132 | ~31.0 ms | tight |
| 156 | `hq30-ripple-pool` | deepsea | Radial ripples with distance fade. | 3.2 | ~193 | ~31.0 ms | tight |
| 157 | `hq30-vortex-swirl` | ultraviolet | Twisted spiral tunnel with depth fog. | 3.8 | ~225 | ~31.0 ms | tight |
| 158 | `hq30-warp-flow` | sherbet | Domain-warped plasma (row + cached column displacement). | 3.3 | ~197 | ~31.0 ms | tight |
| 159 | `hq30-lissajous-glow` | neon | Three glowing points on Lissajous paths. | 3.1 | ~188 | ~31.0 ms | tight |
| 160 | `hq30-beat-rings` | mint | Difference of two drifting zone plates; slow beat rings. | 2.8 | ~169 | ~31.0 ms | tight |
| 161 | `hq30-noise-cosmos` | twilight | Drifting bilinear noise nebula with sine shimmer. | 3.6 | ~215 | ~31.0 ms | tight |
| 162 | `hq30-chevron-flow` | copper | Mirrored chevrons crossed by a second current. | 2.6 | ~158 | ~31.0 ms | tight |
| 163 | `hq30-orbit-glints` | gold | Concentric orbits with radius-dependent travelling glints. | 2.9 | ~175 | ~31.0 ms | tight |

## HQ16 effects (IDs 164–187, target 16 fps)

| ID | Scene | Palette | Technique | Host µs / 4-row tile | Est. device µs / tile | Est. frame, stream+pipe | Meets target (est.) |
| ---: | --- | --- | --- | ---: | ---: | ---: | :---: |
| 164 | `hq16-planet-earth` | earth | Rotating lit planet: sphere table, noise continents, ice caps, rim and atmosphere halo, stars. | 6.8 | ~409 | ~31.0 ms | yes |
| 165 | `hq16-gas-giant` | copper | Banded turbulent giant with a drifting storm oval and Lambert terminator. | 7.0 | ~419 | ~31.0 ms | yes |
| 166 | `hq16-metaball-lava` | magma | Five lava blobs with a bright iso-surface rim. | 4.3 | ~256 | ~31.0 ms | yes |
| 167 | `hq16-brick-tunnel` | copper | Brick-textured tunnel with mortar, grain and a lit core. | 6.6 | ~396 | ~31.0 ms | yes |
| 168 | `hq16-cloud-flight` | RGB | Three-octave fBm clouds (finest octave only at edges) past a low sun. | 9.9 | ~592 | ~35.8 ms | yes |
| 169 | `hq16-ink-marble` | twilight | Horizontally domain-warped noise folded into marble veins. | 8.6 | ~516 | ~31.3 ms | yes |
| 170 | `hq16-julia-drift` | nebula | Fixed-point Julia set (10 iterations) with a drifting constant. | 7.8 | ~470 | ~31.0 ms | yes |
| 171 | `hq16-glass-orbs` | ice | Three refracting glass spheres with fresnel rims and highlights. | 4.3 | ~261 | ~31.0 ms | yes |
| 172 | `hq16-kaleido-texture` | prism | Twelve-fold kaleidoscope of a drifting two-wave texture. | 4.5 | ~268 | ~31.0 ms | yes |
| 173 | `hq16-chromatic-zones` | RGB | Separate drifting zone plates per colour channel. | 4.7 | ~283 | ~31.0 ms | yes |
| 174 | `hq16-warp-starfield` | RGB | Hyperspace streaks per angular sector with a glowing core. | 6.3 | ~380 | ~31.0 ms | yes |
| 175 | `hq16-aurora-hq` | aurora | Curtains with ray striations above a noise mountain ridge, stars. | 5.0 | ~301 | ~31.0 ms | yes |
| 176 | `hq16-ocean-sunset` | sunset | Low sun, glowing sky and a glittering perspective sea. | 2.4 | ~146 | ~31.0 ms | yes |
| 177 | `hq16-synthwave-hq` | synthwave | Ridge silhouette, striped sun, reflected sun on a neon floor, stars. | 2.2 | ~133 | ~31.0 ms | yes |
| 178 | `hq16-plasma-ball` | ultraviolet | Glass globe with four wandering filaments (per-frame filament table). | 3.1 | ~188 | ~31.0 ms | yes |
| 179 | `hq16-fire-noise` | fire | Rising two-octave turbulence shaped into flames. | 5.5 | ~330 | ~31.0 ms | yes |
| 180 | `hq16-caustics-rgb` | RGB | Caustic filaments with chromatic dispersion (spatial channel offset). | 4.2 | ~251 | ~31.0 ms | yes |
| 181 | `hq16-interference-rgb` | RGB | A shared grating plus one per colour channel. | 3.7 | ~224 | ~31.0 ms | yes |
| 182 | `hq16-twist-tunnel` | deepsea | Wavy, twisting tunnel with lit ribs and depth fog. | 5.2 | ~311 | ~31.0 ms | yes |
| 183 | `hq16-voronoi-glass` | prism | Jittered Voronoi stained glass with dark leads (F2-F1 edges). | 9.4 | ~562 | ~34.0 ms | yes |
| 184 | `hq16-ripple-rain` | ocean | Six raindrop rings spreading and fading on a pond. | 5.2 | ~312 | ~31.0 ms | yes |
| 185 | `hq16-dna-helix` | emerald | Three depth-shaded double helices with rungs (frame column cache). | 4.2 | ~254 | ~31.0 ms | yes |
| 186 | `hq16-nebula-hq` | nebula | Two-octave gas lit by a bright core, dust lanes and stars. | 9.3 | ~556 | ~33.7 ms | yes |
| 187 | `hq16-hologram-rings` | RGB | Chromatic concentric rings, counter-rotating arc segments, scanlines. | 6.5 | ~388 | ~31.0 ms | yes |

"Est. frame" is `max(60 × device tile, 30.72 ms) + 0.3 ms` for the zero-copy transport. "Meets target" is *yes* with ≥10% margin, *tight* within the target, and *no* otherwise. All of these are estimates.

## Host qualification (done)

- `tools/retro_catalog_check.cpp` built with `-DVLAB_RETRO_CATALOG=1 -DVLAB_RETRO_HQ=1` passes **188/188** at O2 and O3 under ASan/UBSan. It checks deterministic replay, motion between ticks 17 and 18, at least 4 colours, unique names and hashes, metadata, row-4 tiling, offset tiles and the lower-right edge, and that invalid inputs write nothing. Without `VLAB_RETRO_HQ` it still passes 140/140.
- The checker caught two defects during development, both fixed: a negative left shift (UB) at the Voronoi border, and beat-rings standing still between consecutive ticks.
- Native tick-17 hashes for IDs 140–187 are in `evidence/retro-hq-candidate-001/host-reference-tick17.csv`. Host tile costs are in `host-tile-cost.txt`, and per-effect PNG previews in `previews/`.
- The O2 and O3 target builds pass: static RAM 35,928 B (+6,336 B of per-frame caches over the catalog build), and application size 566,173 / 573,993 B (about 18% of the app partition).

## Luna: physical qualification sequence (COM28 only, after the MAC check)

```powershell
python tools/flash.py --profile O3 --firmware evidence/retro-hq-candidate-001/firmware-o3.bin --log evidence/retro-hq-candidate-001/flash-o3.log
python tools/capture.py --profile O3 --firmware evidence/retro-hq-candidate-001/firmware-o3.bin --output evidence/retro-hq-candidate-001/physical-id-selftest-001 --commands ID SELFTEST MEM LIST
# Zero-copy transport (the configuration HQ30 is designed for)
python tools/capture.py --profile O3 --firmware evidence/retro-hq-candidate-001/firmware-o3.bin --output evidence/retro-hq-candidate-001/physical-benchhq-stream-rows16-pipe1-001 --timeout 2400 --commands "XFER stream" "ROWS 16" "PIPE 1" BENCHHQ
python tools/retro_hq_report.py evidence/retro-hq-candidate-001/physical-benchhq-stream-rows16-pipe1-001 --output evidence/retro-hq-candidate-001/report-stream-rows16-pipe1-001
# Legacy transport (negative-control / comparison)
python tools/capture.py --profile O3 --firmware evidence/retro-hq-candidate-001/firmware-o3.bin --output evidence/retro-hq-candidate-001/physical-benchhq-legacy-rows4-001 --timeout 2400 --commands "XFER legacy" "ROWS 4" "PIPE 0" BENCHHQ
python tools/retro_hq_report.py evidence/retro-hq-candidate-001/physical-benchhq-legacy-rows4-001 --output evidence/retro-hq-candidate-001/report-legacy-rows4-001
# GRAM readbacks under the zero-copy transport for representative scenes
python tools/capture.py --profile O3 --firmware evidence/retro-hq-candidate-001/firmware-o3.bin --output evidence/retro-hq-candidate-001/physical-snapshots-stream-001 --commands "XFER stream" "ROWS 16" "PIPE 1" "SNAP 146" "SNAP 149" "SNAP 157" "SNAP 164" "SNAP 168" "SNAP 171" "SNAP 177" "SNAP 183"
```

Acceptance:

- `SELFTEST_RESULT,PASS,scenes=188,heap_ok=1`.
- `BENCH_HEAP integrity=1` in both groups.
- SNAP readbacks equal the native references, compared at tick 17 against `host-reference-tick17.csv` or the checker's PPM output.

Record per-scene p50/p95 for both transports. If a scene misses, report it as measured. Then decide between two options:

- Accept it at the lower measured rate.
- Make an explicit, documented quality reduction for that scene.

Do not change clocks.

## Visual review checklist (owner)

The host renders show these as the strongest pieces:

- **HQ30:** synthwave-grid, kaleido-bloom, zone-plate-duo, roto-plasma, orbit-glints, spiral-arms and polar-tunnel.
- **HQ16:** planet-earth, gas-giant, brick-tunnel, cloud-flight, glass-orbs, synthwave-hq, fire-noise, voronoi-glass, ripple-rain, dna-helix and nebula-hq.

Panel-specific things to check:

- Dither visibility on the ILI9341 at arm's length.
- Whether motion speed at the measured rate suits each piece. Animation is tick-based, so a slower frame rate plays the motion slower.
- julia-drift's framing.

## Files

| Path | Purpose |
| --- | --- |
| `src/hq_kit.h`, `src/hq_tables.cpp` | Toolkit and generated tables |
| `src/hq30_pack.{h,cpp}`, `src/hq16_pack.{h,cpp}` | The 48 effects |
| `src/retro_showcase_dispatch.{h,cpp}`, `src/retro_showcase_main.cpp` | IDs 140–187, `BENCHHQ*`, `galleryhq*` |
| `tools/gen_hq_tables.py` | Table generator (`--check` for reproducibility) |
| `tools/retro_hq_report.py` | Physical BENCHHQ report |
| `tools/retro_catalog_check.cpp` | 188-scene host checker when built with `VLAB_RETRO_HQ` |
| `evidence/retro-hq-candidate-001/` | Images, manifest, source snapshot, previews, host references |
