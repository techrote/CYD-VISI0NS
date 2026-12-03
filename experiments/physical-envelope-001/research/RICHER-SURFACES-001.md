# Richer surfaces pack 001

These 18 original procedural studies form the liquid/texture half of the
richer-effects comparison firmware. Each is evaluated at native 320×240 pixels
and emitted directly as dithered RGB565. The pack uses the repository's integer
HQ lookup tables; it imports no shader or game assets. There is no simulation
grid, framebuffer resampling, pixel noise, text overlay, or alpha-buffer layer.

## Reimplementation card

The entry point is `vl::renderRicherSurfaces(dst,x,y,w,h,tick,id,params)` in
`src/richer_surfaces.cpp`. Valid tiles are contained within the LCD rectangle;
invalid dimensions, scene IDs, and null destination pointers cause no write.
The caller owns output storage and DMA lifetimes. The function is synchronous
and uses one shared cache, so simultaneous calls from separate cores require
external serialization or one cache per core. The gallery uses one foreground
renderer.

Coordinates are `u=((x-160)*scale_q8)>>7` and
`v=((y-120)*scale_q8)>>7`. A 1024-entry sine table returns signed Q12 values.
Animation phase is `((phase>>6)+tick*speed)&1023`, giving bounded unsigned
wrap behavior. Per-column sine terms and coordinates are prepared once for
each full `(tick,scene,params)` key; per-row sine terms bend the pixel field.
This saves repeated spatial math and table fetches without changing resolution.

Controls are phase (Q16 turn), scale_q8 (defensively clamped 64–1024), speed
(0 freezes the time field), hue (palette-index offset), and amount (0–255,
domain-bend amplitude). `quality=1` currently aliases quality=0 exactly; this
pack has no approximation mode. A control may influence only the constituent
fields that use it; hue always affects the output palette. Do not interpret
the quality flag as an unmeasured speed optimization.

The scalar field becomes a 0–255 palette coordinate, clamped before the hue
offset. The HQ palette's spaced RGB888 word receives a fixed 4×4 ordered
dither and becomes RGB565. Dither stays anchored in native screen coordinates
for exact arbitrary tiling. No random dither or time-varying sparkle is added.

## Scene vocabulary

| Local ID | Name | Structure | Palette |
| ---: | --- | --- | --- |
| 0 | liquid-glass | Nested rounded lenses with broad reflected light | Ocean |
| 1 | abyss-caustics | Absolute folded sum producing thin crossed ridges | Deepsea |
| 2 | opal-silk | Curved narrow threads over a second diagonal reflection | Opal |
| 3 | molten-chrome | Product normals with an independently moving highlight | Copper |
| 4 | petrol-marble | Nested sine lobe deformation with iridescent bands | Prism |
| 5 | cobalt-eddies | Polar spiral filaments with angle/radius modulation | Ocean |
| 6 | aurora-volume | Long vertical folded curtains and row light envelope | Aurora |
| 7 | jade-cells | Rounded absolute-sine cell walls | Emerald |
| 8 | ember-continents | Dark regions bounded by luminous narrow contours | Magma |
| 9 | glacial-fracture | Difference creases and broad diagonal refraction | Ice |
| 10 | velvet-smoke | Soft full-field nested twists with subdued broad light | Twilight |
| 11 | steam-organza | Sheer irregular folds and translucent-looking crosslight | Steel |
| 12 | copper-braid | Product of crossed curved threads | Copper |
| 13 | mercury-tide | Broad normal field mapped through specular reflection | Steel |
| 14 | pearl-shell | Concentric polar growth ridges with curling angular warp | Opal |
| 15 | acid-pools | Rounded irregular pools with animated internal light | Emerald |
| 16 | solar-convection | Absolute cellular centers with softer moving boundaries | Fire |
| 17 | biolum-current | Sparse bright streams over a darker broad carrier | Deepsea |

These are material-inspired abstract graphics, not physically based fluids.
Velvet smoke and steam organza are fullscreen fields with no plume mask or
global scroll offset. Their internal phase deformation provides motion.

## Budgets and evidence

The bounded persistent cache occupies about 1.9 KiB (three 320-element int16
columns plus the cache key). It allocates no heap memory, holds no RGB565
frame, and has no growing history. All scene differences are selected outside
the pixel loop with compile-time specialized functions. Pixel work is integer
addition, multiplication, shifts, absolute value, sine/palette lookups and
RGB565 packing. Polar scenes 5 and 14 also fetch the existing HQ polar table.
There is no per-pixel division or libm use.

Target is 30 fps displayed service on classic ESP32 at 240 MHz with native
RGB565 and 40 MHz LCD SPI. This is a design target pending physical campaign;
host timings are not ESP32 performance evidence. Root firmware must record
actual p95/p99/worst frame intervals and missed deadlines.

`tools/richer_surfaces_check.cpp` verifies every scene at five parameter tuples
and six ticks including UINT32_MAX, exact 4/8/16-row tiling, offset 37×9 tile
identity, output guards, same-tick cache invalidation, distinct scene hashes,
changing animation hashes, null/invalid calls, and exact quality-mode alias.
It optionally writes native PPM images at tick 17. O2, O3 and UBSan runs are
kept under `.work/richer-surfaces/`; integration evidence should copy those
artifacts into its candidate package and retain the source hash.

Example host build (use a native C++17 compiler):

```powershell
g++ -std=c++17 -O3 -Wall -Wextra -Werror tools/richer_surfaces_check.cpp src/richer_surfaces.cpp src/hq_tables.cpp -o .work/richer-surfaces/check.exe
.work/richer-surfaces/check.exe .work/richer-surfaces/preview
```

The preview contact sheet is a host-rendered source visualization at native
resolution per tile, not LCD GRAM evidence. Final physical captures belong to
the guarded COM28 campaign run by the parent agent.
