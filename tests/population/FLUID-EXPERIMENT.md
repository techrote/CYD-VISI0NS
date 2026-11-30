# FLUID: pressure-projected dye on the classic CYD

This admitted specimen adds an actual evolving velocity field to the portfolio.
Its mathematical kernels and complete Scene compile independently; no donor
implementation or runtime dependency is imported. The selected source files
are `src/population/fluid.cpp` and `src/population/fluid_kernels.cpp`; the
complete first-order dye alternative remains available through the factory.

## Model and memory

The domain is a periodic 64×48 staggered grid. Horizontal velocity is stored at
`(x+1/2,y)`, vertical velocity at `(x,y+1/2)`, and dye/pressure at cell centres.
One simulation update is a dimensionless time step of one; grid spacing is one.
This is an artistic fluid model without calibrated physical units.

| Allocation | Bytes | Use |
|---|---:|---|
| Two current FP32 velocity planes | 24,576 | Authoritative evolving flow |
| Two FP32 work planes | 24,576 | Velocity advection, then pressure/dye scratch |
| FP32 pressure | 12,288 | Warm-started projection potential |
| FP32 divergence | 12,288 | Immutable right-hand side during each solve |
| Two byte planes | 6,144 | Alternating dye destination and derived appearance |
| **Total Arena** | **79,872** | Scene object, stacks and LCD strips are separate |

Velocity advection reads immutable source components and writes separate
destinations. Once pointers exchange, one dead velocity plane becomes the
Jacobi destination. After projection, the other work plane becomes the optional
float dye predictor. The byte dye destination becomes authoritative after a
swap, and its old source is rebuilt as a hue field from density and vorticity.
Rendering never overlaps those updates and shares no mutable cache.

The discrete divergence uses backward face differences, and the pressure
gradient uses forward differences. Their composition is exactly the nearest
neighbour Laplacian. Twenty synchronous weighted-Jacobi iterations with
`omega=2/3` reduce the divergence; the weighting suppresses the alternating
checkerboard mode of ordinary Jacobi on an even periodic grid. A finite solve
leaves residual divergence and is not a claim of exact incompressibility.

## Two dye implementations

`makeFluid(true)` selects bounded MacCormack dye transport. A forward float
predictor and backward sample estimate transport error. The correction is
clamped to the four original samples surrounding the departure location before
retention and byte truncation. `makeFluid(false)` retains first-order
semi-Lagrangian dye using the same Scene and allocation budget.

In the fixed twenty-step smooth-transport fixture, byte-density RMS error
against analytic translation is **18.4441** for first order and **11.1318** for
the corrected path. This is a specific finite-resolution cohort, not a global
convergence statement. Both paths have numerical diffusion, non-conservative
semi-Lagrangian transport and byte quantisation. Truncation can remove weak dye;
the limiter cannot restore information already lost to the grid.

## Presets, controls and initialisation

- **Thermal plumes:** two moving emitters and density-dependent buoyancy produce
  billowing rising ribbons. A local dye sink clears the top of the otherwise
  periodic velocity domain.
- **Counter-rotors:** two moving, opposed rotational forces curl and mix dye
  emitted near their outer radii. The initial flow is the discrete curl of a
  compact corner streamfunction, so it is immediately compatible with the
  staggered divergence operator.
- **Shear tapestry:** opposed horizontal jets and eight distributed dye
  emitters stretch coloured ribbons into loops and folding structures.

X scales force drive from 0.4 to 1.8. Y varies dye retention from 0.975 to 0.999
per update. Velocity forcing is bounded before self-advection. Solar palette 5
exposes the signed-vorticity colour differences especially clearly; every
shared palette remains available.

Initialisation constructs analytic velocity/dye fields and appearance in fixed
linear passes. **It performs zero simulation updates and zero pressure solves.**
The first prototype's 96 hidden updates were removed after principal review
identified unmeasured classic-target transition/watchdog cost. The qualification
asserts the zero-update initial state and its divergence. Gallery snapshots
advance normal application updates explicitly.

## Qualification and review

The standalone `test_fluid.cpp` checks independent double-precision advection
and pressure stencils, constant fields, exact integer translation, corrected
dye's departure-neighbourhood maximum principle, odd/even pressure iteration
counts, nonzero initial pressure, degenerate grids and exact payload guards.
A manufactured pressure gradient and a checkerboard field test solver/operator
compatibility. The worst tested random-field divergence ratio after twenty
iterations is **0.0539673**. The observed velocity errors against double are
`2.6566e-7` for advection and `2.7309e-7` for projection.

Each preset replays 1,200 default updates and 512 parameter-corner updates,
with finite-state checks, state/frame hashes, rejected allocation budgets,
arbitrary span partitions and a zero-length boundary span. The normal and
ASan/UBSan builds have identical states, frames, velocity hashes and diagnostics
at all fifteen snapshots. Local leak detection is disabled because the host's
process tracer prevents LeakSanitizer operation. Classic Xtensa compilation
passes; physical timing, task stack high-water marks and LCD evaluation remain
**NOT-RUN**.

`render_fluid.py --exe PATH --out DIRECTORY` runs both complete models, keeps raw
JSONL receipts, emits 72 exact PNG captures and six lossless WebP sequences,
and builds an offline comparison page. The byte models have identical velocity
hashes for all ten Counter-rotors/Shear tapestry snapshots. Thermal plumes are
coupled through buoyancy, so changing the transported dye also changes the
subsequent fluid trajectory.

The sequences sample three updates per frame. At the nominal 60 model updates
per second used by the gallery, each frame lasts exactly 50 ms. The renderer
script decodes the generated animations and verifies every RGB frame and total
duration, including any encoder coalescing of identical consecutive frames.

## Source lineage

The implementation is original C++ written for this repository. The numerical
ideas are grounded in [Jos Stam, *Stable Fluids*, SIGGRAPH 1999](https://doi.org/10.1145/311535.311548)
and [Selle, Fedkiw, Kim, Liu and Rossignac, *An Unconditionally Stable MacCormack
Method*, J. Sci. Comput. 35 (2008)](https://doi.org/10.1007/s10915-007-9166-4).
The [Stam paper](https://graphics.stanford.edu/courses/cs448-01-spring/papers/stam.pdf)
and [Selle author manuscript](https://www.andyselle.com/papers/7/maccormack.pdf)
were inspected as mathematical references. Their text, figures, source code
and pseudocode are not copied or distributed. The compact MAC layout, phase
reuse, forcing, dye sources, palettes and visual presets are this project's
embedded implementation choices.
