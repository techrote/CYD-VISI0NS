# VISIONS-FOUNDATION-001: implementation findings

**Disposition: Draft/HOLD for owner physical evaluation.** This mission delivers
a standalone visual instrument for the original ESP32-2432S028R: eighteen
independent specimens, fifty-four presets, eight palettes, touchscreen controls,
a Windows preview, portable numerical laboratories and several selectable
display architectures. The application uses neither PSRAM nor a second device.
No hardware was flashed or physically measured during implementation.

The current pull request and its exact-head CI artifacts are the delivery
authority. Checked-in experimental receipts identify their own source hashes;
an earlier receipt is evidence for that snapshot, not an assertion that later
source was already exercised. See the [qualification contract](QUALIFICATION.md),
[owner guide](PHYSICAL-EVALUATION.md) and [provenance](PROVENANCE.md).

## Recommended first physical configuration

Start with 40 MHz LCD SPI, RGB565, two eight-row DMA strips, ordinary window
submission, serial raster generation, serial simulation and the normal 30 FPS
scheduling cap. The cap is not an achieved frame-rate claim. Select the default
rounded-Q15 MORPHOGEN and bounded-MacCormack FLUID models initially, then use the
matched capture plans to compare their retained alternatives.

This baseline preserves the donor's proven hardware configuration while keeping
all new scheduling changes individually selectable. It is not a claim that
eight rows or one rendering core is optimal. Blocking scanlines, four/eight/
sixteen-row strips, streaming, conservative damage, parallel rasterisation and
parallel simulation are implemented experiments. They should be compared using
matched state/frame witnesses, timing distributions, heap observations and
touch behaviour on the actual board.

The donor's 32.28 ms fullscreen transfer, 25.00 FPS Gate and 22.33 FPS Gate with
Trails remain **historical Diviner measurements**. They are not results from this
firmware. Their principal design implication is that recovered compute time can
fund richer simulation or shading even when wire bandwidth prevents a higher
presentation rate. Exact pinned source links are in the [README](../README.md).

## The resulting graphical population

Every row is an independently implemented mathematical system with three
presets, two named controls and a deterministic demonstration seed. The memory
column is the declared scene arena budget; scene objects, display strips,
stacks, drivers and application globals are separate. Only one scene is active.

| Specimen | Computational identity | Arena bytes |
|---|---|---:|
| PLASMA | Separable additive oscillators and a mirrored radial field | 39,528 |
| INTERFERENCE | Coherent radial emitters with reconstructed spatial fields | 54,360 |
| WARP | Nested nonlinear phase and coordinate modulation | 1,128 |
| SPECTRAL | Coupled separable standing-wave modes | 6,728 |
| FRACTAL | Time-sliced Julia iteration and completed-frame interpolation | 57,608 |
| GATE | Cached polar geometry with procedural tunnel materials | 76,800 |
| ASHFIRE | Stochastic heat propagation and smooth reconstruction | 19,360 |
| KALEIDO | Moving symmetric geometric synthesis | 2,304 |
| GLYPHFALL | Sparse glyph columns with compact particle state | 640 |
| ATTRACTOR | Chaotic orbit accumulation and density reconstruction | 57,600 |
| FLOWFIELD | Particle advection through evolving vector fields | 25,440 |
| MORPHOGEN | Reaction-diffusion with complete Q15 and FP32 models | 84,672 |
| EXCITABLE | Native low-depth excitable cellular wavefronts | 28,800 |
| ORGANISM | Finite, seeded cellular growth | 23,400 |
| FEEDBACK | Persistent RGB565 transformation, decay and reinjection | 76,800 |
| VOXEL | Heightfield projection and terrain shading | 35,584 |
| RETICULUM | Sensor-driven agents coupled through a diffusing trail field | 53,088 |
| FLUID | Staggered velocity, pressure projection and transported dye | 79,872 |

The [catalogue](SPECIMENS.md) describes formulas, controls, visual character,
presets and further optimisation opportunities. The gallery contains 54 exact
PNG renders, 18 lossless motion previews and a contact sheet. Additional
comparison galleries expose numerical alternatives instead of hiding them
behind the selected appearance.

## Representation mattered more than a universal framebuffer

The common boundary is an immutable RGB565 span, not a shared internal image
format. Small procedural engines can generate pixels directly; cellular
engines retain native packed or indexed state; simulations evolve on their own
grids; FEEDBACK retains colour history; geometry and particles use independent
structures. Simulation dimensions, numerical precision, update frequency and
presentation frequency remain separate decisions.

The maximum registered arena is **84,672 bytes**, allocated once and reused
across scene transitions. Two 320×16 RGB565 buffers reserve **20,480 bytes** so
strip dimensions can change without reallocating. Their active eight-row
payload is 10,240 bytes, which must not be reported as the whole reservation.
The optional persistent worker requests a 4,096-byte stack. Its render and
simulation jobs reuse one task and one synchronous ownership protocol.

At the clean `075ae24b4abe50eece9f3182ea1119d2c4ce87cb` checkpoint, hosted
PlatformIO reported **40,732 bytes of static DRAM** and **517,401 bytes of linked
flash** against the 3,145,728-byte application partition. Those static totals
do not include subsequently allocated scene/strip/driver memory and do not
establish runtime heap or stack headroom. The final artifact's manifest and
build log supersede these checkpoint figures.

The exact dirty-tile comparator needs a further 153,600-byte comparison cache.
It is retained as a native experiment and is not admitted by the default
target. Conservative source-owned damage avoids that cache, but its savings
depend on useful bounds. ATTRACTOR's bounds round to every 16×16 tile, a retained
negative case; KALEIDO and ORGANISM can produce sparse native submissions.
See [display architecture](DISPLAY.md) and [its review](DISPLAY-REVIEW.md).

## Numerical alternatives produced visible tradeoffs

### MORPHOGEN precision and reconstruction

The reaction-diffusion study retains Q12, truncating Q15, rounded Q15, ordinary
FP32, a rolling-row FP32 implementation and a double reference. It records both
concentration errors and morphology, including active cells and connected
components, through long deterministic trajectories. Small one-step errors
cannot establish long-term visual equivalence in this evolving system.

Rounded Q15 is selected, while the complete rolling-row FP32 scene is available
through `model float` or the Windows **M** key. Both complete scenes fit the
same 84,672-byte arena at 112×84 resolution. Preset/reset preserve the selected
model, and receipts identify it. Comparisons between different models use
their numerical/visual evidence; exact state/frame equality is required only
for equivalent execution paths within a model. The rolling-row RGB565
reconstruction also retains its scalar reference and exact pixel checks.
See the [morphology receipt](../tests/population/evidence/morphology-comparison.json).

### FLUID fidelity within a fixed memory budget

FLUID evolves a 64×48 periodic staggered velocity field. Backward divergence
and forward pressure gradients compose into the intended nearest-neighbour
Laplacian. Twenty weighted-Jacobi iterations, with weight 2/3, suppress the
checkerboard mode that ordinary Jacobi can retain on an even periodic grid.
Finite iteration leaves residual divergence; this is an artistic model rather
than an exact incompressibility or calibrated physical simulation claim.

Bounded MacCormack dye transport reuses a dead velocity plane for its float
predictor. It therefore occupies the same **79,872 bytes** as the retained
first-order scene. In the fixed twenty-step translation fixture, byte-density
RMS error fell from **18.4441 to 11.1318**. Both models remain lossy and
non-conservative. Density-driven buoyancy couples dye changes back into the
Thermal plumes velocity trajectory; the uncoupled presets preserve equal
velocity hashes between transport models.

Principal review removed 96 hidden initialisation updates from the prototype.
Initialisation now constructs analytic state in linear passes, with zero
simulation updates or pressure solves. This avoids turning a visually mature
initial frame into an unmeasured transition/watchdog cost. The comparison page
provides 72 PNG captures and six decoded-and-verified motion sequences. See
the [experiment and limitations](../tests/population/FLUID-EXPERIMENT.md).

The final pressure study found an important limitation hidden by the random
fixtures. After twenty weighted-Jacobi sweeps on the 64×48 grid, the lowest
horizontal mode still retains **96.8383 percent of its initial divergence**;
the lowest vertical mode retains 94.4485 percent. The matched random fixture
retains only 2.07117 percent. Forty sweeps still leave 93.7766 percent of the
horizontal divergence, so simply doubling fine-grid work does not solve the
long-wavelength problem. Forty cold/warm/gauge/constant-flow cases agree with
independent double operators and the analytic Fourier response within the
declared numerical tolerance. These are isolated projections, not measured
FLUID animation trajectories or physical performance.

This gives the next pressure experiment a concrete goal: coarse-grid error
correction within the existing memory. A velocity work plane is dead during
projection and contains 3,072 floats. Three buffers at each of 32×24, 16×12 and
8×6 would total 3,024 floats, or 12,096 bytes, inside that plane. This is a
documented possible layout, **not an implemented multigrid solver or a promised
speedup**. Operator scaling, restriction/prolongation, pressure gauge and the
forced visual trajectory need qualification before adoption. See the full
[projection-spectrum study](../tests/population/PROJECTION-SPECTRUM.md).

### INTERFERENCE local correction remains an experiment

The selected four-pixel spatial grid was compared with a denser grid and six
bounded local source corrections against an independent double oracle. The
original 81-cohort experiment spans all presets, nine frequency/contrast
combinations and three update counts. Its reconstructed selected path matches
the live scene across **6,220,800 pixels**.

A radius-four hard correction uses 59,621 aligned arena bytes in the test
representation. It improved RMS error in 79 cohorts, tied in two and worsened
none; maximum error improved in 73 and tied in eight. That aggregate result
does not mean every pixel improved: 22 pixel observations became worse. The
three-pixel grid improved RMS in all 81 cohorts but increased maximum error in
18 and needs 96,228 bytes, above the current common scene reservation. These
are useful reasons to retain multiple error measures and memory accounting.

The source correction remains test-side. It has not replaced the default on
the strength of a finite fixed-seed study or uncontrolled host timing. Its
source, raw observations, sanitised replay and images are retained in
[kernel evidence](../tests/kernels/evidence/interference-local-summary.json).

An expanded motion study explains that restraint. Across six additional seeds,
three presets, five control pairs and ordinary/wrapping/late phase windows,
270 trajectories supplied 6,480 reference frames. Hard and feathered
radius-four corrections improved aggregate spatial and temporal RMS in 269
trajectories and tied in one. Nevertheless, the hard correction worsened
boundary-gradient RMS in **215 of 270** trajectories; feathering worsened it in
four. An individual frame's boundary maximum increased by as much as 20 codes
for hard correction or eight for feathering. Same-pixel error regressions are
a separate, stricter observation and are retained in the expanded kernel
report. Aggregate improvement therefore does not justify promoting either
boundary treatment without visual and target review.

## Concurrency requires a workload-specific decision

The persistent worker can generate disjoint RGB565 rows or execute independent
simulation rows. Each job completes before pointers swap, scene state changes
or display submission reuses a borrowed buffer. Rendering never mutates scene
state. The main task remains the only LCD submitter.

The retained host raster experiment is mixed: one MORPHOGEN preset improved
from 1,995 to 1,603 microseconds median with two threads and eight-row bands,
while FEEDBACK regressed from 328 to 904 microseconds. A separate matched
simulation experiment also found mixed MORPHOGEN results and slower RETICULUM
cases. These measurements used a shared host and do not rank ESP32 paths.
They explain why worker admission is optional and why useful simulation work,
join cost, worst intervals and interaction matter more than a universal
two-core switch. Raw timings and exact-output comparisons are preserved in
the [display review](DISPLAY-REVIEW.md).

FLUID now offers that same worker for both complete transport models. The
preserved pre-dispatch serial implementation remains an independent reference.
Qualification compared 9,600 complete updates across five execution cohorts,
including all current and scratch arena bytes, two seeds, parameter corners,
unavailable-worker fallback and 132 exact shared-compute/render frames. There
is no additional arena or task allocation. Twenty separate Jacobi iterations
contribute to **25 synchronous row dispatches per corrected update**, or 24 for
first-order dye. Shared execution regressed by 2.86–3.79 times in the retained
host cohort; even the serial wrapper added 2.8–4.7 percent there. The source
keeps the experiment selectable and the default serial. These observations
identify a real synchronisation tradeoff, not a classic ESP32 speed prediction.
The [FLUID compute receipt](../tests/population/evidence/fluid-parallel-qualification.json)
preserves the reference source blobs, raw observations and limits.

## Qualification uncovered concrete defects and misleading evidence

A final numerical review found that FLUID divided an already wrapped 32-bit
phase by three. A seed near `0xffffffff` exposed a discontinuous rotor-centre
jump immediately. A separate numerator clock, bounded modulo 196,608, now
preserves the fractional-speed oscillator through both phase and update-counter
rollover. It adds four bytes to the small scene object and no arena storage or
64-bit hot-loop arithmetic. The independent regression exhausts every residue
and the complete finite orbit, then compares seed/counter boundary windows
against wide integer arithmetic. Ordinary pre-overflow images remain unchanged;
the additional future state is deliberately included in the state hash. The
original serial implementation remains intact as a historical reference, with
its known wrap discontinuity explicitly distinguished from corrected replay.

The closing audit also identified a narrower remaining long-run limitation:
GATE and FEEDBACK still divide their accumulating 32-bit phase by three. Their
initial phases are restricted to 16 bits, so this cannot be triggered by an
arbitrary large seed at startup, but a continuous multi-day run can reach the
phase rollover and introduce a visual jump. Those engines remain unchanged in
this candidate. Their fractional clocks need explicit wrap correction and
full-scene boundary replay in a follow-up; the FLUID regression is not a claim
that every specimen has completed long-run rollover qualification.

The mission added an executable harness around the actual target `main.cpp`,
board setup, telemetry and adapters. Narrow external API doubles let the
native suite execute boot failures, serial framing, backpressure, benchmark
phases, model restoration, touch cancellation and worker lifecycle. This
identified a real failed-boot problem: valid serial status commands were
discarded when no application existed. Status/help/stop now remain usable,
and persistent `ready`/`failure` fields make the failure observable.

The pinned UART implementation required another concrete correction. A
hardware-idle wait alone did not prove that its optional software TX ring was
empty. The target now disables that driver ring, drains its own bounded ring
and applies a finite UART-completion barrier outside timed intervals. Numerical
success, transmission success and scene restoration have separate receipts.
This is a source-audited contract; physical UART behaviour is still unmeasured.

The capture validator also enforces all 23 workload sizes and representation
descriptions, all 14 declared error limits and seven groups of output hashes
that encode identical representations. It does not equate packed/byte Life or
AoS/SoA hashes. A separate CI replay feeds the actual compiled target-source
harness transcript through this Python contract, closing the gap between a
correct producer and a separately tested consumer.

Two benchmark timing arrays occupied 1,616 payload bytes on the task stack.
They now use the already reclaimed arena. The pinned compiler reports the
benchmark's own frame falling from **1,856 to 256 bytes**, a **1,600-byte** frame
reduction after alignment and pointer changes. Workspace use rises from 56,080
to 57,696 bytes within the existing reservation; all 23 benchmark fingerprints
remain unchanged. Static call-chain subtotals exclude deeper libraries,
interrupts and RTOS overhead and are not physical stack bounds.

Preview sampling also needed qualification. Sampling EXCITABLE every four
updates repeatedly selected the same phase of its four-state process; the
five-update preview removes that specific alias. ORGANISM's finite growth is
already complete at late snapshots, so its motion preview now starts at
initialisation while the still shows maturity. Neither change modifies the
underlying engine. Chronological RGB-change metrics document motion without
claiming that large changes are aesthetically desirable or flicker-free.

Finally, packaging now binds proof to the files delivered. A source label
alone is insufficient: the Windows executable, captured bitmap and native
receipt are hash-bound, and all five firmware rebuild records must match the
actual packaged files. A local dirty or explicitly unqualified package cannot
enter the combined owner evaluator. The offline gallery verifies decoded
animation RGB values/durations and has a real browser check for loading,
reduced-motion preference, controls and mobile overflow.

## What the owner can evaluate immediately

The combined CI artifact contains the Windows executable, standalone offline
gallery, experiment pages, firmware and system images, source archive, build
and license records, finite capture tools and explicit installation commands.
The Windows preview is interactive; other native platforms have deterministic
console rendering and qualification. The [owner guide](PHYSICAL-EVALUATION.md)
separates preview, application installation and deliberately authorised system
image installation.

`python tools/verify_delivery.py` checks a pristine extraction offline with
only the Python standard library. It verifies the entire inventory and its
existing execution/rebuild/gallery bindings; it neither executes a binary nor
connects hardware. The repository CI run supplies provenance, while the
manifest and verifier establish the delivered files' consistency. The gallery
was inspected at desktop and phone widths; a compact navigation strip brings
the first actual render onto the initial phone viewport. The native viewer
has compact-window labels and an **F1** control reference.

The evaluator identifies a classic chip and expected flash/profile, records
source and board identity, retains raw serial data and rejects incomplete or
unmatched cohorts. Plans cover the portfolio, display/transport choices,
damage, simulation workers, numerical models and repeated scene transitions.
The kernel plan captures all 23 cases and 14 gates. Analysis reports
percentiles, maxima, allocation observations, stack minima and matched repeated
states without treating a finite stable heap trace as proof of leak freedom.

Physical display timing, tearing, panel orientation, calibration, contact
responsiveness, voltage/power behaviour, watchdog endurance and runtime memory
margin are **NOT-RUN**. Software final-frame hashes are post-window raster
witnesses, not LCD readback or optical evidence. CPU occupancy is sampled RTOS
tick attribution, not a cycle-exact meter. These distinctions remain explicit
in receipts and are the reason for HOLD.

## Subsequent missions justified by this implementation

| Mission | Concrete next question | Required evidence |
|---|---|---|
| Physical foundation qualification | Which strip/transport/worker combinations improve useful work on the original CYD? | Matched finite captures, stack/heap minima, touch review and owner photographs/video |
| Numerical visual fidelity | Which precision and reconstruction changes justify their cost? | Long-seed/model comparisons, source-region motion review and target timing |
| Adaptive visual budgets | Can simulation frequency, iterations or particle populations grow within measured slack? | Per-phase cost distributions and fixed-quality comparisons, not FPS alone |
| Sparse presentation | Can exact rectangle unions preserve useful margins lost to tile rounding? | Equal output, actual transmitted pixels and transport/setup overhead |
| Fluid depth | Can coarse-grid correction address the measured slow long-wavelength convergence inside existing scratch memory? | Fourier/gauge tests, residual divergence, forced-flow visual comparison and target cost |
| Controller experiments | Does hardware scrolling offer a useful scene-specific path in the inherited orientation? | Verified address/orientation behaviour on hardware before runtime adoption |

S3 SIMD, external memory, auxiliary processors and hardware overclocking remain
outside this foundation. The retained alternatives, numerical oracles and
artifact-bound evaluator provide a practical basis for making the next
decisions from measured results.
