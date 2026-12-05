# Echo Caldera: flooded monastery approach

Echo Caldera is a native-resolution, low-camera voxel-world prototype. The
camera enters through a breach in a broken volcanic rim, follows a drowned
basalt causeway and approaches the open colonnade of an abandoned geothermal
monastery. Teal spring water, ochre mineral seams and distant vent flames give
the dark ring cliffs depth cues without a HUD or screen-space decorations.

## Preview

![Echo Caldera, native 320×240 host render](preview.png)

The short loop advances along the water beside the causeway. Its frames remain
320×240; the renderer does not scale the image.

![Echo Caldera, 36-frame host animation](motion.gif)

## Reproduce

From this directory, install Pillow and render the preview and animation:

```powershell
python -m pip install -r requirements.txt
python render.py
```

The default output is `preview.png` and `motion.gif` in this directory. To
change the animation length or output directory:

```powershell
python render.py --frames 48 --frame-ms 90 --outdir output
```

The preview is frame zero, at the mouth of the caldera breach. The animation
contains 36 frames by default and glides from the outer pass toward the flooded
inner ring. Water waves and the small vent glows move in world coordinates.

## Renderer notes

- Output is indexed colour at exactly 320×240. Each screen column marches a
  front-to-back ray through a 128×128 height and material field, then fills the
  newly exposed vertical span.
- The host world is created from procedural smooth noise, radial terrain bands,
  squared monastery ruins, asymmetric vent stacks and a raised basalt path.
- The palette keeps sky, water, basalt, silt, masonry, ochre and vent colours in
  separate bands. Slow world-space wave terms animate the water; rock seams and
  wear stay attached to the terrain.
- `render.py` uses Python lists, floating-point math, Python `sin`/`hypot`, a
  temporary shade map and per-frame image allocation. Those choices are for
  legible authoring and are **host costs**, not CYD timing measurements.

## Embedded representation proposal

The geometry is deliberately authored so its basic world can fit the existing
101,376-byte voxel Arena. A port could use:

| Data | Proposed representation | Bytes |
| --- | --- | ---: |
| Height field | 128×128 unsigned bytes | 16,384 |
| Material field | 128×128 four-bit ids | 8,192 |
| Native indexed frame | 320×240 bytes | 76,800 |
| **Total** | | **101,376** |

The seven material ids fit in four bits. Terrain relief can be computed from
neighboring height samples during projection rather than storing the host's
extra 16 KiB shade map. A target renderer could use incremental fixed-point
column rays, the shared sine table for water modulation, and the existing
palette expansion path. Keep the 256-entry colour palette in flash if that
matches the application architecture. Do not allocate a host-style floating
point wave table or a full RGB565 frame buffer alongside the indexed Arena.

This is a **representation proposal only**. There is no embedded renderer,
target build, CYD flash or physical performance result in this prototype. The
height map is currently generated with floating-point radial distance and
noise, and its colour, camera response and animated water will differ if
ported to fixed-point integer code. The 101,376-byte total describes the three
Arena arrays only; it does not include renderer state, palette storage, task
stacks or driver allocations. CYD SRAM availability and frame rate must be
measured on the actual firmware before accepting the port.
