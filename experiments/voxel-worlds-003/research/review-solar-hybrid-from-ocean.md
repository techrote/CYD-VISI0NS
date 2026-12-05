# Solar Flux Hybrid cross-review

I compared the 320×240 preview and sampled GIF frames 0, 6, 12 and 18 against
the preserved [`wip-reference-2026-12-04.png`](../prototype-solar-flux/wip-reference-2026-12-04.png).
This is a visual and source review only; I did not build, time, or run either
renderer on the CYD.

## Composition and depth

The hybrid does show the intended front/behind relationship. Far-side blocks
and the far filament are drawn before the photosphere; the globe then covers
their portions inside its circular silhouette. Their tips remain visible above
the limb. Near-side blocks and filaments are drawn afterward, so their bright
steps and strands cross in front of the limb. The layering is supported by the
render order in `globe_frame()`, `draw_filaments()` and `render()`.

The direction is distinct from the preserved WIP. That collage is a broad,
diagonal voxel ridge with a black void and fine arcs over its crest. The hybrid
makes the convex globe unmistakable in the animation, but replaces the strong
diagonal terrain language with a centered orange photosphere, scattered block
marks, and short upper-limb prominences. It is a useful alternate composition,
not a close visual continuation of the collage.

## Motion

Motion is visible across the sampled frames: the crop shifts by up to 13 pixels
horizontally and 17 vertically, the apparent radius varies by up to 4 pixels,
surface rolls, and active regions and flux anchors move. The GIF reads as a
gently bobbing, rotating close-up sun. The camera orbit is less clear: most of
the frame remains filled by the same large disk, and the star field provides
little parallax. Stronger movement of the limb relative to the viewport would
make the orbit read sooner while keeping the globe close.

## Classic ESP32 feasibility

The appearance is plausible on the CYD after a native fixed-point port, but the
host renderer is not a viable implementation strategy as written. Its
per-frame surface pass visits all 76,800 pixels with floating-point coordinate
math and a square root, then evaluates three active-region rotations inside
that pixel loop. The host path also creates and composites multiple full-frame
Pillow/byte buffers for stars, far-side geometry and the photosphere. These
operations need to become direct native-resolution spans and bounded scene
state; they are not target timing evidence.

A feasible starting point is one 76,800-byte indexed frame, a 512-byte flash
palette, precomputed active-region centers, and an integer or small-LUT limb
brightness function. Keep the far-side voxels and filaments as a handful of
short primitives and depth-order them around the globe mask rather than
storing separate full-screen layers. The small primitive counts (five block
prominences and three filaments) are manageable; the full-frame floating-point
surface and active-region loop dominate the porting risk. No FPS estimate is
established without an O2 target build and physical measurement.

## Verdict

The hybrid proves that far-side occlusion and near-side overdraw can coexist
with voxelized solar relief, and the convex solar read works across the loop.
Keep it as an alternate. The primary aesthetic difference is its smooth,
centered globe versus the WIP collage's diagonal voxel ridge. The latest motion
revision improves orbit readability, though some bob/roll ambiguity remains.
Hardware feasibility depends on replacing per-pixel floating-point work and
full-frame layer copies.

## Addendum — stronger orbital parallax

I rechecked the updated contact sheet and GIF frames 0, 6, 12 and 18 after the
larger center shift, radius swing and roll. The limb now moves more clearly
against the viewport and drifting stars, so the orbit is more legible. The
photosphere still occupies most of the image and remains tightly cropped; the
stronger motion did not make the sun feel distant. It still reads partly as a
close body bobbing and rolling, but the orbit direction is easier to infer.

The active-region spots stay sparse and modest against the bright surface;
they do not compete with the limb. The shorter filament arches are better
balanced with the voxel prominences and feel less like long rails. They remain
visible over the upper limb without overwhelming the globe.
