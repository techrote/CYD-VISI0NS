# Ocean and solar-flux peer review

Review scope: inspected each native preview and sampled animation frames from
the host GIFs. No renderer, firmware, or hardware was changed. The visual
constraint for both scenes is explicit: **no cockpit, spacecraft silhouette,
HUD, or text**.

## Squallglass rough-ocean flyover

**Read:** It reads clearly as a low pass over open water. The horizon sits low
in the view, crossing swells carry the camera forward, and the sunset band and
reflection give the water a stable bearing. Frames 0, 9, 18, 27, 29 and 35 keep
the sea open; no cockpit, vehicle, HUD, or text appears.

**Actionable refinement:** The far and middle water can read fairly smooth,
while some near-frame foam patches become very large, flat turquoise plates.
Break the largest near caps into smaller irregular islands or reduce their
maximum projected span. Keep a few broad crests so the open sea still feels
rough rather than finely stippled. A little more visible parallax in the
middle-distance swells would help motion read without raising the horizon.

**Disposition:** Strong scene direction and good low-flight composition; the
main quality risk is foam scale in the closest frames, not whether it reads as
an ocean.

## Solar Flux convex photosphere orbit

**Read:** The photosphere is dominant and convincingly close, with black space
beyond its curved limb. Its orange/yellow voxel surface and world-attached
filaments read as a solar body. The orbit is clear across the full loop, but
the first frames (0, 1, 3, 6 and 12) look very similar: they begin like a close
pass beside a steep terrain wall, so the orbital motion is not immediately
obvious. The limb enters from the upper-left and crosses diagonally to the
lower-right; that crop emphasizes scale, but makes the convex body look less
round than it could.

**Actionable refinement:**

- Make the first second communicate the turn by increasing visible near-field
  parallax or limb movement around the starting angle. Keep the full orbit and
  preserve the close pass.
- Widen the view slightly or adjust the initial look angle/radius so more of
  the curved limb is visible at once. Retain a large photosphere; the goal is a
  clearer convex silhouette, not a distant small sun.
- The smooth orange and cyan arches above the body can resemble a cockpit rail
  or HUD arc, even though the code contains no craft or interface. The
  filament pass is also not terrain-depth-tested, so strands can draw over the
  photosphere. Anchor each strand visibly at a surface active region, vary its
  curvature and taper, and let the limb occlude the far segment. Avoid a broad
  continuous arc across the field.

There is no spacecraft silhouette, cockpit, HUD, or text in the reviewed
frames. The arches are the only feature with a possible cockpit/HUD reading;
their shape and depth behavior are the targeted fix.

**Disposition:** The photosphere scale is strong and the complete loop does
read as an orbit. Improve the opening frames and filament cues so the first
impression is a forward-facing solar orbit rather than a wall-side pass with a
curved overlay.

## Reviewed artifacts

- [Squallglass preview](../prototype-rough-ocean/preview.png) and animation
  frames 0, 9, 18, 27, 29 and 35.
- [Solar Flux preview](../prototype-solar-flux/preview.png) and animation
  frames 0, 1, 3, 6, 12, 24, 36, 72, 108 and 143.
