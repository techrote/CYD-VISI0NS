# Exact voxel update batching prototype

This isolated candidate addresses repeated full reprojection during interactive
catch-up. It supplies a reviewable patch, generated shared-code copies and an
executed native comparison, actual firmware-loop software model and a classic
ESP32 linked-method probe. Shared firmware inputs remain unchanged. It is not
integrated into an application image, flashed or physically measured.

The current patch is rebased onto clean source commit
`49c83777af2ee73328212418652139e9bf46d509`, source tree
`ada9e83001b8318247756673571e0166b9e292f9daa20021c9c70983f5028b86`.
It retains the DMA preparation controls and the corrected v2n serial schedule
capability metadata. Initial receipts ending `001` used the previous generated
source; their normalized input hashes and patch are preserved separately.
The current acceptance receipts are scheduler/build/symbol audit `004` below.

## Why it matters

The ESP32 interactive loop can call `App::step()` up to four times before a
single displayed frame. Each l/m/n step advances a cheap camera state and
reprojects an entire indexed native image. Only the final image is submitted.
Thus a slow presentation can trigger additional expensive projections on the
next pass, even though those intermediate images are never presented. The
existing benchmark deliberately executes one fixed step per presentation, so
its timing does not expose this catch-up amplification.

All three l/m/n specimens use static baked maps. Their camera/frame/control
evolution does not read the prior projected image. This allows every simulation
step to be retained while only the final cache projection is produced. This
optimization is unsuitable for feedback/simulation scenes that read the image
unless a separate exact proof exists.

## Candidate behavior

`Scene::updateBatch(frames,count)` defaults to the original sequential update
loop. The l/m/n overrides retain every camera coordinate, yaw, frame increment,
parameter and horizon assignment, then perform the final projection once. The
`NamedScene` adapter forwards the batch operation so the experimental kernel
aliases use the same path.

`App::stepBatch(count)` accepts 0–4 steps and builds their exact frame numbers,
integer time values, dt, parameters, horizon and compute context on the stack.
Paused/unselected apps and invalid counts do not advance. A zero count returns
before creating the context array. No pixel buffers,
scene-arena bytes or per-frame heap allocations are added. The synchronous API
does not permit rendering, input mutation or state observations inside a batch.

The patch's `VISIONS_VOXEL_UPDATE_BATCH=1` opt-in changes only the interactive
catch-up call placement. Existing accumulator subtraction, four-step cap,
dropped-step accounting and presentation remain. Benchmark warmup/measurement
still call the existing single `App::step()`, preserving their exact sequence.
Batching will alter future interactive catch-up counts through its changed
execution time; that is normal wall-time scheduling behavior and needs physical
smoothness qualification.

| Supplied fixed steps | Reference update projections | Batched projections | Eliminated update projections |
|---:|---:|---:|---:|
| 1 | 1 | 1 | 0% |
| 2 | 2 | 1 | 50% |
| 3 | 3 | 1 | 66.7% |
| 4 | 4 | 1 | 75% |

Projection counts describe update work, not total CPU time or FPS. Initial
scene baking/projection and immediate live horizon changes still execute.
These operations are outside the counted update windows below.

## Executed native evidence

MSVC 19.38 Release C++17 `/fp:precise` passed **3,072 full native RGB565/state
comparisons**, over seven voxel kernel IDs plus the non-voxel Gate default
fallback, three presets, compute off/on, and 64 groups with batch lengths
cycling through 1/2/3/4. The groups vary pace, eye height and auto/32/144 horizon;
they include paused calls, zero/invalid counts, exact App frame progression,
pure rendering and guarded scene arenas. The 64 groups preserve 160 simulation
steps per case. Across the test, **7,680 fixed steps** were retained.

Instrumented voxel update-triggered projection calls were **6,720 versus
2,688**, a 60% reduction for this chosen mixture of batch lengths. Counter
increments occur at project entry before any executor dispatch and do not
create cross-core races. Instrumentation is gated by
`VISIONS_BATCH_INSTRUMENT`; it is absent from an ordinary application build.
The default Scene fallback also passes a context probe covering exact frame,
time, dt, parameter and horizon values, including supplied uint32 frame wrap.

The original [raw replay](evidence/host-replay-001.log) is retained. The current
[three-test receipt](evidence/scheduler-tests-004.log) and
[full execution log](evidence/scheduler-execution-004.log) repeat these exact
comparisons on the updated source base and add the scheduler tests below.

### Actual firmware-loop model

The test includes the generated **actual ESP32 `main.cpp`** and executes its
`setup()`, `loop()`, `startBench()` and dump path, compiling separately with
`VISIONS_VOXEL_UPDATE_BATCH=0` and `=1`. Hardware, DMA, clocks and FreeRTOS use
the repository's existing narrow firmware doubles. Each execution compares the
resulting LCD image and scene state against an independent App advanced by the
same supplied number of sequential fixed steps.

Each mode passes **864 interactive cases**, covering l/m/n, both n worker
schedule aliases, Gate's default fallback, all three presets, pause on/off,
elapsed time of 0/16666/16667/33334/50001/66668/100000/150000 microseconds and
initial accumulator values of 0/16666/100000 microseconds. Assertions require
all 0–4-step paths, elapsed-time clamping, excess-step dropping, exact remaining
accumulator, final App frame/state/pixels and drained DMA. Compute and parallel
display are disabled in this scheduler model; compute off/on is covered by the
separate 3,072-comparison API test.

| Actual loop mode | Interactive cases | Voxel update projections | Matched sequential reference |
|---|---:|---:|---:|
| Batch disabled | 864 | 1,035 | 1,035 |
| Batch enabled | 864 | 315 | 1,035 |

The 69.6% reduction in the second row is a projection-count result for this
particular supplied-time matrix, not a time or FPS measurement. Each case
reselects its scene and tests one loop; the separate API replay covers evolving
state over 160 fixed steps per case. These are complementary tests, not a model
of real execution-time feedback.

Both modes additionally execute 30 benchmark warmup steps and four measured
steps with 90ms supplied elapsed time per loop. Every warmup/measurement still
advances **one** step and projects once. Final pixels/state match 34 sequential
steps; dump completion restores the prior paused state. The batch switch has
no benchmark-score effect in this test.

### Classic ESP32 compilation and retained methods

The [dedicated probe configuration](platformio.probe.ini) pins ESP32/LX6,
240MHz CPU, 40MHz flash, Arduino 2.0.17 and Xtensa GCC 8.4. Application sources
compile with `-O3`; framework dependencies retain `-O2`. The
[target build](evidence/target-build-004.log) passes. Volatile factory/member
dispatch retains the code under optimization and linker garbage collection;
the [symbol audit](evidence/target-symbols-004.json) requires the exact linked
`App::stepBatch`, default Scene fallback, NamedScene forwarding and all three
voxel override entry points. It rejects a constructor-only/object-only success.

The incomplete probe reports **279,201 bytes flash and 21,048 bytes static
RAM**. These are framework-inclusive probe totals, not the complete renderer's
size, memory headroom or the cost of this optimization. The probe has no scene
arena and never initializes/renders a scene. Its execution gate remains false;
it is **not an installable CYD application**.

The target ABI assertion verifies 28 bytes per `FrameContext`, so four contexts
occupy 112 bytes. The retained
[App::stepBatch disassembly](evidence/target-stepbatch-004.disassembly.txt)
has a 160-byte Xtensa entry frame; this includes ABI/compiler storage and
excludes all callees and worker stacks. The scene arena remains 101,376 bytes,
and the code adds no pixel buffer or per-update heap allocation. Complete
application flash cost and actual stack high-water remain unmeasured.

There is no target execution, wall-time speedup, display cadence, smoothness or
endurance result. The benchmark's one-step path is intentionally unchanged, so
this is primarily an interactive performance candidate rather than a
benchmark-score optimization.

## Reproduction and integration

From the repository root:

```powershell
python experiments/voxel-worlds-003/prototype-voxel-update-batch-001/tools/make_candidate.py
cmake -S experiments/voxel-worlds-003/prototype-voxel-update-batch-001 -B experiments/voxel-worlds-003/prototype-voxel-update-batch-001/build -G "Visual Studio 17 2022" -A x64
cmake --build experiments/voxel-worlds-003/prototype-voxel-update-batch-001/build --config Release --parallel 4
ctest --test-dir experiments/voxel-worlds-003/prototype-voxel-update-batch-001/build -C Release --output-on-failure
git apply --check experiments/voxel-worlds-003/prototype-voxel-update-batch-001/update-batch.patch
python -m platformio run -d . -c experiments/voxel-worlds-003/prototype-voxel-update-batch-001/platformio.probe.ini -e voxel-batch-probe
python experiments/voxel-worlds-003/prototype-voxel-update-batch-001/tools/check_target_symbols.py
python experiments/voxel-worlds-003/prototype-voxel-update-batch-001/tools/provenance.py
```

`tools/check_native.ps1` combines candidate generation, native build, all three
tests and patch applicability checks. Supply `-CMake`/`-CTest` absolute tool
paths when they are not on PATH. The retained provenance inventories generated
inputs, shared source/model input hashes, all three native executables and the
target ELF/bin. Regenerating updates the patch's base; retain original receipts
before doing so and rebuild/retest before treating the new source as qualified.
Adding a virtual Scene method changes its vtable layout: rebuild all application
and scene translation units together. The patch is a source change, not a
loadable binary scene plug-in or a compatible replacement object for an older
firmware image.

The generator asserts expected source patterns and writes only this experiment.
Its [patch](update-batch.patch) can be applied to a disposable matched worktree.
Build both off/on images with the resident OTA environment and matched clocks,
maps, seeds, palette, route, controls and display settings. Require complete
target build/first-frame self-test, exact software output, interactive step-count
and timing traces, service gaps, heap/stack headroom and sustained motion before
adopting it. Measure workloads requiring two, three and four fixed steps; an
uncapped one-step benchmark alone will not test this mechanism.
