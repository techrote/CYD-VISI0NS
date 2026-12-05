# Amber003: exact cache, arithmetic and single-worker projection

This isolated prototype rebases the reviewed Amber002 sky-cache and arithmetic
variants onto **current M with its exact batch API**. Native equality and
classic ESP32 translation-unit/resource checks pass. No shared source, registry,
root build environment, port or hardware is changed. Target timing and physical
qualification remain **NOT-RUN**.

The frozen base is commit `6802b11316588576eb86d6a4c81a35572256b740`;
[`frozen/v2m.inc`](frozen/v2m.inc) has SHA256
`4a858fa024e537338273f467e1a479043bd06be4d8ce4983e0bee8b3fb2910f8`.
The [generator](tools/make_candidate.py) verifies the Amber002 generator hash
and reads its reviewed fast-span implementation as data. It never runs or
rewrites historical tools/artifacts. [Source lineage](evidence/source-inputs.json)
records every frozen/derived source hash.

| Factory | ID | Implementation | Arena |
|---|---|---|---:|
| `makeAmber003Reference()` | `stormglass-v2m` | Current M, including its batch behavior | 101,376 B |
| `makeAmber003Cache()` | `amber003-cache` | Exact sky row indices/sun cache; existing span arithmetic | 101,376 B |
| `makeAmber003Math()` | `amber003-math` | Cache + four preclamped shades/hoisted offsets/specialized signed recurrence | 101,376 B |
| `makeAmber003Worker()` | `amber003-worker` | Same cache/math + optional synchronous column sharing | 101,376 B |

`makeAmber003(0…2)` also selects the three candidates; other values return null.
The 8,736-byte quotient LUT is absent. Maps, camera, detail, precision, output
colour and native 320×240 resolution are preserved.

## Exact work removed and concurrency contract

Sky row indices and sun coordinates depend on preset, current frame and final
horizon. They are rebuilt once whenever projection runs: init, immediate
horizon/control projection, ordinary update and the last update in a batch.
Palette lookup remains in `renderSpan`, so palette changes require no cache
rebuild. The signed recurrence retains truncation toward zero, including the
zero crossing; static assertions pin focal 224, depth step four and maximum
depth below focal. The rim uses the original **unclamped** shade plus highlight
before its own clamp. Clamping earlier would change bright edge pixels.

Each batch advances every supplied pace, camera position, yaw, frame and
horizon context in order. Only the final projection runs, using the last
altitude and compute pointer. Static maps and camera evolution do not read
intermediate projected images. A zero-length batch does nothing.

The worker candidate reports `supportsParallelUpdate=true` and submits 320
columns through the existing synchronous `ComputeExecutor::forRows` interface.
The caller and one worker receive disjoint column ranges. Maps and job/frame
parameters are immutable until both return; each callback writes only its own
indexed-image columns. The image clear and sky cache complete before dispatch.
The stack job remains alive until the executor joins. With no executor, the
same column kernel executes serially. Cache/math-only variants remain serial.

All candidate observational `WorkCounts` fields/increments are explicitly
removed. They were outside semantic state and must not become shared
non-atomic per-pixel writes. The frozen serial reference retains its diagnostics.
There is no replacement pixel counter, per-frame allocation or worker creation.
The native fixture creates one persistent worker and also stresses skewed
1/160/319/129-column splits; production reuse of the existing backend needs no
new task or scheduler design.

## Executed equality evidence

[Native test](evidence/tests-001.log) and [full replay](evidence/execution-001.log)
pass on MSVC 19.38 Release C++17 `/fp:precise`:

- 2,609,376 specialized quotient comparisons against direct signed division
  and the original general stepper.
- **6,144 mixed batches / 15,360 supplied steps**, across three presets, four
  seeds including zero/default/alternate/UINT32_MAX, and compute off/on.
- **26,208 state comparisons and 4,800 complete native tiled RGB565 comparisons**
  against sequential current M and its existing batched reference.
- Per-context pace/eye endpoints and midpoint, horizons auto/32/144/80,
  immediate horizon/control projections, eight live palettes, empty batches,
  guarded arenas and one-byte-short admission refusal.
- Final-context-only worker dispatch, concurrent pure tiled palette expansion
  and skewed ownership splits. Every route retains 640 simulation steps.

These establish exact software output and state, not target speed or a
ThreadSanitizer result. The concurrent source contract is independently
reviewable: no shared candidate counters, immutable inputs and disjoint writes.
An [independent oracle](../research/next-voxel-headroom-001/amber-review-001.json)
also passes 108 cases, 6,912 state-group matches and 2,700 full native frames,
including reversed irregular partitions, a real persistent NativeRows worker
and unavailable-worker fallback. Its inputs are unchanged before/after testing;
the review found no cache-invalidation or worker-lifetime blocker.
The [existing Amber previews](../prototype-stormglass-v2x/v2m/evidence/previews/)
remain the visual reference because the compared pixels are identical.

## Resource evidence and limits

[GCC8.4 classic ESP32 O3 compilation](evidence/target-002.log) passes with
RTTI/exceptions disabled and Arduino code paths selected. This is an object
compile, with no Arduino/framework link or target execution.

| Resource | Current reference | Three candidate modes |
|---|---:|---:|
| Scene arena | 101,376 B | 101,376 B |
| Target C++ scene object | 56 B | 308 B |
| Native x64 scene object | 96 B | 328 B |
| Synchronous target projection job | — | 20 B on stack |
| Translation-unit text/literals | 11,870 B | 12,205 B |
| Translation-unit data / BSS | 0 / 0 | 0 / 0 |

The target object grows **252 bytes**: 240 cached row indices, two sun integers
and a variant selector. Native object differences also reflect pointer width
and the removed host diagnostics. The actual allocator block sizes remain
unmeasured. ABI probe arrays encode `sizeof` values only; they are never linked
or allocated on the board.

The combined candidate object is **335 bytes larger**, not a flash saving.
That compares one alternative implementation object against the reference.
Keeping both in an experiment adds the candidate object as well as the
baseline; only a complete application link establishes incremental flash use.

[Compiler stack metadata](evidence/resources-002.json) reports candidate
`project` 192 B, column callback 176 B, batch update 96 B and ordinary update
80 B; renderSpan is 32 B. Reference batch/update entries are 176/160 B and
renderSpan 48 B. These are individual compiler entry frames, not high-water or
summed call-chain budgets: inlining, executor and RTOS frames still matter.

Caching pays 240 row calculations even when little sky is visible. The math
variant changes register pressure and branch structure; fewer expressions do
not prove fewer cycles. Worker scheduling and shared memory traffic can offset
parallel work. No native timing ranking or CYD FPS gain is asserted. Preserve
those possible negative outcomes in physical A/B evidence.

All candidates share the column-range extraction and runtime variant branch.
Reference→cache comparisons therefore include that common refactoring;
cache→math compares arithmetic within the same candidate path, and
worker-compute-off→on compares dispatch within the same implementation.

## Reproduction and physical adoption

From the repo root on the matching frozen source:

```powershell
python experiments/voxel-worlds-003/prototype-amber-kernel-003/tools/make_candidate.py
cmake -S experiments/voxel-worlds-003/prototype-amber-kernel-003 -B experiments/voxel-worlds-003/prototype-amber-kernel-003/build -G "Visual Studio 17 2022" -A x64
cmake --build experiments/voxel-worlds-003/prototype-amber-kernel-003/build --config Release --parallel 4
ctest --test-dir experiments/voxel-worlds-003/prototype-amber-kernel-003/build -C Release --output-on-failure
& experiments/voxel-worlds-003/prototype-amber-kernel-003/tools/compile-target.ps1
python experiments/voxel-worlds-003/prototype-amber-kernel-003/tools/report_resources.py
python experiments/voxel-worlds-003/prototype-amber-kernel-003/tools/provenance.py
```

GCC/Clang native builds can additionally enable `AMBER003_SANITIZERS=ON`.
Windows-native and Xtensa receipts here do not claim a sanitizer run.
Provenance hashes frozen sources, helpers, generator, evidence and native/
target artifacts; local attributes preserve their bytes across checkouts.

For a later resident experiment, compile `candidate/amber003.cpp` as its own
translation unit with the private header. Reuse current M as the baseline;
the frozen reference TU is for this isolated oracle and need not be duplicated
in an application already containing M. Expose honest gated factory aliases.
Start same-image fixed-N1 comparisons with cache, math, worker-compute-off and
worker-compute-on at matched seed/palette/controls and 240/40MHz clocks. Check
whole-frame tails, update/raster phases, allocator sizes and worker stack.
Then test fixed N4 plus live batching and ordinary trace motion/controls with
dynamic native oracles. Retain serial fallback and negative cohorts. Complete
target build, guarded OTA provenance, physical output, service gaps and longer
stability qualification remain root's later integration work.
