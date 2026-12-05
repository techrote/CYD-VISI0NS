# Dense canopy: low jungle flythrough

This is a native 320×240 indexed-colour scene study for the CYD. The camera
threads a winding forest path at low height. Emergent trunks, broad crowns,
palm-like fronds, hanging lianas and an understory of ferns overlap in depth;
a small mist opening in the canopy gives the route a distant focus. The scene
has no HUD, labels, test pattern or image scaling.

## Preview

![Dense canopy, native 320×240 render](preview.png)

The 36-frame loop moves forward through the route; trees and understory shift
with perspective while the terrain, plant placements and path stay attached to
world coordinates.

![Dense canopy, 36-frame host animation](motion.gif)

## Reproduce

Install Pillow and render the preview and animation:

```powershell
python -m pip install -r requirements.txt
python render.py
```

`render.py` writes `preview.png` and `motion.gif` beside itself. The animation
defaults to 36 frames at 90 ms per frame. Use `--frames`, `--frame-ms` and
`--outdir` to vary the host preview.

## Scene representation

- The output is exactly 320×240 and uses a fixed palette with up to 32 RGB
  entries. The renderer builds a paletted image directly; there is no
  post-render resize or dithering.
- The ground is sampled as a height/material field along perspective rays.
  A deterministic path curve and low-frequency terrain noise make the route
  wind through the scene.
- Tree locations and shapes come from a fixed hash of row and column. Four
  silhouette families vary between emergent trees, broad crowns, buttressed
  trunks and palm-like fronds. Uneven crowns, bark marks and hanging lianas
  break up the silhouettes. Ground plants are depth-sorted with the trees.
- Geometry is drawn back-to-front over the indexed ground plane. Palette
  changes with depth to keep the far canopy hazy and the foreground foliage
  distinct.

The Python version is an art prototype, not target firmware. It uses floating
point projection, `sin`, bilinear value noise, Python dictionaries, repeated
terrain sampling, Pillow polygon rasterization and a full indexed host image.
Those host costs cannot be read as ESP32 timing. The fixed placements and
palette make it straightforward to compare native renders and refine the scene
without random changes between runs.

## CYD port hypothesis and limits

The existing 101,376-byte voxel Arena is already accounted for by a 128×128
height field (16,384 bytes), packed four-bit ground materials (8,192 bytes) and
a 320×240 indexed frame (76,800 bytes). A 32-colour RGB565 palette would need
64 bytes. The scene can avoid a full tree array by deriving nearby tree
instances from the same row/column hash and drawing rows back-to-front. A
bounded row cursor and a small fixed visible-object list would need extra
scratch RAM; the present Arena total does not include that scratch, task
stacks or display driver allocations.

A target implementation would need a bounded count of visible trunks and
crown spans, integer projection, fixed-point path/noise, and profiling of
palette and material work. The host uses more than a hundred potential tree
instances around the camera and paints polygons after ground projection; that
approach has not been ported or measured on the ESP32. No firmware build,
physical display capture or frame-rate result is claimed here. In particular,
the candidate's measured terrain cadence cannot be assumed to cover the added
tree/canopy drawing cost. This study still needs a CYD implementation, a
matched O2/O3 capture and physical visual review before adoption.
