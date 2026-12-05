# Voxel kernel recipes, contracts and measured results

The useful pattern in this work is to reject invisible work, move invariant
work outside pixel loops, and keep exact output as the comparison oracle.
Target timing decides which implementation to keep. Lantern's visibility-only
variant is a measured example of fewer source operations producing no speedup.

This guide covers the kernels from [PR #27](https://github.com/techrote/CYD-VISI0NS/pull/27),
their physical l/m/n experiments, and the separate Amber and update-batching
candidates. All output remains native 320×240. Indexed/palette computation
reduces internal work and storage; a complete RGB565 display submission still
contains 153,600 pixel bytes. None of these techniques requires PSRAM, S3 SIMD,
unapproved clocks or a reduced-resolution render.

## Evidence map

| Technique | Evidence available | Practical conclusion |
|---|---|---|
| Visibility inequality + reciprocal quotient | Exhaustive bounded host arithmetic; same-image physical Lantern comparisons | Exact within the stated domain; visibility-only did not improve physical speed here |
| Conservative last-depth pruning | Host bound/oracle coverage; physical Lantern reference/visibility/bounded variants | Cuts measured update time about 28% in this scene; displayed-frame improvement is smaller |
| Signed scanline quotient stepping and fog hoisting | Exact native Amber comparison against direct per-row arithmetic | Preserves pixels and removes repeated expressions; these changes were not isolated in a physical A/B |
| Serial/interleaved/grouped-four column scheduling | Host ownership/parity tests; physical Breakwater worker matrix | Worker interleaving improves update time about 51.5%; grouped-four is effectively tied |
| Amber cached sky, shade table and specialized stepper | Exact host/object proof plus48 physical ABBA cohorts/4,608 presents | Cache-only loses; math improves complete fixed medians5.37–5.38%; math+worker20.14–21.26%, with exact output |
| Amber optional SRAM quotient LUT | Same native oracle and object compilation; explicit larger arena | Exact memory-for-compute alternative, with target heap/cache cost still unmeasured |
| Skip intermediate projection during fixed-step catch-up | Exact native App/scene checks plus 72 physical ABBA cohorts / 6,912 presents | Four-step complete medians 31.56–53.00% lower; ordinary average FPS 18.74→25.00 / 8.55→18.22 / 14.25→23.40; N=1 no meaningful gain |

The shared implementations are
[`voxel_projection.h`](../../include/visions/population/voxel_projection.h) and
[`signed_quotient_stepper.h`](../../include/visions/population/signed_quotient_stepper.h).
The [PR #27 baseline record](../../experiments/voxel-worlds-003/prototype-stormglass-v2x/evidence/PR27-KERNEL-BASELINE-001.md)
links their original source lineage and regression receipt. The regression
checked 2,389,436 visibility/division cases, 4,915,820 conservative depth cases,
and 97 exact frame/state comparisons per scene/preset across four families.

## Reject a projected sample before dividing or reading material

Let `n=(eye-height)*focal`, positive sample depth `z`, screen horizon `h`,
and `ceiling>0` be the highest still-unfilled row boundary. A sample is visible
when `max(0,h+n/z)<ceiling`, using C++ integer division toward zero. Define
`limit=ceiling-h`; the exact test is:

```cpp
bool visible = limit > 0 ? n < limit*z
                         : n <= (limit-1)*z;
```

The nonpositive branch matters: replacing truncation with floor division can
create a one-row seam around the horizon. The positive-ceiling precondition
also matters. Once a column is fully covered, stop its traversal before calling
the helper. Bound both products and the numerator to avoid signed overflow.

The reusable order is height lookup → integer visibility test → material read
and quotient → shading → span write. Height is required for the visibility
decision; packed material decode, neighbour lighting, ripple and fog can wait.
Keep the true projected top until after comparing it with the ceiling.
Clamping it to `height-1` first turns an offscreen sample into a false bottom
row, which breaks the equivalence and exact output.

See the actual ordering and direct reference in
[`v2l.inc`](../../src/population/stormglass_lmn/v2l.inc), with its isolated
[source and replay](../../experiments/voxel-worlds-003/prototype-stormglass-v2x/v2l/README.md).
Lantern samples depths 3…144 in steps of three: at most 48 samples per column,
15,360 visits per frame. Its current reciprocal array is 145×2 = **290 bytes**
of read-only data. Sample/quotient counts are workload facts, not cycle counts.

## Replace bounded division with one reciprocal correction

`voxelDivideByDepth(n,z,r)` uses `r=floor(65536/z)`:

```cpp
unsigned magnitude = unsigned(n < 0 ? -n : n);
unsigned q = (magnitude*r) >> 16;
q += (q+1u)*z <= magnitude ? 1u : 0u;
int result = n < 0 ? -int(q) : int(q);
```

The shared documented/tested contract is **2≤z≤168 and |n|<65,536**, with the
matching floor reciprocal. The estimate cannot exceed the true magnitude
quotient and is at most one low in this domain; the conditional increment
therefore restores exact truncation. Sign restoration occurs after the
unsigned magnitude calculation. The domain excludes `INT_MIN`, so its
negation is safe, and bounds the unsigned product. Do not generalize the
helper to arbitrary numerators/depths without a new range proof and oracle.

Bake reciprocals once for fixed depth steps, and assert the caller's focal,
height/eye range and maximum depth. The table entry for z=1 is not a valid
uint16 reciprocal of 65,536; no caller may use it. Lantern's loop starts at 3,
while Amber and Breakwater use 4…168 in steps of four. Their 169-entry tables
occupy 338 bytes each, although only the stepped depths are sampled.

Preserve a direct `n/z` implementation for regression and physical comparison.
Fewer divisions in a source-level counter may still cost more after branch,
table-load and multiply overhead, as Lantern's physical negative result shows.

## Tighten the remaining depth conservatively

Once `limit=ceiling-horizon≤0`, even the highest possible future cell must meet
`height_budget >= (1-limit)*z`, where
`height_budget=(max_height-eye)*focal`. The helper applies:

```cpp
if (limit > 0) return old_depth;
int slope = 1-limit;
return height_budget >= slope*old_depth ? old_depth
     : height_budget > 0 ? height_budget/slope : 0;
```

Apply it after an accepted visible span lowers the ceiling. Keep the upper
height bound conservative, recompute it if terrain changes, and retain the
original far depth above the horizon. A returned bound need not align with the
sample step: the existing `z<=last_depth` test naturally stops at the last
allowed stepped sample. Never replace the conservative maximum with a local
or typical height to obtain a larger apparent gain; that changes geometry.

Lantern's direct and visibility-only variants use the same reference far
depth. Its bounded variant adds this pruning, keeping map, route, materials,
controls and native output identical. The independent host replay also records
20,547,387 → 4,653,387 visits across nine nonzero route snapshots, and
20,547,387 → 3,094,623 quotient/material operations with the visibility test.
Those cumulative source-operation counts must not be reported as a target
77%/85% frame-time gain.

## Advance exact span elevation with a signed quotient stepper

For a descending screen span, the texture elevation repeatedly uses
`eye-((y-horizon)*depth)/focal`. `SignedQuotientStepper` initializes the exact
quotient/remainder once, then advances them while y descends. It handles
positive/zero/negative quotients and remainder sign changes. A naive arithmetic
right shift, floor division or unsigned recurrence can differ at the horizon.

Use a positive divisor, bound `(y-horizon)*depth` and the update arithmetic,
and retain exact C++ division as the oracle. Initialize at the span's bottom,
read the current elevation before descending, and handle the top/rim pixel
with the same quotient sequence. The shared helper supports a general step;
do not silently assume `depth<focal` at another caller.

Amber's direct reference and optimized span implementation are in
[`stormglass_v2m.cpp`](../../experiments/voxel-worlds-003/prototype-stormglass-v2x/v2m/src/stormglass_v2m.cpp).
Twenty original host cases match the full native RGB565 image and state.
At its recorded frame 64 example, 57,884 per-row quotient expressions become
4,965 span stepper setups. This proves the arithmetic/output change, not its
isolated physical speed; the later physical Amber baseline already contains it.

## Hoist discrete fog and shade decisions

Amber's binary dark/lit modifiers produce only four base shades per span.
Compute the four `voxelFog` results before the row loop and choose among them.
The recorded example reduces fog evaluations from 57,884 to 19,860, retaining
exact pixels. Lantern instead has material-specific row patterns, so its
useful hoists differ; avoid forcing all scenes into a four-shade architecture.

`voxelFog(color,target,amount)` preserves
`color+(target-color)*amount/256`. Signed division truncates toward zero.
Replacing `/256` with a signed right shift changes negative intermediate
rounding, and clamping before adding the rim changes saturated highlights.
Keep those semantics explicit in an oracle. Fog here operates on palette
indices, preserving the existing visual model; it is not a claim of linear
RGB light blending.

## Physical Lantern and Breakwater results

These are same-image comparisons from the
[complete physical report](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md):
mission MAC `b8:bb:11:82:b2:24`, classic ESP32, 240 MHz CPU/40 MHz LCD,
application O3/dependencies O2, native 320×240, 16-row strips. Kernel cases use
preset 0, parameters (.5,.5), auto horizon, window transport, raster worker on,
HUD/cap/damage off, two repeats of 30 warmups + 96 timed fixed steps.

| Variant | Update worker | Median update | Median complete interval | Worst interval |
|---|---:|---:|---:|---:|
| Lantern direct | 0 | 15.557 ms | 52.014 ms | 53.049 ms |
| Lantern visibility only | 0 | 15.838 ms | 52.999 ms | 53.117 ms |
| Lantern bounded | 0 | 11.262 ms | 48.000 ms | 49.037 ms |
| Lantern direct | 1 | 8.069 ms | 44.998 ms | 46.071 ms |
| Lantern visibility only | 1 | 8.206 ms | 44.999 ms | 46.068 ms |
| Lantern bounded | 1 | 5.802 ms | 42.829 ms | 43.167 ms |
| Breakwater serial | 0 or 1 | 18.737 ms | 55.115 ms | 59.043 ms |
| Breakwater interleaved | 0 | 18.741 ms | 55.119 ms | 59.039 ms |
| Breakwater interleaved | 1 | 9.088 ms | 45.786 ms | 47.186 ms |
| Breakwater grouped four | 0 | 18.741 ms | 55.119 ms | 59.039 ms |
| Breakwater grouped four | 1 | 9.099 ms | 45.791 ms | 47.172 ms |

Bounded Lantern improves median update by 27.6% on one core and 28.1% with the
worker versus direct traversal. Complete intervals improve by 7.7% and 4.8%:
roughly 35 ms of presentation work still dominates. Visibility-only is 1.8%
slower in single-core update and gives no supported displayed-frame gain.
Keep the negative result rather than predicting speed from removed divisions.

Breakwater interleaving with its update worker improves median update about
51.5% and complete interval about 16.9%. Grouped-four is effectively tied;
these repeats do not support preferring it. `parallel` selects the RGB565
raster worker; `compute` passes the worker to scene update. Serial Breakwater
ignores the latter, so setting `compute 1` alone does not split its projection.

`voxelColumn()` hardcodes 320 work items and a 160-item lane split. Serial maps
work directly to x; interleaved maps two lanes to alternating columns;
grouped-four assigns four adjacent columns to each lane. Both must remain
complete, disjoint permutations, including arbitrary partial work ranges.
Current column owners write distinct indexed bytes and read immutable maps.
Changing to packed word writes needs a fresh ownership/race proof. Check the
actual dispatcher in [`v2n.inc`](../../src/population/stormglass_lmn/v2n.inc) and
the [321-split host audit](../../experiments/voxel-worlds-003/prototype-stormglass-v2x/v2n/evidence/host-replay-001.log).

The primary scene matrix covers 3,456 frames; the kernel matrix covers 2,304.
All 5,760 intervals meet 83,333 µs; none reaches 35,714 µs. Every final software
frame/state pair matches its 126-step native oracle. These facts establish
image-scoped render/submit/transfer timing and software equality. They do not
measure LCD GRAM, optical scanout, tearing, motion appeal or physical touch.

## Amber002: exact caches and optional SRAM substitution

[`prototype-amber-kernel-002`](../../experiments/voxel-worlds-003/prototype-amber-kernel-002/README.md)
keeps frozen Amber source and three private candidates behind
`makeAmber002(variant)`. No scene detail, map, camera, precision or output
resolution changes. They are independent candidates, outside the measured
777,472-byte l/m/n image above.

| Variant | Exact operation | Arena and object cost |
|---|---|---|
| 0 | Cache sky row indices and sun coordinates after projection | 101,376 B arena; 240-byte row cache plus scalar metadata in scene object |
| 1 | Variant 0 + preclamped four-shade table, hoisted eye/world offsets and specialized quotient recurrence | Same arena; temporary four-shade table on stack |
| 2 | Cached sky/four-shade kernel with SRAM quotient magnitudes instead of per-row stepping | 110,112 B arena; 8,736 B added LUT |

The sky expression depends on y/horizon/frame/preset but not on x. Cache
palette-independent indices, then read the current RGB565 palette during pure
`renderSpan`. This preserves live palette changes and concurrent row rendering.
The new span table clamps four ordinary shades once, while the rim clamps its
unclamped shade + rim separately. Hoisted offsets preserve each dark/lit test.

The specialized stepper assumes **depth 4…168 < focal 224**. Its quotient step is
zero, allowing `r-=depth; if(r<0&&(q>0||r<=-224)){r+=224;--q;}` after each row.
The exhaustive 2,609,376-case oracle covers descending values and sign crossings
against direct division and the general stepper. This rule must not be reused
for larger steps without a new derivation.

The optional LUT stores `floor(abs(y-horizon)*depth/224)` as unsigned bytes.
Rows 0…239 and horizons 32…144 bound absolute distance to 207, maximum quotient
to 155, and the table to 42 depths × 208 distances = 8,736 B. Apply the sign after
lookup to preserve truncation. Its 110,112-byte total arena fits below 144 KiB,
but a budget ceiling does not prove an allocator can admit it or that SRAM
traffic improves target time. Keep it optional until heap/largest-block and
complete-frame measurements justify it.

At default preset 0/auto/.5,.5 after 64 updates, source-level sky divisions/sines
move from 18,916 each per full rendered frame to 240/one per projection; shade
clamps move from 57,884 to 24,825 in variant 1. A compiler may hoist/transform the
original expressions, so these are source work counts, not measured instruction
reductions. Cached work also has a fixed cost when little sky is visible.

The [canonical host receipt](../../experiments/voxel-worlds-003/prototype-amber-kernel-002/evidence/host-003.log)
records 741 complete native tiled RGB565 frames per candidate and 17,307
per-update state comparisons, with three presets/seeds, eight palettes,
pace/eye endpoints, multiple horizons and route 640. Short arenas are refused.
The [Xtensa O3 object probe](../../experiments/voxel-worlds-003/prototype-amber-kernel-002/evidence/target-001.log)
reports 7,136 B candidate text versus 9,428 B frozen text, zero data/BSS. These
are translation-unit sections, with no complete app link or physical speedup.
The cumulative desktop timings use fixed mode order and are not a randomized
target benchmark. Prefer a physical sky-only/variant 1 comparison before
spending 8,736 B on variant 2.

## Amber003: target evidence decides which invariants are worth caching

The [rebased Amber003](../../experiments/voxel-worlds-003/prototype-amber-kernel-003/README.md)
retains the batch API and adds an optional synchronous320-column job through
the existing compute executor. Sky rows/sun are rebuilt at init, frame and
horizon changes; palette expansion stays live. The worker sees immutable job,
map and cache inputs and writes disjoint columns. It joins before the stack
job expires. Native observational counters are removed from candidates to
avoid shared writes; the target reference already compiles them out under
ARDUINO, so removing host counters is not a target speed explanation.

The [complete physical report](../../experiments/voxel-worlds-003/evidence/amber003-physical-001/PHYSICAL-RESULTS-001.md)
binds clean source `d37ada0`, tree `501db7c6`, app `1abe1bbb`, 48 ABBA cohorts
and 4,608 presents, **preset 0 only**. At fixed
N1, update medians are 20.864 ms reference,21.718 cache,18.584 math and 10.169
worker. Complete medians are 54.953→43.884 ms for worker; at N4 they are
54.910→43.237 ms. Cache plus arithmetic gives about5.4% lower complete intervals;
combined arithmetic/worker gives 20–21%. All final software images/state match.

Cache-only is a useful negative: complete P50 loses 0.09/0.15% at fixed N1/N4
and 1.56/1.60% in ordinary cap 0/30 traces; tails also worsen. Its sky raster
gets cheaper, but update gets slower. Reference→cache includes column-range
refactoring, so this does not isolate cache construction alone. Worker-versus-
reference includes arithmetic changes; the completed follow-up below isolates compute 0→1.
Do not select an implementation from source division counts or a faster
raster stage already hidden under DMA.

Ordinary cap-0 average FPS is 18.371→19.366 for math and 18.371→23.080 for
worker. Actual endpoints differ and each has a native oracle. All measured
ordinary drops/clamps are zero; all 4,608 intervals pass 12 FPS, none 24/28.
Candidates add252 B live heap versus reference, not arena bytes; largest
block remains86,004 B. The308 B direct object holds the row cache and scalars.
Full source, build, install, resource and phase scopes are in the report.
Keep worker as an explicit audition mode pending broader controls and endurance, and preserve the original reference for future comparisons.

The [same-image follow-up](../../experiments/voxel-worlds-003/evidence/amber003-followup-001/README.md) isolates two changes over presets 0/1/2 and equal N1/N4 work: cache→math with compute off lowers complete P50 5.38–5.58%; compute 0→1 on the same worker alias lowers it 15.46–16.69%. It retains another 48 cohorts / 4,608 intervals / 48 exact final native pairs. Every repeat pair improves P50/P95/P99/maximum. This supports attribution to the exact math kernel and joined column partition, while the earlier reference comparison remains the combined gain. Worker averages 22.87–23.00 FPS; no observed sample reaches 28 FPS. The fixed-work study does not extend the earlier ordinary-playback trace to other presets.

## Retain fixed steps and skip unobserved intermediate projections

The [exact update-batching prototype](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-001/README.md)
addresses interactive catch-up. The ordinary loop can run up to four fixed
simulation steps before one presentation. For l/m/n, baked maps and camera
evolution do not read the projected image, so intermediate cache projections
can be skipped while every supplied state update is retained.

The proposed `Scene::updateBatch()` defaults to sequential `update()` calls.
Only proven static-map scenes override it; `NamedScene` forwards to the inner
scene. `App::stepBatch(0…4)` builds exact frame/time/dt/parameter/horizon/compute
contexts on the stack, advances every supplied step, and projects at the end.
No input mutation, render or state observation may occur within a batch.
Paused/unselected apps and invalid counts do not advance. No extra pixel
buffer, scene-arena bytes or per-frame heap allocation is needed.

| Supplied steps before one present | Old projections | Batched projections | Removed projections |
|---:|---:|---:|---:|
| 1 | 1 | 1 | 0% |
| 2 | 2 | 1 | 50% |
| 3 | 3 | 1 | 66.7% |
| 4 | 4 | 1 | 75% |

The [current native replay](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-001/evidence/scheduler-execution-004.log)
passed 3,072 full RGB565/state comparisons over seven voxel IDs + Gate fallback,
three presets, compute off/on, 64 batches cycling 1/2/3/4. It preserves 7,680 fixed
steps; voxel update projection calls fall 6,720→2,688, a 60% reduction for that
chosen batch mixture. Context probes include supplied uint32 frame wrap;
guarded arenas, pause/no-op calls and pure rendering also pass.

The same [three-test receipt](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-001/evidence/scheduler-tests-004.log)
also executes the generated **actual ESP32 `main.cpp`** through the existing
hardware/RTOS doubles, once per batch mode. Each mode passes 864 interactive
cases: six scene IDs including Gate, all presets, pause off/on, elapsed times
0…150 ms and three initial accumulator values. It asserts all 0…4-step paths,
dropped/clamped time, exact remaining accumulator, final frame/state/native
pixels and drained DMA. The chosen matrix counts 1,035 update projections with
batching off versus 315 with it on; this is a work-count comparison, not a
69.6% time/FPS gain. Cases reselect the scene before one loop; the separate
160-step replay covers state evolution. Scheduler tests disable compute/display
workers, while the API replay exercises compute off/on.

Both scheduler modes also run 30 benchmark warmups plus four measured samples
with 90 ms supplied elapsed time per loop: each still executes one step and one
projection, final output equals 34 sequential steps, and dump restores pause.
`VISIONS_VOXEL_UPDATE_BATCH=1` changes interactive catch-up placement; benchmark
warmup/collection intentionally keep one `App::step()` per presentation. A
96-frame fixed-step benchmark therefore bypasses this optimization.

A [classic ESP32 target probe](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-001/evidence/target-build-004.log)
links with app O3/framework O2. Its [retention audit](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-001/evidence/target-symbols-004.json)
requires six exact linked methods: App, default Scene fallback, NamedScene and
l/m/n overrides. The target ABI confirms 28-byte contexts, a 112-byte four-context
array and a 160-byte static Xtensa entry frame for `App::stepBatch` (excluding
callees/worker stacks). Zero-count calls return before constructing the array.
The probe's 279,201-byte flash/21,048-byte static RAM totals include framework;
it allocates no scene arena and never runs the scenes. They do not describe the
complete renderer or its memory headroom. It is not an installable application.

The original [patch and reproduction commands](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-001/README.md)
remain frozen as the first prototype. Adding a virtual Scene method requires
rebuilding every scene and application translation unit together. The later
batch 002 image below completes that integration and physical timing campaign;
it does not retroactively turn this first probe into an executed application.
Faster work changes future wall-time catch-up counts, even when final state is
exact for the same supplied contexts. Feedback scenes need a separate proof
before omitting any update/projection.

The subsequent [batch 002 candidate](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-002/README.md)
is applied to shared source and physically exercised on clean source `6802b113`.
It adds default-off `batch 0/1`, default-one `benchsteps 1…4` and a
bounded `trace` recorder using the existing sample array. Fixed-work off/on
pairs supply identical contexts; ordinary traces use the actual accumulator,
cap, clamp and drop paths. The collection boundary removes only UART barrier
time from clock anchors, preserving the last warmup frame's work and remainder.
The finish record/status burst restores Idle before the host can observe the
end line. Its maximum 3,289 bytes fits the 3,401-byte admission with 112 bytes
reserved, using the existing ring and formatter.

The [permanent regression project](../../tests/batch_trace/README.md) compiles
actual shared source against narrow hardware doubles. It passes 3,072 API
image/state comparisons, 192 fixed-work cases, 16 traces over 856 ordinary
loops, and the unchanged legacy six-group protocol model. Separate review
adds all-39-scene fallback checks, nonzero-cost clock tests and immediate
host-command closure tests. These are software qualification, not physical
speedup. The [physical rig](../../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/README.md)
keeps fixed-work and ordinary-playback cohorts distinct and requires final
native references at the actual supplied/recorded simulation frame.

The [completed report](../../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/PHYSICAL-RESULTS-001.md)
retains 48 fixed-work cohorts / 4,608 presents and 24 ordinary cohorts / 2,304
presents. All 72 final state/image pairs match full-tree native references.
At N=4, complete medians fall 58.449→40.001 ms (Lantern),
116.989→54.985 ms (Amber), and 69.739→42.786 ms (interleaved Breakwater).
N=1 medians change by at most 1 µs; small tail regressions are retained.
Ordinary cap-0 average FPS is 18.738→25.003 / 8.548→18.218 / 14.249→23.398.
Amber's 192 dropped steps and 1,631,297 µs clamped time per measured control
cohort become zero with batching; Breakwater's 20 dropped steps become zero.
Ordinary modes reach different final camera states and each has its own oracle.
No detail, colour, native pixels or supplied simulation contexts are removed.
All 3,456 batched intervals pass 12 FPS; none of 6,912 samples meets 28 FPS.
The slowest batched interval is 56.082 ms. Timed free heap/largest block minima
are 127,496/86,004 B; observed loop/worker stack high-water minima are
4,028/3,500 B remaining. These observations do not prove long endurance,
optical cadence or owner motion acceptance. Keep `batch 1` explicit for continued
auditions until broader scene/preset/transition qualification is complete.

## Periodic grain selectors: short local LUTs and Boolean masks

The isolated [grain specimen](../../experiments/voxel-worlds-003/prototype-amber-grain-lut-001/README.md) takes another route to the four-shade span selector. Its two predicates depend on `(a-q) mod 16` and `(b-q) mod 32`; therefore the combined ordinary shade repeats every 32 quotient values. Build a 32-byte table once for a sufficiently long span and index it by `uint32_t(q)&31`, or rotate two 32-bit masks and read bit `(-q)&31`. Keep the original quotient recurrence and separately clamp the raw rim shade plus its highlight. A LUT of already clamped ordinary colors cannot replace that rim expression.

Five competing implementations retain direct dispatch as a control, LUT thresholds 16/32/64, and packed masks. Threshold32 removes the most counted predicates in the retained workload (15.45%), but setup, stores, loads and branches remain. LUT16 can build more table entries than the span has pixels. These counts are hypotheses for target timing, not a cycle or FPS gain. A physical comparison must first measure candidate Direct against the unchanged reference to reveal strategy dispatch and changed compiler inlining before assigning a benefit to LUT or masks.

Host qualification covers 1,054,392 selector/rotation cases, 1,560 complete RGB565 images and 8,220 state checks. Actual classic Xtensa O3 object compilation keeps the arena at 101,376 B, changes the object 308→312 B and column callback static stack 176→208 B. The five-mode object adds 8,590 B text; this is not a complete linked-image delta. Scratch is local to each joined callback, with no shared LUT or per-frame heap allocation. [Independent peer review](../../experiments/voxel-worlds-003/research/amber-grain-peer-review001/README.md) repeats the host/generator checks and passes; physical gain remains pending. The specimen retains source generator, exact frozen D37 reference, target disassembly/stack files and negative retention-probe findings. Its retained `-MMD` dependency inventory covers 13 local/non-system inputs, not compiler binaries or system headers; the compiler version text is recorded separately. The peer report corrects that scope without rewriting the frozen receipt.

## Older exact recipes worth preserving

Rift's [`buildFrameCenterline()`](../../src/population/rift_voxel.cpp) computes
128 interpolated Q8 centerline values once per frame at the camera's common
fractional longitudinal position. Its 256-byte object cache replaces repeated
wrapped interpolation at terrain samples. The ray starts at its first depth
offset and advances by `ray_q8*depth_step`, retaining the same wrapped Q8
arithmetic. Use this only where depths share that fraction and rebuild the
cache when the camera changes. It adds object storage, not arena bytes. There
is no isolated physical speedup result for this change.

Canopy's [`divideProjection()`](../../src/population/canopy_voxel.cpp) differs
from the PR #27 helper: denominator `depth*256`, depth 2…32, reciprocal
`floor(1024/depth)`, Q18 product shift and reachable numerator below 2^18. One
upward product correction restores truncation. Compile-time enumeration covers
the authored Q3 ground range 4…20 and depths; sign is restored afterward.
Preserve those bounds and `static_assert` checks when changing eye/focal/ground.

The [earlier Worlds optimisation](../../experiments/voxel-worlds-003/research/worlds-optimization-001.md)
stores deterministic lit-window decisions in a spare four-bit material code
at map bake time. It avoids hashing static building samples again without
growing the packed map. Column spans advance a destination pointer by 320 pixels
instead of recomputing row multiplication. Displayed sequences match the
reference; internal material-map/state hashes intentionally change. Host timing
drift prevents a target gain claim. Its older reciprocal helper also has its
own narrower numerator contract; check that helper before extending its domain.

## Reproduction and adoption sequence

Run from the repository root, using a fresh build/output directory. Inspect
the linked contract before extending a helper's domain.

Candidate generators write generated inputs and receipts beneath their own
experiment directory. Reproduce a frozen checkpoint in a separate worktree at
its recorded source commit, copying the experiment tools there if they were
recorded in a later documentation commit. Keep those files outside the firmware
fingerprint inputs. Do not rerun generators over the canonical archived
receipts. Running against a later source tree creates a new checkpoint; it
does not reproduce the old input hashes or physical image.

```powershell
cmake -S . -B out/voxel-kernels-repro-001 -G "Visual Studio 17 2022" -A x64 -DVISIONS_STORMGLASS_LMN_EXPERIMENT=ON
cmake --build out/voxel-kernels-repro-001 --config Release --parallel 4
ctest --test-dir out/voxel-kernels-repro-001 -C Release --output-on-failure -R "^(voxel_renaissance_(exact|routes)|stormglass_lmn_integration)$"

cmd /c experiments\voxel-worlds-003\prototype-amber-kernel-002\tools\build-host.cmd
& experiments/voxel-worlds-003/prototype-amber-kernel-002/tools/compile-target.ps1

python experiments/voxel-worlds-003/prototype-voxel-update-batch-001/tools/make_candidate.py
cmake -S experiments/voxel-worlds-003/prototype-voxel-update-batch-001 -B experiments/voxel-worlds-003/prototype-voxel-update-batch-001/build -G "Visual Studio 17 2022" -A x64
cmake --build experiments/voxel-worlds-003/prototype-voxel-update-batch-001/build --config Release --parallel 4
ctest --test-dir experiments/voxel-worlds-003/prototype-voxel-update-batch-001/build -C Release --output-on-failure
```

The live resident environment for the experimental l/m/n lineup is
`cyd-serial-ota-stormglass-lmn`: app O3, dependencies O2, fixed 240/40 MHz and
dual OTA partitions. Keep the compiler split: global O3 triggered a retained
LovyanGFX compiler internal error in the separate DMA probe. No target compiler
change or more aggressive arithmetic flag has been shown safe by these results.

For physical testing, first build/package the complete intended image, install
with a retained-session self-test/VALID-slot receipt, and verify exact source
and app provenance. The
[capture rig](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/README.md)
documents fixed COM28 ownership and commands. After setting its package and
installation paths, an offline plan and a new kernel campaign are:

```powershell
$kernelRig = "experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001"
$kernelPackage = "$kernelRig/installed-image-001/ota-app-only"
$kernelInstall = "$kernelRig/install-candidate-001/receipt.json"
python "$kernelRig/campaign.py" plan --package $kernelPackage --install-receipt $kernelInstall --profile kernels --repeats 2
python "$kernelRig/campaign.py" capture --package $kernelPackage --install-receipt $kernelInstall --profile kernels --repeats 2 --output "$kernelRig/kernels-NEW"
python "$kernelRig/analyze.py" --capture "$kernelRig/kernels-NEW" --package $kernelPackage --install-receipt $kernelInstall
```

The example package/receipt paths are the preserved l/m/n checkpoint; replace
them when another exact image is installed. Identity checks reject a mismatch.
Those profiles cover the registered reference/visibility/bounded and schedule
aliases; they do not automatically test Amber002 variants or the interactive
batch scheduler. Add honest variant aliases and explicit mode grouping before
using a new candidate. Preserve baseline/negative captures and run repeated
matched cohorts with full frame/state hashes, native oracle checks, interval
P50/P95/P99/max, simulation/raster/presentation phases, heap and largest block.
Observe motion and longer stability after selecting a kernel. Phase times may
overlap and must not be summed as independent CPU occupancy.

## Exact provenance to carry into another implementation

The measured l/m/n checkpoint is clean source
`9d3ce64d9933048e745a4977de1d61693929fc56`, tree
`5411fd31f6cf15d69abb43a873d3582860169853402e55e70c5b992665f32c45`,
app SHA256
`86e07ef403fbd50ff064aaab3f3f4f505afc3040d5f81cd68b05303d9576dc72`.
Its [manifest](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/installed-image-001/ota-app-only/manifest.json),
[raw kernel audit](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/kernels-001/analysis.json),
[native hash audit](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/kernels-001/host-oracle-audit.json)
and [installation receipt](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/install-candidate-001/receipt.json)
bind the claims to one image. Repository merges or later flags do not transfer
that qualification to a new binary.

Amber002's
[inventory](../../experiments/voxel-worlds-003/prototype-amber-kernel-002/evidence/provenance.json)
hashes frozen source, generated candidate, shared helpers, tools, receipts and
binary artifacts. Its input tree is
`e3369bb2c0b001069835833a1eaf6166db7e57091ecf815ad0b8c74ba5dde4ee`.
The [batching inventory](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-001/evidence/provenance.json)
records the generated patch/base inputs and native replay. Neither inventory
describes a physically installed optimized candidate. When porting, retain the
arithmetic domains, packing/ownership assumptions, exact oracle and target
measurement boundary alongside the implementation.
