# Tidelock Chasm: low-camera voxel prototype

This isolated prototype explores a close, ground-level passage through a
meandering canyon. It is rendered directly at 320×240 with a 128×128 height
field, a compact material id map and front-to-back column projection. The
camera rides just above the floodplain; the river, stepped sediment and dark
basalt shoulders provide distinct depth bands. Crystal needles rise above the
shoulders as scale cues around the moving channel.

## Preview

![Tidelock Chasm native 320×240 preview](preview.png)

The animation shows the camera advancing and yawing along the canyon bend while
the water and crystal highlights move. The image has no HUD or text overlay.

![Tidelock Chasm native-size animation](motion.gif)

## Reproduce

From this directory:

```powershell
python -m pip install -r requirements.txt
python render.py
```

The output files remain 320×240. Change the animation length with
`--frames 48`; choose another output directory with `--outdir path`.

The embedded route's fixed-point phase can be checked from this directory
without regenerating the preview:

```powershell
python render.py --check-embedded-centerline
```

This reads the exact 256-entry Q15 sine table used by firmware, evaluates all
128 map rows for each preset with the embedded integer interpolation and signed
division rules, then checks row variation and per-preset SHA-256 digests. The
expected row digests are `679720ac…3ca75920` (Tidelock Chasm),
`9bec9938…cd05bd6f` (Obsidian Fault), and `355d4e86…f55c3f94` (Amber Reach).

## Construction notes

- The canyon bends at two spatial scales. The camera follows its tangent, so
  near-field banks move laterally while the distant chasm remains framed.
- Height bands step outward from water to mudflat, sediment terrace, basalt
  buttress and plateau. A small number of narrow crystals rise above the
  shoulders to help judge depth and height.
- Water ripples animate in world coordinates. Rock stripes and terrain grain
  stay anchored to the map to avoid screen-space shimmer.
- Distance fog blends toward a violet horizon color. Twilight sky leaves a
  narrow opening between the high canyon shoulders.

## Embedded population port

The `preview.png` and `motion.gif` remain a **host-only visual experiment**.
`render.py` uses Python/Pillow, floating-point trigonometry, a 16 KiB shade
map and per-pixel palette calculations; those costs and colours are not target
performance claims. The embedded implementation is a separate renderer in
`src/population/tidelock.cpp` with three selectable presets:

- **Tidelock Chasm** — the broad meandering river and layered rust canyon.
- **Obsidian Fault** — a tighter, higher-sided channel with darker strata.
- **Amber Reach** — a wider channel and warmer, lower canyon shoulders.

The firmware scene reuses the current 101,376-byte voxel Arena exactly:
16,384 height bytes, 8,192 packed material bytes and 76,800 indexed-frame
bytes. It allocates no shade map. Height generation, the tangent camera and
projection use integer coordinates and the shared fixed sine table; depth
division uses a small flash-resident reciprocal table. Lighting comes from
neighboring height samples while projecting, and output expands through the
existing Foundation RGB565 palette. These embedded substitutions change the
host preview's precise shading and crystal detail while preserving its low
camera, winding route and distinct canyon profiles.

The route phase uses two table-phase units per Q8 position unit: one complete
65,536-unit sine turn spans `128 * 256` map-position units. A prior scale of
512 completed two turns per integer row and therefore aliased the centerline
to a constant. The corrected firmware uses scale 2. The prototype files were
not regenerated during this correction; the preserved native preview is
320×240 with SHA-256
`E7CA5D3A882D61FA4E12A810AF6356BA6919B0BBF5E73F65FE805A0F03CC1172`.

The firmware implementation has not been flashed or physically qualified. A
successful build establishes compilation only; it does not establish CYD FPS,
SRAM fragmentation after display startup, or owner visual acceptance. Measure
all three presets on hardware before treating this port as qualified.
