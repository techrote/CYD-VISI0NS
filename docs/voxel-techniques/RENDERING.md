# Voxel rendering techniques and reimplementation guide

This guide records the voxel investigations' rendering approaches, their visual
purpose and the limits that matter when reimplementing them. Evidence scope is
current to 2026-12-05. The [current board record](../CURRENT-STATE.md) identifies
the installed image; an older prototype README describes its own checkpoint.
Registration, native equality, target compilation, physical timing and owner
visual acceptance are separate findings.

## The recurring representation

Most terrain scenes use **voxel-space heightfields**: a two-dimensional map
stores one ground height per cell, and a column renderer makes the visible
vertical faces. This gives convincing near-ground flight without storing a
three-dimensional volume or drawing independent cubes. One ground height cannot
represent arbitrary caves, bridges or multiple occupied vertical layers. Those
need additional geometry, sprites, occupancy bands or other layers.

The recurring layout in [Worlds](../../src/population/worlds.cpp),
[Tidelock](../../src/population/tidelock.cpp) and
[Stormglass l/m/n](../../src/population/stormglass_lmn/README.md) is:

| Data | Representation | Bytes | Purpose |
|---|---|---:|---|
| Ground heights | 128×128 unsigned bytes | 16,384 | Baked terrain, terraces, channels and towers |
| Materials | Two four-bit IDs per byte | 8,192 | Up to sixteen surface classes |
| Projected image | Native 320×240 byte indices | 76,800 | Visible terrain/material result |
| **Scene arena** | Above three arrays | **101,376** | Excludes scene object, strips, stacks and framework |

The world map is a spatial model, not a smaller rendered frame stretched to the
panel. All 76,800 output pixels are generated at native resolution. Materials,
palette indices and RGB565 colors are different representations: four-bit
materials save map SRAM, while the native image still uses eight bits per
pixel. `renderSpan()` expands indices into the caller's RGB565 strip. Some
scenes use the shared live palette; Canopy, Rift Causeway and Solar Flux also
have authored color tables. Preserve the particular scene's color path.

A catalog exception is the older [`voxel`](../../src/population/voxel.cpp),
registered separately from native `voxelworld`: its 35,584 B arena contains a
16,384 B height map and 160×120 indexed projection (19,200 B).
[`sample2`](../../include/visions/population/common.h) expands that cache with
half-step index interpolation into 320×240 RGB565 output. It is a preserved
lower-resolution reference, not the native projection contract of the current
Worlds/Tidelock/l/m/n trials. Do not reuse its smaller arena or timing as a
native scene budget. The map's authored cell size is also distinct from
scaling a projected frame; the current native showcases retain that distinction.

A full frame remains 153,600 RGB565 bytes. At 40 MHz SPI, raw data time is
30.72 ms before commands and gaps. Lower material/palette depth does not itself
reduce transmitted bytes. Computation, conversion and transfer overlap govern
the complete interval; see [performance evidence](../PERFORMANCE.md).

## Front-to-back columns and a shrinking skyline

Each screen column casts a ray from near to far. A sampled height projects to
a screen row, then fills only the new interval above the previous skyline:

```text
ceiling = output_height
for each bounded positive depth, near to far:
    advance wrapped world coordinates
    sample height
    top = horizon + trunc((eye - height) * focal / depth)
    if top is visible above ceiling:
        shade/fill [max(top, 0), ceiling)
        ceiling = max(top, 0)
    stop once ceiling reaches zero
```

Actual implementations preserve material rules and exact signed division.
Copy that contract before simplifying this sketch. Prematurely clamping an
offscreen top to `height-1` can create a false visible span; Lantern's oracle
comparison explicitly preserves the true top until its visibility test.

The ceiling prevents hidden far ground from repainting nearer terrain and
lets nearby cliffs terminate a ray. It is not a general per-pixel depth buffer
for arbitrary overlays. Sprites or arches drawn afterward need their own
occlusion rule. The [Rift Causeway history](../../experiments/voxel-worlds-003/prototype-rift-causeway-23fps/README.md)
preserves an overdraw-heavy first study and the bounded column replacement;
its host write counts are algorithm evidence, not CYD cycles.

Depth step, focal scale, maximum depth and maximum map height define the image
and arithmetic bounds. The shared [projection helpers](../../include/visions/population/voxel_projection.h)
provide visibility rejection, conservative far-depth pruning and reciprocal
division. The one-correction reciprocal helper documents depth 2–168 and
`abs(numerator)<65536`. Tests in that domain do not authorize a wider range.
Older Stormglass derivatives use their own correction loops for larger depths.

Columns can be partitioned because workers read fixed camera/map state and
write disjoint indexed pixels. The synchronous executor must finish before
rendering, control mutation or destruction. In the [l/m/n physical report](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md),
Breakwater interleaving with the worker gives a real benefit; grouped-four is
effectively tied. That result belongs to that image and workload.

## Rich surfaces without more map cells

Broad geometry establishes the scene; cheap material rules enrich its surfaces:

| Technique | Visual use | Constraint |
|---|---|---|
| Quantized terraces/shelves | Cliffs, salt shoulders, basalt organs, city tiers | Bake where possible; preserve the flight lane |
| Material-specific rules | Wet banks, foam, crystal, glass, sand, vegetation | Decode packed materials only when needed |
| Neighbor-height differences | Glancing light on terrain faces | Additional map reads belong in the update budget |
| Reconstructed span elevation | Strata/windows down a tall vertical face | Use the same eye, horizon, depth and signed quotient semantics |
| Moving world-coordinate fields | River glints, crests, surface pulses | Keep phase attached to the geometry's world coordinates |
| Fog and sparse highlights | Depth separation and readable silhouettes | Hoist shared shade decisions per span when output remains equal |
| Analytic/cached sky | Haze, sun and clouds without another full image | Often evaluated only where terrain left index zero |

Span elevation adds fine vertical bands to a coarse world map. The exact
[signed quotient stepper](../../include/visions/population/signed_quotient_stepper.h)
replaces repeated per-row division while preserving truncation through sign
crossings. Amber Shear uses it with four fog shades prepared per span. The
[Amber alternatives](../../experiments/voxel-worlds-003/prototype-amber-kernel-002/README.md)
add exact sky-row caching and specialized span/LUT variants. Their later [Amber003 integration and physical comparisons](KERNELS.md#amber003-target-evidence-decides-which-invariants-are-worth-caching) establish cache-only regression and math/worker gains; do not apply those results to every original variant. The optional quotient LUT spends another 8,736 arena bytes and still requires separate target admission and timing.

Color variety can come from existing geometry. Lantern's Seep Lantern preset
lifts an existing seep highlight index; Ember Strata uses a warm palette.
Neither adds projection visits, but neither is a demonstrated cycle saving.
Clear silhouettes, coherent large forms and restrained highlights are useful
composition choices before adding more distant structures or per-pixel noise.

## Coherent low-camera routes

Low flight makes inconsistent transforms conspicuous. Ground, objects, camera
and heading must use the same route and units:

1. Define a periodic world centerline; build river, banks, shoulders and object
   exclusion zones around it.
2. Put the camera on that curve and derive heading from its tangent. Preserve
   subcell position instead of snapping the camera to integer map cells.
3. Use compatible depth and vertical projection for terrain and objects. Place
   trees relative to the route center at each tree's own world row.
4. Guarantee a clear flight lane or reject a proposed camera position that
   intersects blocking geometry.
5. Inspect an entire route, including wrapping and low/high eye endpoints.

Retained corrections illustrate the failure modes:

- **Lumenopolis:** [Worlds](../../src/population/worlds.cpp) widens the inner
  ring road, advances camera position and tangent yaw from the same orbit phase,
  and checks the next position against blocking geometry. Its radius and lot
  dimensions are authored values, not universal collision constants.
- **Verdant Sink:** [the spatial correction](../../experiments/voxel-worlds-003/scene-candidates-12fps-001/jungle/README.md)
  keeps tree depth in Q8, uses the route at each tree row, shares a Q8 vertical
  projection scale with terrain, and clips sprite bottoms against terrain
  depth. Its corrected historical image passed 864 physical samples at the
  12 FPS floor; that does not qualify a later image.
- **Tidelock:** [the centerline](../../src/population/tidelock.cpp) maps a
  128-cell Q8 circuit to one 65,536-unit sine turn. Multiplying Q8 position by
  2 supplies that period. An earlier larger multiplier aliased integer rows.
- **Saltglass:** [the periodic refinement](../../experiments/voxel-worlds-003/prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/README.md)
  gives camera, ribbon and noise octaves the same period. Corrected native
  checks use the actual post-step fractional position and compare seam pixel
  changes with nearby ordinary steps. A loose whole-screen cap could hide a pop.

The [route audit structure](../../include/visions/population/voxel_route_audit.h)
and [native route tests](../../tests/population/test_voxel_renaissance.cpp)
are reusable patterns. A state hash alone cannot establish spatial coherence;
retain adjacent native frames and visual review.

## Framing, eye height and draw distance

The live horizon control is one optional row: `horizon auto` restores authored
framing; rows 32–144 select an explicit row. A view hook reprojects once without
advancing simulation, even while paused. Unrelated scenes keep a no-op hook.
This is a framing control, not a general 3D camera rig.

Lower numeric rows generally expose more floor and suggest a more downward
view. Eye height separately changes parallax and visibility over nearby
surfaces. Parameter Y is scene-specific: eye in some worlds, density in Canopy,
flare lift in Solar Flux. It is not one universal altitude unit.

| Authored example | Selected view | Evidence/lesson |
|---|---|---|
| Canopy | Horizon 54, terrain depth 32, tree cutoff 31 | Accepted host framing gives creek/banks more space. Sprite writes fall while terrain writes rise: changed composition/work, not an equal-output optimization. |
| Rift Causeway | Horizon 72, depth 96 | Earlier 96/128 framing was revised; the later 66/80 trial was rejected. Keep selected and trial artifacts distinct. |
| Saltglass | Depth 72 default; optional 56/48 builds | Lower visit ceilings did not materially improve complete physical cadence. |
| Solar Flux | Centered default, row 88 neutral aim | Row control translates the unscaled composition; it is not a physical solar horizon. |

Sources: [Canopy framing](../../experiments/voxel-worlds-003/prototype-canopy-voxel-23fps/README.md),
[Rift framing](../../experiments/voxel-worlds-003/prototype-rift-causeway-23fps/README.md),
[live control qualification](../../experiments/voxel-worlds-003/evidence/horizon-live-control-001/README.md).
Prototype integration labels remain historical; current source and exact-image
reports determine present registration and qualification.

The [physical Saltglass depth comparison](../../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/depth-comparison-001/PHYSICAL-RESULTS-001.md)
measured depth 48/56/72 medians of 37.010/37.001/37.000 ms despite visit bounds
of 7,680/8,960/11,520. Full-frame transfer stayed unchanged. Keep depth 72 as the
quality default; shorter depth is an optional appearance/work tradeoff. The
broader [camera matrix](../../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/physical-framing-ab-001/README.md)
also shows that raising the eye can expose more expensive terrain. Horizon
changes primarily serve composition and are not a reliable performance dial.
That image has no general live draw-distance command; Saltglass depth variants
are builds.

## Ocean, forest and layered-world composition

### Moving ocean surfaces

The [rough-ocean study](../../experiments/voxel-worlds-003/prototype-rough-ocean/README.md)
combines crossing traveling waves, broken foam and a narrow reflected sun
bearing. Its Python work estimates describe that host study. The registered
[Ocean implementation](../../src/population/ocean.cpp) instead builds a compact
128×128 wave map, projects near-to-far rays and retains a native indexed image
inside a 93,184-byte arena. Wave phase, camera travel and material decisions use
world coordinates so the sea passes beneath the viewer coherently.

[Stormglass v2a](../../src/population/stormglass_v2a.cpp) adds breached basalt
walls and shore materials; [v2b](../../src/population/stormglass_v2b.cpp)
emphasizes crossed swells and a low trough. Their work bounds and far depths
differ. A depth/reciprocal domain from one ocean cannot be assumed valid in
another. Reflections, foam and sea/shore contrast are material work; additional
wave components and near detail need measurement alongside display costs.

### Three forest strategies

| Approach | Representation | Status and tradeoff |
|---|---|---|
| [Canopy target](../../src/population/canopy_voxel.cpp) | Heightfield ground plus fixed-size packed sprite tiers and row runs | Implemented/registered. Four silhouettes and four authored distance tiers avoid runtime image scaling; visible-tree/tier caps bound work. Ground projection completes before sprites. |
| [Verdant Sink target](../../src/population/verdant_sink_voxel.cpp) | Shared-route terrain plus procedural block crowns/trunks | Implemented/registered; corrected historical image physically timed. Q8 depth and terrain clipping address dimensional drift. |
| [Eight-band voxel jungle](../../experiments/voxel-worlds-003/prototype-dense-jungle/voxel-world/README.md) | Vegetation byte per world cell encodes eight vertical occupancy bands | Host-only alternative. Allows layered vegetation through ray occupancy, but its fixed payload estimate is 117,854 B with substantial band/span work. It is not an admitted 101,376-byte layout. |

Canopy's [bounded atlas study](../../experiments/voxel-worlds-003/prototype-canopy-voxel-23fps/README.md)
records 8,200 B of packed 2bpp pixels and 3,414 B of row-run descriptors in
flash. Zero is transparent; three nonzero codes select foliage shades. The
renderer visits occupied runs rather than each sprite bounding-box pixel.
Fixed-size tiers are authored sprite choices, not a resized output frame.
Changing visibility caps can remove objects and is therefore a quality change.

The separate [grass-atlas study](../../experiments/voxel-worlds-003/prototype-dense-jungle/grass-atlas/README.md)
packs native near/mid/far stamps and mirrored variants into 184 B of texel
payload before metadata. Its 36-frame host route averages about 25.1k source
texel checks and 15.6k nontransparent writes per frame in addition to ground
and trees. It is inexpensive to store but not free to draw. Flat packed,
zero-byte skip and precomputed-span paths remain competing host specimens;
the small atlas does not establish a CYD frame-rate advantage.

### Centered solar globe and filaments

The registered [Solar Flux](../../src/population/solar_flux_voxel.cpp) uses a
centered convex stepped photosphere against black, starless space, with four
moving warm filaments. It writes each native RGB565 span from packed cell
colors and tables rather than retaining the usual 76,800-byte indexed image.
Its scene arena is exactly 5,248 B.

The [solar study and parity record](../../experiments/voxel-worlds-003/prototype-solar-flux-voxel-23fps/README.md)
describe 4×4 authored cells, a packed material atlas, exact silhouette mask,
radial/shade tables and fixed path arrays. Those cells create the voxel-like
surface; output is still native 320×240. Orbital phase changes surface longitude
and filament anchors while apparent globe size stays fixed. This is a visual
orbital-pass model rather than a general spacecraft/spherical-terrain simulator.

Far-side paths are occluded by the photosphere; near paths overlay it.
Row-active masks, path x bounds and far-before-near order keep the overlay
bounded. The renderer resolves active paths once per span and caches silhouette
membership per authored cell. Filaments can carry the main motion without a
fully volumetric plasma simulation. The historical camera campaign includes
Solar Flux timing on its own image; the prototype's initial host-only label
does not describe current registration or qualify a later image.

The [cropped-globe hybrid](../../experiments/voxel-worlds-003/prototype-solar-flux-hybrid/README.md)
is a separate host-only approach: draw far-side tongues/arcs, then the cropped
globe, then near-side relief/arcs. Its front/behind ordering is reusable
composition logic; its Pillow floating-point renderer has no target port or
physical performance result. The [Polar Aurora study](../../experiments/voxel-worlds-003/prototype-polar-aurora/README.md)
similarly demonstrates layered indexed curtains and a small alpha LUT. Sharing
one blend lookup per aligned 2×2 tile is exact in that host representation.
The 75% lookup reduction leaves four pixel stores and does not establish CYD FPS.

## Stormglass scene design library

The [family index](../../experiments/voxel-worlds-003/prototype-stormglass-v2x/INDEX.md)
preserves independent worlds and previews. Original per-scene reports describe
their own host checkpoints; the linked physical reports qualify later gated
application snapshots at their exact image hashes.

| Family | Visual construction | Qualification boundary |
|---|---|---|
| v2c–v2f | Reef canyon, basalt cathedral, broken polar ice and diagonal storm banks | Isolated native specimens; per-scene compile evidence varies |
| v2g | Calm eye, lighthouse and curved storm bands | Visual HOLD: the intended cyclone can read as layered ocean/cloud bands |
| v2h–v2k | Beacon islands, notched lightning coast, icefall chasm and branched dark delta | Native previews/replays and bounded work. Thunderhead's detached strike was fixed; Icefall's portal-like exit and water banding remain visual limits |
| v2l — Lantern Gorge | Low winding river, dark terraces, cyan seep falls and mineral seams | Gated application lane physically measured; conservative bounded traversal is the useful tested kernel |
| v2m — Amber Shear | Amber river gorge, fractured shelves, fine span strata and narrow glints | Gated application lane physically measured; higher update cost motivates separate exact kernel candidates |
| v2n — Breakwater Switchback | Turning coastal inlet with split/rejoin channels, reef shelves, stacks and glass seams | Gated application lane physically measured; interleaved projection is the selected tested schedule |

The frozen application snapshots and [lineage inventory](../../src/population/stormglass_lmn/lineage.json)
make the source used by firmware explicit. Current source bounds are:

| Scene | Maximum depth / step | Sample bound per update | Reciprocal table payload | Native audition palettes |
|---|---:|---:|---:|---|
| [Lantern](../../src/population/stormglass_lmn/v2l.inc) | 144 / 3 | 320×48 = 15,360 | 145×uint16 = **290 B** | Tidal / Tidal / Ember |
| [Amber](../../src/population/stormglass_lmn/v2m.inc) | 168 / 4 | 320×42 = 13,440 | 169×uint16 = 338 B | Ember / Ember / Ember |
| [Breakwater](../../src/population/stormglass_lmn/v2n.inc) | 168 / 4 | 320×42 = 13,440 | 169×uint16 = 338 B | Tidal / Ember / Verdant |

These are allocation/loop ceilings, not actual visits or timing. Lantern's
isolated historical README reports a stale 386-byte reciprocal payload; the
current array and depth constants yield 290 B. Preserve the historical inventory
and use source-derived accounting for a new build.

In the [physical l/m/n campaign](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md),
primary-scene median rates pooled over presets/transports were
23.71/17.53/18.11 FPS. Breakwater's serial primary is distinct from its faster
interleaved alias. Across the primary and kernel matrices, all 5,760 timed
samples passed the 12 FPS interval floor and final frame/state pairs matched
exact native references. These findings use one fixed update per present.
Interactive timing, longer endurance and owner panel review remain open;
software hashes do not read LCD GRAM or optical scanout.

## Reimplementation recipe and portability

1. Preserve a broad-shape native reference, a motion route and the exact seed,
   palette, controls and projection constants. Keep visual changes separate
   from equal-output kernel comparisons.
2. Bake periodic height/material data first. Verify a shared camera/object
   coordinate system and near-camera clearance before adding surface detail.
3. Establish scalar signed-division projection and native span rendering as
   the oracle. Add packed operations, pruning or bounded arithmetic against
   it, with explicit domains and negative cases.
4. Check full rows and irregular spans, pure rendering, serial/parallel state,
   paused view changes, endpoint controls, allocation refusal and map seams.
   Compare pixels as well as semantic state: a derived cache can be wrong when
   the state hash intentionally excludes it.
5. Count persistent/scratch data, scene objects and flash tables. Summing arena
   arrays does not prove that target allocation or largest-block headroom is
   sufficient.
6. Preserve simulation steps while removing unused work. The separate
   [update-batch prototype](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-001/README.md)
   retains every supplied fixed step but projects only the final l/m/n state.
   That first specimen has native/compile evidence; the later shared batch002
   [fixed/ordinary physical campaign](../../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/PHYSICAL-RESULTS-001.md)
   is complete on its own image. Preserve both scopes. Feedback-dependent images
   need their own proof.
7. Finish with the complete RGB565 display path on the identified CYD and exact
   image/source provenance. Report interval tails, update/raster/presentation
   phases, memory and visible motion. Operation counts, desktop timing,
   previews and a passing Xtensa object build answer different questions;
   none substitutes for a physical comparison.

Portable C++ integer kernels, explicit packing and bounded tables are the
reusable core. Classic ESP32 lacks S3 SIMD. Preserve signed truncation,
intermediate-width bounds, byte order and executor ownership when moving to
another CPU; hardware-specific assumptions need fresh validation.
