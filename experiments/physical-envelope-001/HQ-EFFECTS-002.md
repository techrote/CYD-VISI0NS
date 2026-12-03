# HQ effect packs 002: 24 effects at ~32 fps

**For:** Luna (physical qualification on the COM28 mission CYD)
**Branch:** `lab/cyd-retro-hq32-001`, stacked on `lab/cyd-retro-hq-001` (HQ30/HQ16, see [HQ-EFFECTS-001.md](HQ-EFFECTS-001.md)) and on the zero-copy transport
**Candidate:** [`evidence/retro-hq-candidate-002/`](evidence/retro-hq-candidate-002/README.md), which contains all 212 scenes
**Status:** host-validated, target-built, and physically exercised on COM28.
The firmware passes all 212 self-tests. The HQ32 stream/16/PIPE1 run passes
13/24 scene targets; HQ30 passes 17/24 and HQ16 passes 22/24. See the
[physical qualification report](evidence/retro-hq-candidate-002/PHYSICAL-QUALIFICATION-001.md).
Quality-preserving optimization is still pending.

![HQ32 contact sheet](evidence/retro-hq-candidate-002/previews/hq32-contact.png)

*Native host renders at tick 17, downscaled 2×. They are not LCD photographs.*

## Design budget

Luna's candidate-002 transport measurement sets the bar: `XFER stream`, `ROWS 16`, `PIPE 1`, with a worst p95 interval of 30.774 ms across 140 scenes and 36/36 of the 32-fps scenes passing.

- A full frame takes 30.72 ms on the wire at 40 MHz, against a 32-fps limit of 31.25 ms.
- That leaves no room for visible rendering. Each 16-row tile must render inside the ~2.05 ms its predecessor spends on the wire, and the next frame's first tile overlaps the previous frame's last transfer.

The HQ32 effects are held to **≤ 4.5 µs host per 4-row tile**, about half the DMA slot on device at the ~60× host-to-device factor. Measured costs are 1.2–4.5 µs. The one exception is lens-ripple-grid at 5.5 µs, about 64% of the slot.

They use the same fidelity toolkit as HQ30/HQ16: dithered 256-entry palettes, generated integer tables, polar and noise row walkers, and per-frame column caches keyed by tick. See HQ-EFFECTS-001.md.

**These effects are designed for the zero-copy transport.** With `XFER legacy`, expect roughly 26–27 fps, like every rich effect on that path.

## Effects (IDs 188–211, target 32 fps)

| ID | Scene | Palette | Technique | Host µs / 4-row tile | Est. device µs / 16-row tile | Share of 2.05 ms DMA slot |
| ---: | --- | --- | --- | ---: | ---: | ---: |
| 188 | `hq32-sunflower-spiral` | gold | Counter-rotating 13/21 phyllotaxis spirals with a radial glow. | 3.9 | ~946 | 46% |
| 189 | `hq32-twin-plane` | ice | Smooth-checker floor and ceiling receding to a glowing horizon (per-row depth, incremental u). | 3.0 | ~720 | 35% |
| 190 | `hq32-lens-ripple-grid` | neon | Neon grid seen through an expanding radial ripple. | 5.5 | ~1310 | 64% |
| 191 | `hq32-neon-hexagons` | neon | Three 60-degree triangle-wave gratings forming a drifting hex lattice. | 1.6 | ~377 | 18% |
| 192 | `hq32-tartan-weave` | candy + ocean | Twill-woven plaid: warp from a column cache, weft per row, 75/25 thread blend. | 1.2 | ~293 | 14% |
| 193 | `hq32-bubble-rise` | deepsea | Hashed bubbles with rims and highlights stamped per row over light shafts. | 1.9 | ~449 | 22% |
| 194 | `hq32-neon-ring-tunnel` | synthwave | Flying neon rings with counter-rotating gaps, fogged toward the core. | 2.7 | ~648 | 32% |
| 195 | `hq32-star-pulse` | sunset | Five-pointed star contours pulsing outward. | 4.5 | ~1073 | 52% |
| 196 | `hq32-rainbow-wobble` | prism | Full spectrum sheared by two row waves. | 1.6 | ~396 | 19% |
| 197 | `hq32-mandala` | opal | Sixteen-fold mirrored petals and rings. | 3.9 | ~938 | 46% |
| 198 | `hq32-lake-reflection` | twilight | Dusk sky with sun mirrored in rippling, darkened water. | 3.5 | ~845 | 41% |
| 199 | `hq32-checker-twister` | copper | Checked band twisting with height, shaded by depth. | 3.6 | ~862 | 42% |
| 200 | `hq32-diamond-rings` | sherbet | Two drifting Manhattan-distance zone plates. | 3.3 | ~782 | 38% |
| 201 | `hq32-spark-grid` | neon | Dim grid with sparks racing along horizontal and vertical lines. | 2.1 | ~497 | 24% |
| 202 | `hq32-desert-dunes` | gold | Three parallax dune ridges (column cache) under a hazy sun. | 2.5 | ~605 | 30% |
| 203 | `hq32-wave-layers` | deepsea | Five layered wave bands (column cache) with foam crests. | 3.3 | ~792 | 39% |
| 204 | `hq32-polar-checker` | ice | Counter-spinning smooth checker in angle/depth space. | 3.2 | ~768 | 38% |
| 205 | `hq32-smoke-wisps` | steel | Noise smoke drawn into upward-curling filaments. | 3.7 | ~888 | 43% |
| 206 | `hq32-digital-rain` | emerald | Falling procedural glyph columns with bright heads. | 2.5 | ~602 | 29% |
| 207 | `hq32-mirror-tiles` | aurora | Plasma folded into mirrored 80x80 tiles (incremental fold). | 3.1 | ~751 | 37% |
| 208 | `hq32-gravity-lens` | nebula | Star lattice bent around a dark lens with an Einstein ring. | 3.9 | ~924 | 45% |
| 209 | `hq32-radar-sweep` | emerald | Rotating sweep with fading trail, range rings and blips. | 2.7 | ~650 | 32% |
| 210 | `hq32-silk-ribbons` | twilight | Three twisting ribbons whose width follows their twist. | 2.7 | ~646 | 32% |
| 211 | `hq32-swirl-stripes` | synthwave | Barber-pole swirl tightening toward the centre. | 3.4 | ~809 | 39% |

The estimates assume the ~60× factor. The 30.72 ms wire time sets the frame time as long as the render share stays below 100%. Host timing noise is about ±30%.

## Host qualification (done)

- `tools/retro_catalog_check.cpp` built with `-DVLAB_RETRO_CATALOG=1 -DVLAB_RETRO_HQ=1` passes **212/212** at O2 and O3 under ASan/UBSan. It checks replay, motion, tiling, offset tiles, edges, metadata and unique hashes.
- UBSan caught one negative left shift in lens-ripple-grid during development, and it is fixed.
- Native tick-17 hashes are in `host-reference-tick17-hq32.csv`, host tile costs in `host-tile-cost-hq32.txt`, and PNG previews in `previews/`.
- The O2 and O3 builds pass: static RAM 40,928 B (the 6-lane column cache adds 5 KB), and application size 580,633 / 588,937 B.

## Luna: qualification sequence (COM28 only, after the MAC check)

```powershell
python tools/flash.py --profile O3 --firmware evidence/retro-hq-candidate-002/firmware-o3.bin --log evidence/retro-hq-candidate-002/flash-o3.log
python tools/capture.py --profile O3 --firmware evidence/retro-hq-candidate-002/firmware-o3.bin --output evidence/retro-hq-candidate-002/physical-id-selftest-001 --commands ID SELFTEST MEM LIST
python tools/capture.py --profile O3 --firmware evidence/retro-hq-candidate-002/firmware-o3.bin --output evidence/retro-hq-candidate-002/physical-benchhq32-stream-rows16-pipe1-001 --timeout 2400 --commands "XFER stream" "ROWS 16" "PIPE 1" BENCHHQ32
python tools/retro_hq_report.py evidence/retro-hq-candidate-002/physical-benchhq32-stream-rows16-pipe1-001 --output evidence/retro-hq-candidate-002/report-hq32-stream-rows16-pipe1-001
python tools/capture.py --profile O3 --firmware evidence/retro-hq-candidate-002/firmware-o3.bin --output evidence/retro-hq-candidate-002/physical-snapshots-hq32-001 --commands "XFER stream" "ROWS 16" "PIPE 1" "SNAP 188" "SNAP 190" "SNAP 197" "SNAP 198" "SNAP 202" "SNAP 208" "SNAP 209"
```

Optional:

- Run `BENCHHQ` (the HQ30 and HQ16 sets) on the same image and transport.
- Run `XFER legacy`, `ROWS 4`, `PIPE 0` with BENCHHQ32 as the comparison.

Acceptance:

- `SELFTEST_RESULT,PASS,scenes=212,heap_ok=1`.
- `BENCH_HEAP integrity=1`.
- SNAP readbacks equal the native tick-17 references.
- p95 interval ≤ 31,250 µs per scene.

Report any miss as measured. The scenes to watch are lens-ripple-grid, star-pulse, silk-ribbons and sunflower-spiral, which have the highest render share.

## COM28 physical results (2026-12-02)

The O3 package was guarded by MAC `b8:bb:11:82:b2:24`, installed at
`0x10000`, and verified by esptool. Runtime source digest and sketch MD5
match the manifest. The identity is ESP32-D0WD-V3 rev3.1, dual core at
240 MHz, 4 MiB flash, no PSRAM, ILI9341 320×240, SPI write 40 MHz. Clocks were
not changed.

- `SELFTEST_RESULT,PASS,scenes=212,heap_ok=1`; the 65,536-byte internal DMA
  allocation probe passed, with `HEAP_INTEGRITY,all=1`.
- `BENCHHQ32`, stream/16/PIPE1: 13/24 pass, worst p95 49,828 µs. Repeated:
  13/24 pass, worst p95 49,835 µs, same 11 misses, maximum paired p95 delta
  12 µs. The miss list is IDs 188, 190, 194, 195, 197, 203, 204, 208–211.
- `BENCHHQ32`, stream/8/PIPE1: 13/24 pass, worst p95 49,962 µs. Stream/4/PIPE1:
  11/24 pass, worst p95 50,184 µs. Legacy/4/PIPE0: 0/24 pass, worst p95
  61,969 µs. The 16-row stream/PIPE1 path remains best.
- `BENCHHQ`, stream/16/PIPE1: HQ30 17/24 pass (worst p95 44,102 µs); HQ16
  22/24 pass (worst p95 69,757 µs). Legacy/4/PIPE0: HQ30 9/24 (worst
  57,269 µs), HQ16 17/24 (worst 84,285 µs).
- Seven representative HQ32 GRAM readbacks compare exactly to the packaged
  native-size preview references at all 76,800 RGB565 pixels.

The physical data overturns the host-to-device cost extrapolation for 11 HQ32
scenes and a subset of HQ30/HQ16. Transport overlap helps, but the renderer
itself is still the limit in these scenes. Keep the current outputs and
hashes as the quality baseline; optimize them before changing defaults or
relaxing the declared target.
