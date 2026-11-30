# Graphical specimen population

The population workstream supplies twelve independent engines and thirty-six
presets. The mathematical-kernel workstream supplies the other five engines;
see [KERNELS.md](KERNELS.md). Every engine produces native 320×240 RGB565 spans
through the same small lifecycle contract. Its persistent representation,
simulation grid, working precision and raster strategy remain its own choice.

## Contents

- **Catalogue and budgets** — Exact admitted state, deterministic seeds and the three presets for each engine.
- **Controls and rendering models** — What both parameters change and where each engine spends its work.
- **Numerical and visual qualification** — Replay, arbitrary span partitions, packed-state oracles and approximation limits.
- **Refinement and negative findings** — Concrete problems found in initial images and the changes made in response.
- **Source lineage** — The inspected donor revisions, licensing decisions and conceptual inheritance.
- **Next experiments** — Follow-up work justified by the implementations and their remaining limits.

## Catalogue and budgets

These are exact live Arena allocations for aligned storage. A single engine is
resident on the embedded target. The application, scene object, display strips,
driver, stacks and reserved unused Arena capacity are separate costs. The
largest population allocation is **84,672 bytes**, used by MORPHOGEN’s four
112×84 Q12 planes and one byte appearance plane. RETICULUM fits below that
existing ceiling at 53,088 bytes. Every population scene object
contains only small scalar state and pointers; large arrays live in the Arena.

| Engine | Persistent representation | Arena bytes | Default seed | Presets |
|---|---|---:|---|---|
| GATE | 160×120 quadrant cache: 16-bit inverse depth, 8-bit angle, 8-bit light; native output coordinates | 76,800 | `0x47415445` | Ember vault; Circuit throat; Liquid aperture |
| ASHFIRE | 160×121 byte heat field including emitter row | 19,360 | `0x41534846` | Furnace; Spirit flames; Solar corona |
| KALEIDO | At most 192 geometry commands, 12 bytes each | 2,304 | `0x4b414c45` | Heptagram; Orbital loom; Crystal engine |
| GLYPHFALL | 40 independently seeded lanes, 16 bytes each | 640 | `0x474c5950` | Rain script; Ascending cipher; Counterflow |
| ATTRACTOR | 160×120 unsigned 16-bit exposure plus 8-bit tone-map cache | 57,600 | `0x41545452` | Silk butterfly; Cinder knot; Magnetic veil |
| FLOWFIELD | 160×120 byte history; 768 X/Y/age particles; 40×30 signed byte velocity pairs | 25,440 | `0x464c4f57` | Vortex lattice; Twin eddies; Braided current |
| MORPHOGEN | Four 112×84 unsigned Q12 concentration planes and one byte appearance plane | 84,672 | `0x4d4f5250` | Coral labyrinth; Mitosis; Fingerprint |
| EXCITABLE | Two 160×120 packed two-bit cell planes plus byte appearance history | 28,800 | `0x45584349` | Spiral tissue; Neural sparks; Wave collisions |
| ORGANISM | 160×120 one-bit occupancy; byte colour history; 450 four-byte walkers | 23,400 | `0x4f524741` | Coral colony; Root network; Electrode garden |
| FEEDBACK | Two 160×120 RGB565 colour histories | 76,800 | `0x46454544` | Prism bloom; Orbit echoes; Pixel turbine |
| VOXEL | 128×128 byte height map and 160×120 indexed projection | 35,584 | `0x564f5845` | Basalt sea; Dune planet; Neon citadel |
| RETICULUM | Two 160×120 byte trail fields; one-bit occupancy; 2,048 six-byte particle slots | 53,088 | `0x52455449` | Living mesh; Foraging veins; Nomad colonies |

Low-depth state reduces computation/storage according to the algorithm. All
fullscreen presentations still transmit 153,600 RGB565 bytes. The historical
Diviner transfer measurements therefore remain a relevant physical comparator;
these native state budgets establish no new display throughput result.

### Deterministic initialisation

Each preset is fully determined by its seed and subsequent fixed-step parameter
history. Several evolving engines prepare an interesting initial state before
the first application frame: ASHFIRE performs 100 heat steps, ATTRACTOR and
FLOWFIELD 32 updates, MORPHOGEN 180 chemical microsteps, EXCITABLE 20 automaton
steps, ORGANISM 64 batches of 12×450 walker attempts, and FEEDBACK 42 recursions.
GATE constructs its geometry cache; VOXEL constructs and projects its map.
KALEIDO and GLYPHFALL initialise their compact geometry/entity state directly.
RETICULUM prepares 80 chemotaxis steps.

These preparation costs belong to **scene transition time**. Application frame
zero is the reproducible prepared state. The preparation is repeated on reset.
All update and rendering paths keep the admitted allocation constant.

## Controls and rendering models

All X/Y controls accept the application's [0,1] range. Parameters that select a
discrete rule or integer workload change at explicit thresholds. Eight shared
palettes work with the indexed/procedural engines; FEEDBACK preserves its
intrinsic RGB565 colours through the recursion and therefore keeps its own
colour identity when the shared palette is changed.

### GATE — cached polar perspective

The native pixel centres are mirrored into a quadrant cache. Initialisation
computes inverse radius and polar angle once. Rendering reconstructs the angle
in all four quadrants, advances the depth coordinate, adds twist, evaluates a
procedural texture and applies the cached throat attenuation. No full colour
framebuffer is required. Ember vault combines ring seams with warped waves;
Circuit throat has a tiled circuit lattice; Liquid aperture couples two
warped angular/depth oscillators.

X changes forward travel by 90–520 phase units per update. Y controls signed
twist. Ion and Ember suit the vault, Tidal the circuit and Orchid the liquid.
The dark throat deliberately suppresses the undersampled inverse-distance
texture near the singularity. Fully filtered texture footprints remain a
future improvement; the centre is not a claim of alias-free sampling.

### ASHFIRE — cellular heat and coherent emitters

An emitter row excites a byte heat field. A bottom-up neighbourhood transport
combines two lower rows, bounded horizontal wind, stochastic cooling and
coherent moving fuel bands. Full-resolution rendering reconstructs the field
with a fixed two-times interpolation and palette/brightness mapping. The
stored state is temperature-like visual intensity, rather than RGB pixels.

X changes fuel probability; Y selects signed crosswind in five main integer
bands. Furnace uses multiple hot tongues, Spirit flames shifts the presentation
toward a cooler spectral range, and Solar corona widens the source structures.
Ember, Tidal and Solar are useful corresponding palette choices. This is an
artistic cellular fire model, not a thermodynamic solver.

### KALEIDO — direct geometry commands

Concentric star polygons rotate at different rates and link into an orbital
loom. The crystal preset deforms the projected vertical radius of successive
rings. Each update rebuilds a small command list; each requested output row
intersects that list and draws luminous spans directly into the caller's
buffer. It retains no pixel history or simulation framebuffer.

X changes rotation speed. Y selects three through six rings. Heptagram uses
sevenfold stars, Orbital loom uses elevenfold inter-ring links, and Crystal
engine uses ninefold four-step star chords. The maximum command count is
bounded by the 192-command admission. Output remains correct for arbitrary
horizontal span partitions, including tiled presentation.

Conservative geometry bounds include all line endpoints and the antialiased
footprint. A spatially constant ground allows partial presentation. Old/new
bounds must be united, with full refresh after palette or lifecycle changes.

### GLYPHFALL — generated symbolic streams

Forty lanes retain independent position, direction, speed, length and glyph
seed. Glyph strokes are generated from deterministic integer hashes. The
characters are original procedural marks; no font or donor glyph asset is
included. Cells remain stable within a lane's traversal cycle, and the bright
head advances continuously at a subpixel position.

X changes velocity; Y lengthens the visible trail. Rain script falls,
Ascending cipher rises, and Counterflow alternates directions. Verdant and
Tidal emphasize the code-stream identity. Rendering evaluates only the small
strokes needed for the requested span.

### ATTRACTOR — chaotic accumulation with an exposure shoulder

The point map is the two-dimensional De Jong family:

`x' = sin(a*y) - cos(b*x)` and `y' = sin(c*x) - cos(d*y)`.

Each preset uses different coefficients. The live map uses interpolated Q15
sine values and bounded floating-point coordinates. X selects 384–2,048 map
iterations per update. Y controls a small slow coefficient drift. Hits enter
a 16-bit exposure field, whose decay and rational tone-map shoulder preserve
bright filament detail. The byte appearance cache supports cheap smooth
reconstruction to the full output.

Chaotic trajectories amplify small numerical differences. The LUT's local
trigonometric error bound does **not** establish long-run trajectory equivalence
to a libm or double-precision De Jong implementation. Fixed-seed replay is
qualified within a given build. Cross-toolchain frame equality remains a
separate target experiment.

### FLOWFIELD — vector advection and long exposure

768 particles use separate 16-bit X/Y arrays and byte ages. They sample a
40×30 evolving vector field, move through a 160×120 periodic domain and deposit
bounded line segments into a decaying intensity history. The vector field is
recomputed every fourth update. Wrapped particles do not draw a false line
across the screen boundary.

X changes advection speed; Y changes history decay from six to one intensity
units per update. Vortex lattice uses coupled spatial oscillators, Twin eddies
uses oppositely rotating analytic centres, and Braided current combines shear
with moving crossflow. These are prescribed artistic vector fields, not a
fluid-dynamics solver. They inherit the visual interest in fine streamlines
from Xenovection's Vortex atlas without importing its engine or data model.

### MORPHOGEN — Q12 reaction-diffusion

Two concentrations evolve on a periodic 112×84 grid according to Gray–Scott
reaction-diffusion. The implementation retains an explicit reusable step
function in `include/visions/population/reaction_diffusion.h`. Its nine-point
Laplacian uses cardinal weight 4, diagonal weight 1 and centre weight -20,
divided by 20. Concentrations lie in [0,4096]; signed integer divisions truncate
toward zero. The reaction uses `(u*v/4096)*v/4096`, with explicit final clamping.

The reference API defaults to `Du=1`, `Dv=0.5`. The visual presets use `Du=0.5`,
`Dv=0.25`, or `Du=0.375`, `Dv=0.1875`, to retain finer structures. Four chemical
microsteps run per application update. Exact rational 7/20 coordinates reconstruct
the simulation at 320×240. The appearance uses concentration and a small
directional slope term; it never writes display values back into chemistry.

X offsets the feed coefficient; Y offsets the kill coefficient. Coral labyrinth
starts with many chemical nuclei and develops connected fronts. Mitosis retains
splitting spots. Fingerprint starts with broad curved concentration bands and
can settle into a stable chemical pattern. Extreme feed/kill choices may
extinguish the reaction; reset restores the selected preset. Mineral, Orchid
and Verdant give useful material-like appearances.

### EXCITABLE — native two-bit automata

The authoritative cells live in packed two-bit storage throughout simulation.
Four neighbouring cells share a byte. Spiral tissue uses resting, excited and
two refractory states; Neural sparks uses a three-state exactly-N-neighbour
birth rule. Wave collisions adds staggered excitation sources to a four-state
medium. The boundaries wrap.

X changes excitation threshold. Y changes the source interval and count. The
additional byte history is explicitly a visual persistence layer, while the
cell state remains two bits. Two state planes occupy 9,600 bytes, versus 38,400
bytes for two unpacked byte planes. Both versions need the same 19,200-byte
appearance history for this presentation. No packed-versus-byte target speed
advantage is claimed.

`excitablePackedStep` is independently compared with a literal byte-state
neighbourhood oracle over 40 steps, five dimensions (including 1×1, 1×7 and
non-byte-aligned 7×5), both rule families and four thresholds. This includes
periodic duplicate-neighbour semantics in one-cell-wide domains and guard
bytes beyond the exact packed payload.

### ORGANISM — branching by diffusion-limited attachment

450 bounded random walkers represent a supply of growth material. A walker
attaches next to existing occupancy according to an adhesion probability;
its arrival creates a new coloured cell in a one-bit occupancy map. Coral
colony initially emits walkers around the growing cluster, then distributes
them through remaining open space as the cluster reaches the launch extent.
Root network and Electrode garden add opposed vertical transport biases.

X changes adhesion from 60/256 to 255/256. Y changes work from 1,350 to 9,000
walker attempts per update. Growth becomes quiescent at exactly 4,500 occupied
cells; reset begins a new colony. The field is finite and
there is no claim of an unbounded or biologically accurate growth process.
Tracked occupancy extrema plus a one-cell glow margin provide conservative
partial-presentation bounds. The bright edge shading and age-derived colour are computed from this actual
occupancy, not from a separately drawn plant silhouette.

### FEEDBACK — actual RGB565 temporal surfaces

A complete 160×120 RGB565 image is inverse-mapped through a small affine
transformation into a separate destination surface. Q12 coordinate increments
retain subpixel accuracy across a row. The first two presets use bilinear
sampling and moving coloured emitters; Pixel turbine keeps nearest-neighbour
sampling as an intentional discrete alternative. Channel-wise decay and
bounded injection prevent immortal low-intensity trails and runaway bleaching.

X changes recurrence retention. Y changes signed rotation. Prism bloom uses
intersecting harmonic curves, Orbit echoes uses a translated circular emitter,
and Pixel turbine exposes discrete recursive geometry. The two source/destination
surfaces never alias. Final rendering smoothly reconstructs their native
colours into output spans. The shared palette does not recolour stored RGB565
history.

### VOXEL — heightfield projection with a moving viewpoint

The 128×128 terrain is generated from periodic multi-scale value noise, dunes,
or building-like cells. A front-to-back column projection fills a 160×120
indexed image, keeping the highest already drawn interval in a local scalar.
Height gradients, depth fog, strata and a procedural sky provide depth cues.

X steers the viewpoint; Y changes altitude. Basalt sea combines a sea-level
floor and islands; Dune planet uses directional ridges; Neon citadel uses a
gridded built landscape. The default camera was raised during visual review
to avoid entering the near terrain and turning most of the image into flat
vertical walls. A toroidal map repeats in world space. This is a heightfield
renderer; it cannot represent overhangs or general volumetric geometry.

### RETICULUM — networks from particle chemotaxis

A population senses and deposits the same diffusing trail field. Each agent
retains Q8 position and a 16-bit heading, samples three forward sensors, turns
toward stronger local signals, and attempts a bounded movement. A one-bit map
prevents two agents from occupying the same simulation cell. Failed movement
changes heading; successful movement deposits intensity. All sensors read one
immutable trail field, while a separate destination receives diffusion and
deposition before the update barrier.

X changes sensor reach from 3–14 cells, or 6–17 for Foraging veins. Y changes
fractional trail retention from 232/256 to 252/256. Living mesh uses 1,536 agents,
45-degree sensors and 45-degree turns, producing contracting connected meshes.
Foraging veins uses 1,280 agents with narrower approximately 15-degree sensors,
retaining exploratory branches and streaming particles. Nomad colonies uses
2,048 agents with 90-degree sensors and 22.5-degree turns, producing separate
mobile clusters. These are coupled agent/field dynamics; FLOWFIELD instead
advects particles through a prescribed velocity field.

The trail diffusion is an exact periodic 3×3 mean multiplied by fractional
retention with one final integer truncation. It has an independent 64-bit
accumulator oracle, including degenerate dimensions and exact payload guards.
An odd index stride and a changing seeded origin visit each agent slot once
without allocating a shuffle array. A bounded spawn search has a finite scan
fallback. No extra colour framebuffer is used; a rational exposure shoulder
and interpolation reconstruct the actual byte trail into RGB565 spans.

The model is an independent artistic interpretation of particle chemotaxis
research, including [Jeff Jones's author preprint](https://arxiv.org/abs/1503.06579v1).
It does not claim biological fidelity, optimal transport networks, or numerical
equivalence to the paper's simulator. The fixed particle budget, Q8 positions,
byte trails and immutable sensing phase are deliberate embedded choices.

## Numerical and visual qualification

`tests/population/test_population.cpp` qualifies all 36 presets using their
declared Arena budget, zero/half/one-byte-short admission failures, fixed-seed replay,
exact frame/state hashes, temporal change, all four parameter corners and
arbitrary output span partitions with guard words. Rendering in reverse row
order leaves the state hash unchanged. An independent packed/byte cellular
oracle, independent trail-diffusion oracle and Q12 concentration-bound tests
complement the full-engine checks.
The kernels suite adds an independent 64-bit integer stencil oracle for
Gray–Scott and a double-precision numerical comparison, including the diffusion
coefficients used by these visual presets. These are separate from the population
suite's deterministic replay gate; see `tests/kernels/test_kernels.cpp`.

The population sine table is generated from 256 samples of
`32767*sin(2*pi*i/256)` rounded to the nearest integer, followed by linear
interpolation of the remaining eight phase bits. An exhaustive 65,536-phase
host comparison found a maximum absolute error of **3.64609 Q15 units** against
double-precision sine. The asserted local tolerance is four units. This is a
scalar-function bound; evolving nonlinear systems require their own longer-run
comparisons.

The host qualification uses GCC 14.2.0 on Linux. The population suite
passed AddressSanitizer and UndefinedBehaviorSanitizer with leak detection
disabled for this ptrace-based host. The first attempt retained an explicit
LeakSanitizer runtime failure because that detector cannot run under this
host's process tracing. Leak detection is therefore a separate CI/host gate,
not a passed local result.

The focused suite is registered as `population_qualification` in CTest. After
the normal repository build, run it and generate the preset images with:

```sh
ctest --test-dir build -R population_qualification --output-on-failure
mkdir -p artifacts/population-ppm
build/population_tests --gallery artifacts/population-ppm
```

On a Visual Studio multi-configuration build, use `ctest -C Release` and
`build/Release/population_tests.exe`. The checked-in
[native qualification receipt](../tests/population/evidence/native-qualification.json)
records the focused host compiler, sanitizer scope, source hashes, exact
admitted bytes and the preset frame/state hashes. The release integration receipts
remain the authority for the complete packaged firmware revision.

Native images and sequences are generated by the integrated `visions render`
and `visions sequence` commands. The focused population executable also accepts
`--gallery EXISTING_DIRECTORY` to emit all 36 reference PPM images after 180
application updates. The evaluator's shared gallery provides portable PNG/GIF
views. Images show renderer output, rather than a photograph or display capture.
Longer inspected host snapshots at 0, 600 and 1,200 application updates cover all
three presets of MORPHOGEN, EXCITABLE, ORGANISM, FEEDBACK and VOXEL. They expose
the intended settled chemical/growth states as well as continuing cellular,
feedback and camera motion; temporal change is not interpreted as mandatory
for a finite growth process after its population cap.

Per-engine update timings need careful interpretation: an update may include
simulation, field generation, exposure accumulation or VOXEL's indexed
projection. The final span-render timing measures reconstruction and RGB565
presentation preparation. These stages do not establish physical display
transfer time, CPU occupancy, contact-to-photon response or full-system target
FPS. Physical qualification remains **NOT-RUN** until owner evaluation.

## Refinement and negative findings

The gallery review produced concrete implementation changes:

- **Fire height:** initial cooling produced short flames confined to the lower
  quarter. Coherent fuel bands, a hotter emitter and reduced cooling now produce
  long moving tongues through much more of the image.
- **Attractor clipping:** eight-bit hit accumulation produced broad near-white
  ribbons. A 16-bit exposure field and rational tone-map shoulder retain density
  gradients and finer filament structure, at an extra 38,400 bytes of state.
- **Geometry and glyph visibility:** larger star radii, brighter commands and
  stronger glyph-tail colours improved readability without adding framebuffers.
- **Reaction extinction:** very narrow spatial concentration bands diffused
  away during initialisation. Wider nuclei, a 112×84 grid, finer diffusion
  coefficients and separate preset chemistry now retain coherent patterns.
  The rejected seed design is recorded in the implementation comments.
- **Artificial growth boundary:** a capped square walker-launch region could
  imprint a rectangular rim. Circular launching and a transition to distributed
  supply remove that imposed square. The finite field and eventual growth cap
  remain explicit limits.
- **Feedback drift and bleaching:** rounding the row increment before stepping
  accumulated a coordinate bias across the row; retaining Q12 increments fixed
  it. The nearest-neighbour variant also needed bounded emitter replacement,
  since additive deposition lacked interpolation loss and accumulated white.
- **Flat terrain walls:** a low camera could run into near ridges. The viewpoint,
  projection scale, strata, depth fog and sky were adjusted to expose terrain
  structure across the field.
- **Sparse excitable presets:** the neural rule now uses its intended single
  refractory stage, while the collision preset staggers its sources. Both
  changes produce sustained activity more reliably than the first synchronous
  source pattern.

- **Chemotaxis initialisation:** a densely seeded central disc contracted into
  one bright blob with little spatial interest. Uniform seeding and separately
  tuned sensor/rotation angles retain connected meshes, exploratory veins and
  multiple mobile colonies as three distinct dynamics.

These are host-observed visual improvements. Display brightness, physical
aliasing, motion smoothness and target timing remain owner evaluation gates.

## Source lineage

All population source files, numeric tables and procedural glyphs were written
for CYD-VISI0NS. Read-only donor inspection informed the designs. No donor font,
sprite, scene asset, runtime or copied source module is included.

| Reference | Exact inspected revision / paths | Licence observation and use |
|---|---|---|
| [Diviner](https://github.com/techrote/cyd-diviner/tree/7b1b37eec6ac126f334a0b008d91135071ea60fa) | `7b1b37eec6ac126f334a0b008d91135071ea60fa`, `src/apps/visions.cpp`, `LICENSE` | MIT source; font assets carry a separate OFL notice. Inspected plasma/gate/fire/rain/kaleido/trails architecture; implemented new standalone engines and generated glyphs. |
| [Diviner physical evidence](https://github.com/techrote/cyd-diviner/tree/771064d419c4391f8252a31107606f4a801e8186/evidence) | `771064d419c4391f8252a31107606f4a801e8186`, baseline, colour and S3 comparison findings | Historical measurements only. Native RGB565 remains the transfer baseline; generic packing overhead is preserved as negative evidence. |
| [Xenovection](https://github.com/techrote/xenovection/tree/a2ef77814e857b1a9e08680e3d1ab43e1eba3de0) | `a2ef77814e857b1a9e08680e3d1ab43e1eba3de0`, README, presets, `app/core/source_model.gd` | No project-root source licence found in the inspected tree. Conceptual inspiration from synthetic streamlines and the separation of source state from visual materialisation. No source/assets imported. |
| [Xenocean](https://github.com/techrote/xenocean/tree/3f3f004fae46531e0566cec6fd6111bcaf650e57) | `3f3f004fae46531e0566cec6fd6111bcaf650e57`, `xenocean.html`, plant modules | No project-root source licence found. Conceptual inspiration from local growth, currents and bounded populations. No source/assets imported. |
| [CyberSand](https://github.com/techrote/cybersand/tree/2e8d81dd9510657e537e52a6e9e493e9576bf89c) | `2e8d81dd9510657e537e52a6e9e493e9576bf89c`, `LICENSE_STATUS.md`, material rules and appearance headers | Explicitly no public licence for original source. Inspected compact state/appearance separation and local rule organisation; no code/assets imported. |

RETICULUM additionally uses algorithmic concepts from [Jeff Jones’s author
preprint arXiv:1503.06579v1](https://arxiv.org/abs/1503.06579v1). The paper’s text,
figures and pseudocode are not distributed in this repository. Its C++ agent/field
implementation and resulting images were written and generated for CYD-VISI0NS.

## Next experiments

1. Profile the largest update costs on the classic CYD before selecting more
   aggressive kernels. MORPHOGEN's four stencil steps, RGB565 feedback and
   VOXEL's projection are distinct workloads and may prefer different update
   rates or core divisions.
2. Compare the native two-bit excitable step with its exact byte oracle on the
   board. A bit-sliced word implementation may recover compute while preserving
   the demonstrated storage reduction; the current per-cell packed loop makes
   no speed claim.
3. Add inverse-distance footprint filtering to GATE, and compare it with the
   current throat attenuation using matched motion sequences and target timing.
4. Compare low-memory geometric KALEIDO with an indexed antialiased raster
   alternative. The direct command renderer saves substantial SRAM; its row
   intersections create a different CPU tradeoff.
5. Study higher-precision or residual-carry reaction arithmetic only with a
   matched spatial-resolution/quality budget. Current Q12 stable patterns and
   extinction thresholds need visual as well as scalar numerical comparison.
6. Extend ORGANISM with finite nutrient replenishment, pruning or interacting
   colonies after physical performance is known. Its bounded occupancy and
   explicit supply mechanism already provide a concrete foundation.

These experiments preserve the standalone classic-CYD scope. Auxiliary compute
and external memory remain separate future architecture decisions.
