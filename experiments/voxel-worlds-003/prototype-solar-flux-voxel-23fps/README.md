# Solar Flux: voxel orbit study

**Status: host prototype plus isolated, unregistered target candidate.** The three presets are native 320×240 images with a centered convex solar globe, a starless black field and four warm magnetic filaments. The camera stays at a fixed apparent distance and the surface longitude and filament anchors move to suggest a close forward-facing orbital pass. There is no cockpit, text, HUD, test pattern, image scaling or smaller offscreen render. The target C++ has passed native parity and Xtensa syntax-only checks, but it has not had a full target build or physical timing qualification.

The requested **20 FPS floor in every preset** is an engineering target, not a result. Qualification uses a strict all-samples gate of `interval_us <= 50,000` after warmup. This prototype has not yet been target-built, flashed or measured on the CYD. Host operation counts cannot establish an ESP32 frame rate.

![Preset 2 native 320×240 preview](preview.png)

![Three preset frames side by side](preset-atlas.png)

![72-frame surface orbit and filament animation](motion.gif)

## Composition and presets

The 216×176 pixel photosphere is centered at `(160,126)`. Deliberate 4×4 pixel cells form a terraced voxel silhouette; the renderer still produces each pixel of a native 320×240 frame directly. The underlying disk is convex, with a warm radial limb, broad material plates, small pores and a few dark active regions. Four independent arch paths cross above and in front of the limb. Two are occluded by the globe as far-side loops; two remain bright on the near side. Their centers and bends drift at different rates while the globe keeps the same size and framing.

| Preset | Character |
|---|---|
| 0 — Crown Arc | Three broad active regions with long, separated warm loops. |
| 1 — Active Meridian | More irregular orange surface plates and a high far-side bridge. |
| 2 — Flare Braid | Higher crown, sharper local bends and a brighter amber near-side loop. |

All presets keep the same number of voxel candidates and four path buffers. Their worst-case geometry and rendering work are therefore bounded by the same limits.

## Reproduce and check

Requires Python 3 and Pillow. From the repository root:

```powershell
python experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/render.py --frames 72 --frame-ms 70 --preset 2
python experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/render_presets.py
python experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/test_render.py
python experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/export_target_tables.py
python experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/write_provenance.py
```

The host checks verify native dimensions, deterministic output, black empty-space borders, visible animation in all three presets and a shared bounded work shape. `export_target_tables.py` writes a packed 4bpp material atlas, a one-bit exact silhouette mask and integer radial/palette tables to the evidence folder and isolated source header. The split radial shading terms differ from an exact combined integer division by at most one unit; the separate silhouette mask preserves the block boundary exactly.

## Resource and work estimate

The host counters across the 72-frame loop average about 4,800 candidate cells, 1,879 occupied voxels and 30,064 face pixels. Each frame still emits 76,800 native output pixels, or 153,600 RGB565 bytes before any partial-update optimization. The 4 paths contain about 636 sampled columns per frame on average, bounded by 1,280.

| Target resource or operation | Estimate | Scope |
|---|---:|---|
| Packed 80×60 voxel color field | 2,400 B | Four-bit palette index per projected voxel cell; geometry data, not a finished low-resolution frame. |
| Mutable path-y arrays | 2,560 B | Four `int16_t[320]` arrays. |
| Path row masks, extrema, clipped x bounds, phase/frame/order/flags, horizon control and alignment | 288 B | Mutable metadata; excludes scene object and call stack. |
| **Scene arena state** | **5,248 B** | Includes per-path x bounds and explicit horizon state; `SceneInfo.state_bytes` now matches the exact allocation. No full-frame shadow buffer or per-frame heap allocation. |
| Packed 64×64 4bpp material atlas | 2,048 B | Read-only flash. |
| Radial terms + 257-entry shade LUT | 537 B | Read-only flash; terms are per native voxel column/row. |
| Exact stepped silhouette mask | 600 B | Read-only flash, one bit per 4×4 voxel cell. |
| Upper-limb y table | 320 B | Read-only flash; avoids square-root work for filament anchors. |
| Three 16-entry RGB565 palettes | 96 B | Read-only flash. |
| Four filament RGB565 triplets per preset | 72 B | Read-only core, main and halo colors. |
| Three presets × four `FilamentDef` records | 120 B | Read-only path geometry (each record is 10 bytes including alignment). |
| **Total read-only scene tables** | **3,793 B** | Atlas, shape/radial tables, palettes, filament colors and geometry. Check a target map for actual binary size. |
| Native output loop | 76,800 pixels/frame | Renderer output work, not a timing measurement. |
| Voxel material/radius lookups | ≤4,800/frame | One per projected 4×4 voxel cell, in `update`. |
| Filament point generation | ≤1,280/frame | Four bounded paths, at most 320 columns each. |
| Path-mask tests, one full-width span per row | 307,200 → 960/frame | Baseline tested four path bits at every pixel; candidate builds the active-path list once per row/span. Segmented DMA strips use the bound of four bit tests per `renderSpan` call. |
| Filament-y candidates, 192-frame integer model | Baseline mean 122,214–130,112; candidate mean 57,659–64,952; candidate max 65,342–74,833/frame | Candidate clips each active path to its inclusive x bounds. Counts are operation estimates, not target cycles or FPS. |
| Far-side silhouette checks, full-width spans | Candidate mean 7,234–8,691/frame | Candidate caches membership per 4-pixel cell along each far-side path. |

The application already uses DMA strips; the renderer writes directly to those RGB565 spans. `update` builds a packed palette-index field from the voxel map; `renderSpan` emits each native output pixel directly from those projected voxels, without scaling or a full-frame scratch image. The orbital phase shifts the atlas's horizontal coordinate without per-pixel trigonometry, square roots or division. Radius terms, exact silhouette, shade and color tables live in flash. `update` fills four fixed-size filament arrays from the shared sine table and stores each path's inclusive x bounds. Rendering checks the row's active-path mask once, preserves far-before-near order in a local list, paints the base span, then overlays each path only across its clipped x range. Far-side silhouette membership is cached by 4-pixel voxel cell. The new kernel is checked against a frozen pre-optimization C++ implementation.

`FrameContext.horizon_row` and `setHorizonRow(-1, params)` select the centered default; rows 32..144 set a persistent explicit view aim. A valid `RenderContext.horizon_row` overrides the stored aim for that span, while `-1` defers to the stored scene value. Solar Flux maps row 88 to zero shift and translates the whole unscaled image by `requested_row - 88` native pixels, clamped to ±239 for screen safety (the common control range yields ±56). Newly exposed screen edges are black. This is a view-aim translation, not a physical solar horizon. The native parity harness checks every accepted row against exact pixel translations and verifies immediate setter changes preserve the animation phase.

The `setHorizonRow(row, params)` hook stores the view row immediately and recomputes filament geometry at the existing phase using the current flare parameter. It does not advance phase/frame or rebuild the sun surface. The caller must serialize this state change with scene rendering; the app loop currently calls it after the preceding synchronous frame has drained.

## The 20 FPS budget

At 20 FPS the full-frame interval must stay at or below **50,000 μs on every measured sample**. A 320×240 RGB565 full-screen transfer contains 153,600 bytes. At a 40 MHz SPI clock, its wire-time lower bound is **30,720 μs**, leaving about **19,280 μs** for uncovered rendering and scheduling if the full frame is transferred without overlap. Meeting the target is therefore dependent on the real CYD DMA/presentation overlap, not merely on a low host operation count. Record `raster_us`, `present_us`, `wait_us` and `interval_us` separately, and test each preset with the same strip, transport and core settings. Do not report the 20 FPS floor as qualified until every post-warmup physical interval across each complete orbit is at or below 50,000 μs.

## Files

- `render.py` — integer geometry/material prototype and bounded path generator.
- `test_render.py` — deterministic, native-size, black-border, animation and work-shape checks.
- `render_presets.py` — three native-resolution examples and comparison atlas.
- `export_target_tables.py` — emits target-oriented tables from the same deterministic material map.
- `write_provenance.py`, `provenance.json` — source/artifact SHA-256 manifest and explicit host-only, not-physically-qualified scope.
- `path-work-counts.py`, `path-work-counts.json` — reproducible path-work model for baseline pixel checks and row/x-clipped paths; operation counts only.
- `native-parity-001/` — frozen C++ baseline, parity harness and raw output for full-row, irregular-span, and explicit horizon checks.
- `native-parity-001/xtensa-syntax-only.txt` — LX6 compiler and syntax-only command/result; not a firmware build.
- `SHA256SUMS.txt` — SHA-256 list for provenance inputs and `provenance.json` (the sum file does not hash itself).
- `target_tables.h`, `material-64x64-4bpp.bin`, `inside-mask-80x60-1bpp.bin` — generated flash data, not compiled firmware.
- `src/population/solar_flux_voxel.cpp`, `solar_flux_voxel.h`, `solar_flux_voxel_tables.h` — isolated unregistered `Scene` candidate; target compilation and hardware results are pending the root integration pass.
- `preview.png`, `preset-0.png` through `preset-2.png`, `preset-atlas.png`, `motion.gif`, `orbit-contact-sheet.png` — host visual evidence only.
- `work-counts.json` — per-frame host work counters, not CPU timing.

An isolated `Scene` candidate now exists in `src/population/solar_flux_voxel.cpp` with its generated flash tables beside it. It is not registered or physically qualified, and the target build is pending the unified integration build. Physical qualification must record the image/app hash and full tree fingerprint, first-frame self-test, `image_state=2`, heap/largest-block data, matched full-frame timing and visual acceptance. The physical baseline is the decision gate for the 20 FPS floor.
