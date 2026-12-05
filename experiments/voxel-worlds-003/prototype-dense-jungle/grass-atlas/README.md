# Dense canopy: packed grass-atlas variant

This isolated alternative keeps the parent jungle prototype as its visual
baseline. It uses the same 320×240 camera path, terrain, sky and tree generator,
but replaces the baseline's procedural fern polygons with small packed grass
stamps. The baseline files and their images are unchanged.

## Matched preview

![Grass atlas variant, native 320×240 render](preview.png)

The 36-frame animation uses the same camera position at each matching frame in
the baseline. The grass clumps are world-locked, so foreground stamps move
quickly through the view and distant texture remains small.

![Grass atlas variant, 36-frame host animation](motion.gif)

## Reproduce

Install Pillow and run from this directory:

```powershell
python -m pip install -r requirements.txt
python render_grass_atlas.py
```

The script writes `preview.png`, `motion.gif`, `work-counts.json` and
`work-counts.csv`. It accepts `--frames`, `--frame-ms` and `--outdir`. The
renderer imports the adjacent parent `render.py` for the shared world, palette
and camera functions, and contains the alternate grass atlas and stamping
path.

## Atlas and deterministic work

The six pre-baked shapes use two bits per texel: 0 is transparent, and 1–3
select shadow, leaf and highlight palette colors. Each shape is stored in both
left/right orientations, so target drawing does not need runtime scaling or
per-pixel mirroring.

| Size tier | Native dimensions | Bytes each | Normal + mirror |
|---|---:|---:|---:|
| Near | 13×17 | 56 | 112 |
| Mid | 9×12 | 27 | 54 |
| Far | 5×7 | 9 | 18 |
| **Packed texel payload** | | | **184** |

`work-counts.json` records every frame's stamp count, in-bounds atlas texel
visits, nontransparent mask visits and indexed framebuffer writes. Across this
36-frame path, the variant averages:

| Counter | Mean / frame | Range across 36 frames |
|---|---:|---:|
| Grass stamps considered | 564.67 | 550–584 |
| Stamps touching the screen | 493.33 | 480–509 |
| In-bounds atlas texel visits | 25,126.42 | 24,126–26,521 |
| Nontransparent pixel writes | 15,617.69 | 15,039–16,403 |

The payload is 184 bytes before descriptors and palette lookup metadata. A
firmware port can place the packed arrays in read-only flash. A minimal fixed
descriptor table and four palette indices add a small representation overhead;
exact compiled size depends on the target types and linker placement. The
reported write count includes overdraw where grass stamps overlap; it is not
the count of unique screen pixels.

For scale, the shared ground ray loop visits exactly 44,160 screen positions
per frame (320 columns × 138 rows). The grass path therefore performs about
25.1k packed source-texel checks and 15.6k nontransparent stores per frame, in
addition to the unchanged ground and tree work. These are source-level
algorithmic counts, not a cycle model. At 30 presents per second they would
correspond to about 754k mask checks and 468k indexed stores per second, before
accounting for branch, depth ordering, address calculation, ground shading,
tree drawing or LCD transfer.

## Port recommendation and limits

The atlas is cheap to store and gives dense foreground texture without
expanding a per-pixel terrain material map. Its deterministic cost is also
bounded and easy to vary by changing world-grid density or dropping the near
tier. The main risk is the roughly 25k source-cell visits plus 15k writes per
frame: this adds meaningful memory traffic to the existing ground and tree
work, and the current counters do not include sorting or projection. Keep it
as an optional grass renderer until an O2/O3 ESP32 build and matched physical
capture show the frame-time cost. A 1bpp version would halve atlas payload to
92 bytes if the sprite used one mask color per stamp, at the cost of some
leaf-shade variation; it would still require the same per-stamp geometry and
pixel-loop overhead.

The image was generated on the host using Python, floating-point projection,
Pillow and the shared host terrain sampler. Host render duration is deliberately
not reported as device FPS. Only the deterministic stamp/pixel counters above
are portable enough to inform the first firmware implementation; actual CYD
cadence must be measured on the board.

## Packed-span compositor experiment

`render_grass_atlas.py` now has three stamp modes: the original flat `packed`
path, `row-byte` which skips zero 2bpp groups, and `spans` which stores
precomputed nontransparent row runs. Reproduce the candidate with:

```powershell
python render_grass_atlas.py --stamp-mode spans --outdir spans
python render_grass_atlas.py --stamp-mode row-byte --outdir row-byte
```

The 36-frame `spans/` loop is pixel-identical to the flat packed loop at native
320×240. For the grass stamp kernel, the baseline visits 25,126 atlas texels
per frame on average and performs 15,618 writes. The span candidate decodes
only those 15,618 nontransparent texels and examines 4,523 span descriptors
per frame. That exchanges about 9,509 per-texel zero checks for 4,523
descriptor checks; it is a plausible way to reduce branchy transparency work,
but the counters do not prove lower ESP32 cycles or higher FPS.

The 102 precomputed descriptors plus row metadata and aligned 2bpp payload use
598 bytes in the stated byte-packed representation, versus 184 bytes for the
flat 2bpp atlas. This is an extra 414 bytes of read-only data. The row-byte
candidate uses 236 bytes and checks 9,275 source bytes per frame, but it also
decodes values from nonzero groups and has no demonstrated operation or timing
advantage over spans. Both animation GIFs were compared frame-by-frame against
the packed reference and matched exactly. Evidence and generated previews are
in `spans/` and `row-byte/`.

`spans/compare-packed-vs-spans.json` contains the 36-frame comparison totals.
The experiment remains host-only. The next useful step is a small C++ target
kernel behind an optional grass mode, with direct LCD/device timing and heap
measurements before considering it for the main canopy scene.
