# Solar Flux: voxel photosphere orbit study

Solar Flux is a host-only scene study for a low-flying probe orbiting close to
the Sun. The current composition centers the convex, terraced photosphere in
the view and gives its irregular warm flux filaments the strongest contrast.
Space beyond the limb is pure black with no stars. There is no cockpit, ship,
HUD, text, or test-pattern overlay.

The supplied image `wip-reference-2026-12-04.png` is the visual continuity
reference from the conversation, not a physical CYD capture. Its recorded
SHA-256 is `E74FF2F201821C70464BD156C45444533EC0D99778A011F3202A8A17F9A0BCB7`.

The centered, filament-led revision cue is preserved as
`centered-filament-reference-2026-12-04.png` (SHA-256
`5BC30992B9F5FB200CD9EF0F0BF1E5A2DE0664E43C4F80D0B37FB50D695A63F0`).

## Preview

![Solar Flux, native 320x240 frame](preview.png)

The loop contains 144 native 320x240 frames at 50 ms per frame (7.2 seconds).
The camera follows a full orbit, aiming radially inward to keep the
photosphere centered. Small radial and altitude changes add parallax without
a zoom effect. The renderer does not scale a smaller image; palette colors are
quantized to RGB565 precision.

![Solar Flux camera orbit and world-anchored flux](motion.gif)

The six-view contact sheet samples the orbit at one-second intervals:

![Solar Flux orbit contact sheet](orbit-contact-sheet.png)

## Reproduce

From this directory:

```powershell
python -m pip install -r requirements.txt
python render.py
```

By default, `render.py` writes `preview.png` and `motion.gif` beside itself.
`--frames`, `--frame-ms`, and `--outdir` control orbit sampling, animation
timing, and output location. For example:

```powershell
python render.py --frames 72 --frame-ms 70 --outdir out
```

## World representation and rendering

- A 128x128 heightfield stores the upper half of a radial convex cap. Its
  height is `sqrt(1-r²/R²)` over a 58-cell radius, with two-cell terracing,
  low-frequency mottling, cell-scale granules, faculae, dark sunspots, and a
  narrow orange limb. This reverses the canyon-like profile of Amber Rift.
- The renderer projects one horizontal ray per native screen column and
  examines at most 112 world cells from near to far. Projected voxel tops
  update a column ceiling, leaving black space outside the mapped photosphere.
  A camera that starts outside the map continues its bounded ray until it
  enters the heightfield.
- The probe follows a circular path outside the cap and aims radially inward,
  keeping the photosphere centered as the camera orbits. A small radial wobble
  and independent altitude bob add motion without a zoom effect.
- Four active regions are fixed in world coordinates. Each has one irregular
  tangential arch sampled at 49 points. Their positions, spans, lifts, and
  curvature vary independently, so the opening view avoids mirrored loops
  crossing at the center. Only paths ahead of the camera are projected. Sparse
  height checks hide far-side sections behind the limb, and
  the visible line is drawn directly into the indexed frame with a
  red-orange-gold emission palette, a compact halo, and a bright intermittent
  core. There are no cool accent strands or background star pixels, so the
  filament loops stay visually dominant. No full-screen RGBA overlay is
  allocated.
- The host implementation uses floating point and Pillow for scene creation;
  the solar filaments are artistic geometry, not a physical magnetic-field
  simulation.

## Target memory and work estimate

This is a host-only prototype. It has **not** been ported, built for an ESP32,
flashed, or measured on the LCD. The following are representation and loop
bounds, not measured FPS or validated target timings.

| Target storage | Bytes | Notes |
|---|---:|---|
| 128x128 heightfield | 16,384 | One byte per height |
| 128x128 packed material ids | 8,192 | Four bits per cell; six ids including air |
| Native indexed frame | 76,800 | One byte per 320x240 pixel |
| **World plus indexed frame** | **101,376** | Excludes stacks, globals and display scratch |
| Optional 16-row RGB565 transfer strip | 10,240 | Only if the display transport needs a separate strip |
| Target RGB565 palette | 512 | 256 entries in flash; emission entries occupy only a few of them |

The renderer stores a host shade list for convenience; a target can derive
relief from neighboring heights while building or traversing the map. The
four 49-point arches should be generated incrementally from fixed-point
parameters and a sine table, so their host tuple lists are not target RAM
requirements. No starfield storage is required.

The main terrain loop performs at most 320 x 112 = 35,840 height/material
probes per frame. Four paths contribute at most 196 projected points. A
point's sparse occlusion walk is capped below 56 more height probes, giving a
conservative upper bound of 10,976 occlusion probes plus the point samples.
Four paths with 48 segments each produce at most 192 line segments. Both
endpoints must be inside the viewport, so a Bresenham segment takes at most
320 steps: at most 61,440 line steps, each attempting five indexed-pixel
writes for the halo, strand, and core. The panel transfer remains an
independent bandwidth cost. The target implementation should measure terrain,
filament, palette expansion, and LCD transfer separately before making
performance claims.

## Files and provenance

- `render.py` — deterministic 128x128 convex heightfield, column projection,
  world-space filament path generation, and indexed emission drawing.
- `preview.png` — frame zero from the default 144-frame render.
- `motion.gif` — the corresponding full orbit at 50 ms per frame.
- `orbit-contact-sheet.png` — six native-resolution views sampled from the
  loop; it is a review sheet, not a device frame.
- `wip-reference-2026-12-04.png` — preserved visual baseline supplied in chat;
  it is not a physical screenshot.
- `centered-filament-reference-2026-12-04.png` — preserved composition cue
  supplied in chat; it is not a physical screenshot.

Reproducible output command: `python render.py --frames 144 --frame-ms 50`.

This delivered render was generated with Python 3.13.16 and Pillow 13.0.0.
SHA-256 provenance:

| Artifact | SHA-256 |
|---|---|
| `render.py` | `5C1B7B0C6A7CD2223BF0DE68B7DA17D88A5DD4B37F95B9B22CF1A7BC805A0000` |
| `preview.png` | `8C085D9E3B0589F64D8291646737F6701E064034E33FF58B12FAF7D284452268` |
| `motion.gif` | `476ED7FED33201C6686051CE41FD050DAB446A7562642015277F264AAAC3E6D2` |
| `orbit-contact-sheet.png` | `19C5F5D2AAB86BE586B3ACBFD5FD42E3E55E3B967F00F1EB75256670CF9E96C1` |
