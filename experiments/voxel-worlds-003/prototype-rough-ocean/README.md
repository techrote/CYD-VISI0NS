# Squallglass: rough ocean flyover

Squallglass is a native-resolution study of a low aircraft skimming a rough,
cross-swelled sea at sunset. The horizon stays low, broad dark troughs and
broken cyan foam caps create depth, and a narrow warm reflection gives the
forward movement a fixed visual anchor. There is no HUD or screen-space test
pattern, and the renderer never scales its 320×240 output.

## Preview

![Native 320×240 Squallglass frame](preview.png)

The short loop drifts forward while gently yawing and moving through crossing
swells. The water field is world-anchored, so wave bands slide past the camera
instead of scrolling as a screen-space texture.

![36-frame Squallglass motion](motion.gif)

This 3x2 sheet samples the native-resolution orbit at six time offsets:

![Six Squallglass orbit samples](contact-sheet-review.png)

## Reproduce

From this folder:

```powershell
python -m pip install -r requirements.txt
python render.py
```

By default, the renderer writes a 36-frame `motion.gif` and a preview from
frame 29, where the breaking crests are most visible. `--frames`, `--frame-ms`, `--preview-frame`, and
`--outdir` select the loop and output location.

## Projection and wave model

- The image starts with a compact storm-to-sunset sky ramp and a few low cloud
  shelves. A small warm sun fixes the reflection bearing.
- Each of 320 columns casts one forward ray. The ray samples a five-wave height
  function from near to far, projects each water height against a low horizon,
  and fills only the newly visible vertical span. This is a heightfield
  column renderer; it does not ray march every screen pixel.
- Five crossing traveling sines create long swell, cross chop, short roughness,
  and wider low-frequency trough structure. A small sine lookup table produces
  a deterministic color field. Height, crest steepness, distance haze, and a
  world-coordinate hash choose dark water, sea-glass, sparse foam, or a warm
  glint.
- The camera advances in world coordinates and changes yaw slowly. Animation
  comes from both forward travel and the wave phase, while the foam and glints
  remain tied to the sea surface.

## CYD port estimate (not a measurement)

The host script uses Python floating-point operations, Pillow and a 1024-entry
floating-point sine table; none of those timings or allocations describe the
ESP32. A compact target version could use a flash-resident Q15 sine table and
fixed-point ray increments. The ray step is `0.28 + 0.014 × distance`; without
the early horizon stop, its geometric upper bound is 170 samples per column,
or about 54,400 wave samples per frame. Five table lookups per sample would
mean at most about 272,000 lookups, plus filling at most 76,800 indexed
pixels. This is only a starting point for optimization.

The existing voxel Arena uses 76,800 bytes for a 320×240 indexed frame. This
study adds no world map; a target can retain a small number of wave amplitudes,
phases and camera values in a few hundred bytes, with its palette and sine
table in flash. RGB565 expansion and LCD transfer remain part of total frame
time. The mission board has measured a roughly 34 ms full-frame present path in
the current O2 candidate, before this ocean's wave projection cost. This
prototype has not been ported, built for ESP32, installed or physically timed;
no FPS claim is made. A target port must benchmark single/dual-core projection,
vary ray step density and prove that foam survives palette quantization before
being accepted.

## Iteration note

The first refinement broke up oversized near-camera foam faces. This second
visual pass increases the mid- and short-wave crossing frequencies and raises
their amplitudes, making the ridge pattern visibly rougher across the mid and
near sea. The foam gate is more permissive, so thin, hash-broken crest strokes
appear more often; every cap still covers at most five native rows. The warm
reflection glints are narrower and rarer so they do not form broad bright
patches. The low horizon, forward camera path, gentle yaw, native resolution,
and world-anchored water remain unchanged. The regenerated preview and
36-frame loop show crossing swells with sparse curved near crests and more
frequent mid-distance foam.

The second pass changes only the wave coefficients and the foam/glint
classification thresholds. Its ray-step rule and renderer loops are unchanged:
without horizon termination the bound remains 170 samples per column, or
54,400 wave samples per frame. Five sine-table lookups per sample give a
272,000 lookup upper bound. Splitting a foam crest into cap and water adds at
most one extra span write for a foam-triggered sample; that worst-case extra
is bounded by 54,400 writes per frame. A host-only cProfile pass of
frame 29 recorded 614,083 calls in 0.441 seconds: 54,400 `wave_sample` calls,
272,026 `sin_lut` calls and 14,043 `surface_colour` calls. The ray-depth bound
is unchanged; the extra split applies only to foam-classified visible spans.
The largest cumulative function costs were `wave_sample` 0.203 s,
`sin_lut` 0.105 s and `surface_colour` 0.102 s (nested costs overlap).
The cProfile time includes profiler overhead and is not comparable to device
frame time. These host counts and timings are not ESP32 FPS measurements; the
target cost must be measured after porting.
