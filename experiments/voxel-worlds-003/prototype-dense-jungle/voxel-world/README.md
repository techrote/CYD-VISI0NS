# Dense canopy: voxel-column jungle

This is a host-only jungle variant written in the same world-map and column
projection style as Amber Rift. The current attractive jungle remains the
separate host reference at `../preview.png`; the packed grass comparison is
at `../grass-atlas/`. Neither is modified by this variant.

This renderer uses a fixed 128×128 ground height/material map and projects
columns directly to a 320×240 indexed image. Trunks and canopy are occupancy
bits in eight vertical voxel bands per world cell. The ray marcher draws their
material spans while stepping through the map; it does not paste a polygon
forest over a completed ground image. There is no HUD, test overlay or
resolution scaling.

## Preview

![Voxel-column jungle, native 320×240 render](preview.png)

The 36-frame animation follows the same path and camera positions as the
baseline. Near-to-far column samples resolve each vertical screen row once;
upper foliage can occlude the sky while terrain fills only rows still open to
the ray.

![Voxel-column jungle, 36-frame host animation](motion.gif)

## Reproduce

Install Pillow and run from this directory:

```powershell
python -m pip install -r requirements.txt
python render_voxel_jungle.py
```

The script writes `preview.png`, `motion.gif`, `work-counts.json` and
`work-counts.csv`. It accepts `--frames`, `--frame-ms` and `--outdir`.
`render_voxel_jungle.py` imports only the parent host prototype's shared
terrain, palette and camera functions; the fixed map build and voxel
projection are implemented here.

## Fixed world layout

| Array | Representation | Bytes |
|---|---|---:|
| Ground height | 128×128 unsigned bytes, Q6 world height | 16,384 |
| Ground material | 128×128 packed four-bit ids | 8,192 |
| Vegetation columns | 128×128 bytes, eight occupancy bands | 16,384 |
| **World maps** | | **40,960** |
| Indexed frame | 320×240 bytes | 76,800 |
| RGB565 palette | 32×2 bytes | 64 |
| Per-ray occlusion scratch | 240 bits | 30 |
| **Fixed payload estimate** | | **117,854** |

Each vegetation byte uses bits 0–3 for trunk/branch slices and bits 4–7 for
leaf/canopy slices. Each slice represents 1.5 world units. Deterministic
ellipsoid stamps into this occupancy map generate tree centers, flared roots
and irregular canopy volumes. Palette material follows the vertical band and
distance fog. The ray marcher performs 95 fixed-depth map visits per screen
column, for exactly 30,400 cell visits per frame; it checks all eight
vegetation bits at each visit and writes only previously uncovered rows.

The fixed payload estimate is 16,384 bytes larger than the existing 101,376
byte voxel Arena before task stacks, driver allocations or any other scratch.
This host layout is therefore not yet an admitted CYD allocation. A target
port would need to decide whether the extra occupancy map belongs in static
SRAM, read-only flash, a compressed representation or a smaller vertical
resolution, then measure the actual heap and largest free block. The existing
Arena accounting cannot simply be reused unchanged.

## Deterministic operation counts

The generated map has 455 tree centers, 9,489 cells with vegetation, 2,267
trunk cells, 9,464 canopy cells and 25,966 occupied vertical voxels.
`work-counts.json` and `.csv` record map reads, band tests, projected span-row
checks and framebuffer writes per frame:

| Operation count | Mean / frame | Range across 36 frames |
|---|---:|---:|
| Ray-cell visits and each map-array read | 30,400 | fixed |
| Vertical occupancy-band tests | 243,200 | fixed |
| Combined vertical voxel spans | 21,683.97 | 20,463–22,349 |
| Projected span-row tests | 334,663.78 | 316,055–345,721 |
| Ground span-row tests | 43,652.44 | 43,521–43,840 |
| Voxel span-row tests | 291,011.33 | 272,485–302,043 |
| Indexed framebuffer writes | 73,370.67 | 72,527–74,093 |

Adjacent occupied bands of the same material class are merged before span
rasterization. Counts include the exact 30,400 ray-cell visits per frame.
They are source-level host algorithm counts, not instruction-cycle estimates.
Python's float projection and indexed pixel loops have very different costs
from the classic ESP32's compiled C++ path; none of these values is an ESP32
frame-rate measurement. No firmware build, flash or physical capture was done
for this study.

The optional grass sprite atlas is intentionally omitted here. The voxel
occupancy map already includes the forest understructure, keeping the cost of
column-projected vegetation distinct from the grass overlay's sprite reads
and indexed stores. A later optional hybrid should be measured separately.
