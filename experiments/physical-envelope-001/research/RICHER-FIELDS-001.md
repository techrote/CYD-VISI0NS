# Richer fields 001: eighteen native optical demonstrations

These are original CYD procedural fields using the existing repository's
`hq_kit.h` integer sine table, palette tables and RGB565 dither. They have no
external donor assets. Host checks and previews establish deterministic output
and tile equivalence; physical frame rates and panel appearance remain for the
integrating COM28 campaign to measure.

## Specimens

| Local ID | Name | Distinct construction |
| ---: | --- | --- |
| 0 | silk-lagoon | Broad separable advection bends a diagonal reflection carrier. |
| 1 | iridescent-chevron | Two nested triangular phase planes create moving mirrored facets. |
| 2 | velvet-caustics | Crossed sinusoidal product creates bright caustic cusps. |
| 3 | woven-titanium | Alternating warp/weft cells select curved metallic reflection bands. |
| 4 | prism-macrocells | Nearly matched carriers multiply into low-frequency envelopes. |
| 5 | lenticular-folds | Triangular folds bend around a smooth independent underlayer. |
| 6 | contour-aurora | Broad curtains carry finer independently deformed contour lines. |
| 7 | diamond-veins | Warped Manhattan-distance contours intersect travelling phase veins. |
| 8 | liquid-tartan | Soft warp/weft products make flowing intersecting coloured ribbons. |
| 9 | aperture-spiral | Two counter-moving angular/radial planes create a rotating aperture. |
| 10 | concentric-membrane | Squared-radius waves merge with asymmetric diagonal perturbation. |
| 11 | phase-crystals | Minimum of two phase triangles meets a third oblique faceting plane. |
| 12 | ribbon-garden | Absolute wave ridges modulate an independent crossing field. |
| 13 | magnetic-weave | Two Boolean modifier planes invert and blend a continuous field. |
| 14 | relief-chrome | Gradient-like crossed slopes drive smooth metallic reflections. |
| 15 | opal-dunes | Broad displacement dunes carry thin chromatic relief. |
| 16 | ember-brocade | Warm crossed moire with slowly travelling wave highlights. |
| 17 | chromatic-petals | Six-lobed angular displacement bends radial iridescent colour. |

The default parameters are phase=0, scale_q8=256, speed=2, hue=0, amount=128,
quality=0. Increasing spatial scale exposes fine optical interference; decreasing
it makes broader deformation. Hue rotates colour without changing field
geometry. Speed controls time advance, and zero speed freezes the field.
Amount controls local deformation on applicable scenes. Its effect is not
defined as a universal layer count. `quality=1` currently preserves the exact
quality-0 output; no approximation has been introduced into this pack.

Some specimens intentionally have sharp faceted, Boolean, or cyclic-palette
boundaries. These are spatial structures. None alternates the entire frame
between contrasting colours as a temporal strobe. There is no text, test overlay,
scaled backing image or upsampled framebuffer on the target display.

## Computational and memory model

`Axis` scratch uses 320×8 + 240×8 = **4,480 bytes** of static internal storage.
A complete cache key compares tick and every parameter field. Each frame
precomputes native x/y coordinates, sinusoidal values and squared-radius terms.
Tile splits reuse the same prepared axes. RGB565 expansion is done only at
the output pixel. Pixel formulas have no division or floating point.

The scratch cache belongs to one rendering task and is **not reentrant**. To
partition pixels across cores, prepare/publish immutable axes before signalling
workers or give each worker its own cache. Do not call this cache concurrently
with different parameter keys. Its scene-independent preparation allows scene
switches at the same tick and parameters without invalidating axes.

Integration requires `richer_fields.cpp`, its header, the root-owned
`richer_effects.h` containing `vl::RicherParams`, and existing `hq_tables.cpp`.
Exported functions are `richerFieldsName(id)` and `renderRicherFields(...)`.
Local IDs are 0 through 17; the integrating dispatcher owns global IDs.
Invalid rectangles, null buffers and out-of-range scene IDs return without
writing output. The existing HQ polar table is used by scenes 9 and 17; linking
these scenes retains that table's flash storage.

## Host evidence and reproduction

`tools/richer_fields_check.cpp` verifies all eighteen scenes at ticks 0, 17,
120 and UINT32_MAX. Full-frame output must equal strips of 4, 8 and 16 rows and
an offset 37×9 rectangle; canaries bound writes. All scenes have distinct frame
hashes, change between ticks 17 and 120, contain at least fifty RGB565 colours,
and freeze when speed=0. Extreme phase, scale, hue, speed, amount and quality
cases check that preparation and tiling remain valid.

GNU Windows O2/O3 builds with `-Wall -Wextra -Werror` pass. GNU Windows
`-fsanitize=undefined -fsanitize-undefined-trap-on-error` and Ubuntu GNU
`-fsanitize=undefined -fno-sanitize-recover=undefined` pass the same checks.
The captured logs and PNG previews are in
`evidence/richer-effects-001/fields-host/`. Identical frame hashes across those
builds establish the retained host samples' equivalence.

Example build from the repository root (substitute the local compiler path):

```powershell
g++ -std=c++17 -O3 -Wall -Wextra -Werror `
  experiments/physical-envelope-001/tools/richer_fields_check.cpp `
  experiments/physical-envelope-001/src/richer_fields.cpp `
  experiments/physical-envelope-001/src/hq_tables.cpp -o richer-fields-check.exe
./richer-fields-check.exe experiments/physical-envelope-001/evidence/richer-effects-001/fields-host
```

`contact-sheet.png` is a host preview of tick 17 with names in surrounding
host-only margins. Images are not LCD readbacks or physical photographs.
Physical smoothness acceptance must use completed-frame interval distributions,
deadline misses and displayed-motion review from the final firmware.
