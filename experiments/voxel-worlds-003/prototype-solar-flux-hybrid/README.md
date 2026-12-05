# Solar Flux Hybrid: cropped globe with voxel relief

This independent host-only comparison explores a convex cropped solar globe
with discrete voxel relief and flux structures layered on both sides of its
limb. It remains a separate rendering approach from the current primary Solar
Flux study, which centers a radial voxel photosphere and its warm filaments.

The user-supplied [diagonal WIP collage](../prototype-solar-flux/wip-reference-2026-12-04.png)
is retained as historical continuity for the primary study. The active
[centered, filament-led composition](../prototype-solar-flux/centered-filament-reference-2026-12-04.png)
sets the current direction: the space beyond the limb stays black and
starless, while warm red/orange flux carries the motion. This hybrid tests a
more globe-like crop with explicit near-side and far-side voxel layers.

## Host audition

![Native 320×240 cropped-globe and voxel-relief frame](preview.png)

![24-frame host orbit](motion.gif)

![Eight-frame contact sheet](contact-sheet.png)

The scene renders directly at native 320×240. A large lower-frame globe is
cropped by the viewport, its surface uses block-quantized convective material,
and stepped prominences straddle the curved limb. Far-side voxel tongues and
filament arcs are drawn before the globe so the convex body occludes them;
near-side protrusions and arcs are drawn afterward. The camera roll, crop
position, active regions, and flux anchors move through a deterministic orbit.
There is no starfield, cockpit, ship silhouette, HUD, text, or scaled output.

This is a composition study, not target firmware or a performance result. The
Pillow renderer uses host floating-point math, and its output has not been
ported, built for an ESP32, or qualified on the CYD. Compare its explicit
front/behind limb relationship against the centered radial terrain study
before choosing either surface model for a target implementation.

## Reproduce

```powershell
python -m pip install -r requirements.txt
python render.py
```

`--frames`, `--frame-ms`, `--preview-frame`, and `--outdir` select the loop
length, playback rate, preview frame, and destination.
