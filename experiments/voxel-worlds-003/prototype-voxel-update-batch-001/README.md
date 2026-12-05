# Exact voxel update batching prototype

This isolated candidate addresses repeated full reprojection during interactive
catch-up. It supplies a reviewable patch, generated shared-code copies and an
executed native comparison. Shared firmware inputs remain unchanged. It is not
integrated, target-built, flashed or physically measured.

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
Paused/unselected apps and invalid counts do not advance. No pixel buffers,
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

The [raw replay](evidence/host-replay-001.log) is host evidence only. There is
no target compile, stack high-water, complete firmware-memory, wall-time
speedup, display cadence, smoothness or endurance result. The benchmark's
one-step path is intentionally unchanged, so this is primarily an interactive
performance hypothesis rather than a benchmark-score optimization.

## Reproduction and integration

From the repository root:

```powershell
python experiments/voxel-worlds-003/prototype-voxel-update-batch-001/tools/make_candidate.py
cmake -S experiments/voxel-worlds-003/prototype-voxel-update-batch-001 -B experiments/voxel-worlds-003/prototype-voxel-update-batch-001/build -G "Visual Studio 17 2022" -A x64
cmake --build experiments/voxel-worlds-003/prototype-voxel-update-batch-001/build --config Release --parallel 4
ctest --test-dir experiments/voxel-worlds-003/prototype-voxel-update-batch-001/build -C Release --output-on-failure
git apply --check experiments/voxel-worlds-003/prototype-voxel-update-batch-001/update-batch.patch
```

The generator asserts expected source patterns and writes only this experiment.
Its [patch](update-batch.patch) can be applied to a disposable matched worktree.
Build both off/on images with the resident OTA environment and matched clocks,
maps, seeds, palette, route, controls and display settings. Require complete
target build/first-frame self-test, exact software output, interactive step-count
and timing traces, service gaps, heap/stack headroom and sustained motion before
adopting it. Measure workloads requiring two, three and four fixed steps; an
uncapped one-step benchmark alone will not test this mechanism.
