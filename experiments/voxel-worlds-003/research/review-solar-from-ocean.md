# Solar Flux peer review — Squallglass

I reviewed the native preview, an eight-frame orbit contact sheet, and the
renderer. This is a visual/code review only; I did not build, time, or run it
on the CYD.

## Read and motion

Across the loop, the tangential route and inward look do read as a probe
orbiting a rounded, convex sun. The changing limb and black-space margin carry
the orbit well, and the sparse stars establish that the dark region is space.
The motion is world anchored: terrain markings and filament arches move
coherently as the camera rounds the surface.

The first frame by itself is more ambiguous. The photosphere fills the lower
left and bottom, and its terraced edge can read as a molten cliff or mesa until
the limb moves through the animation. A little more black-space arc around the
star would make convexity apparent sooner without adding cockpit or HUD detail.

The filament layer is legible and attractive. The warm and cool arches cross
the surface at useful scales, and their changing positions against the terrain
support the sense that they belong to the world. The thin cores remain visible
on black; warm cores lose some contrast over the yellow photosphere. Because
the layer has no terrain-depth test, its brightest segments can look painted
over the surface rather than suspended above it.

## Strongest risks

- **Visual:** in a single still, stepped orange terrain dominates and the
  curved limb is mostly on the right. Some viewers may read it as a forward
  landscape flythrough before they see the complete orbital loop. Filament
  overdraw can also break surface occlusion.
- **Performance:** the documented 32,000 world samples per frame are an upper
  bound, not a timing result. Each ray sample does several coordinate and
  projection operations, then writes newly exposed spans. More significantly,
  the host filament path allocates a 320×240 RGBA image, draws three strokes,
  composites the full image, and quantizes all three color channels each
  frame. That temporary overlay alone is 307,200 bytes before the other image
  copies; a direct target port cannot afford to reproduce that host pipeline
  beside the 101,376-byte world/frame Arena.
- **Qualification:** the proposed arena exactly fills the existing 101,376-byte
  budget and excludes the additional 10,240-byte 16-row transfer strip and
  runtime stacks. The static storage plan and FPS remain unverified on hardware.

## Concrete refinements

1. Try a modestly shallower inward look, around `LOOK_INWARD = 0.20` instead of
   `0.28`, at four points in the orbit. Keep the tangent travel and camera at
   world height. This should expose a wider curved limb and make the spherical
   read arrive earlier, while retaining the forward-facing FPV view.
2. Keep the filaments as world-space curves, but test each sampled point against
   the height at its world XY before plotting it. That gives the strands a
   cheap local terrain-occlusion check without a full-screen depth buffer.
   On target, rasterize only the surviving line pixels into the indexed frame
   with a small emission palette instead of allocating and compositing a
   full-frame RGBA layer. Preserve the distinct warm/cool cores so they remain
   easy to track through the orbit.
