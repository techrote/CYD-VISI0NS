# Amber double-index producer/consumer laboratory

**Working isolated host prototype; no CYD allocation or performance result.**
It preserves native 320×240 pixels and uses the current Amber projection
arithmetic. A persistent producer prepares a free indexed cache while a
consumer rasterizes the immutable front through the real `Pipeline` and
`SerialRows`. The two RGB565 strip buffers and their SPI/DMA borrow lifetime
remain separate from both indexed caches. No application renderer or shared
source is replaced by this experiment.

## Implemented ownership model

```text
producer role                         consumer/display role
copied next controls + 1..4 contexts  frozen front image + palette + sky/camera state
          |                                      |
immutable shared height/material maps            |
          |                                      |
write back indexed cache             SerialRows -> RGB565 peer -> SPI borrow
          |                                      |
publish READY                         finish final DMA wait / release front lease
          +--------------------------> promote front/back roles
```

The host producer is one persistent `std::thread`, not an asynchronous call to
the synchronous `ComputeExecutor`. Jobs with a non-null executor pointer
reject, and no nested row worker is used. A target adaptation would pin this
producer to core 0 and let the display owner on core 1 use `SerialRows`; this
prototype does not prove ESP32 task placement, synchronization cost or speed.

One job holds at most four copied `FrameContext` values and one copied palette.
The producer alone mutates the Amber camera/simulation and rebinds its image
pointer to the free back cache. All accepted normal/cancelled contexts execute
once in order. `ProducerStrategy::Sequential` calls each original `update` and
retains all intermediate projections as a labelled baseline.
`ProducerStrategy::Batched`, the default, calls the frozen exact `updateBatch`
and retains the current optimization that skips unobserved intermediate
projections. Both strategies are tested against the same sequential oracle;
the sequential producer must not be compared with a batch-on renderer as if it
retained that optimization.

The front adapter reads its slot's indexed pixels, full palette, preset,
scene frame, horizon and captured camera/control state. It never reads the
mutable producer object. Caller-owned frame/palette storage can change as soon
as `submit` returns. A READY back image cannot overwrite the front: promotion
rejects while a presentation lease is active, including its last DMA wait.
The demonstrated overlap schedule has one prepared-display-frame latency for
controls and simulation; a group of four contexts produces one next snapshot.
Waiting/promoting before display is possible but serializes the schedule and
changes its latency. Generation/sequence metadata makes that choice explicit.

Publication copies plain metadata. It performs no full-image FNV scan.
The small context-metadata FNV is optional and defaults off; exactness tests
enable it to check that copied inputs survive caller mutation.
`frontInfo(true)`, `producerInfo(true)` and the front Scene's `stateHash()` are
explicit diagnostic operations. They are excluded from normal publication and
presentation. A busy or failed producer cannot advertise a valid state hash;
front and producer hashes describe different sequence items until promotion.

## Drain, cancellation and failure contracts

- `waitReady` waits for the one accepted job, without sending display work.
- `cancel` finishes accepted contexts and discards publication; it retains the
  old front. A later job continues from the advanced producer state.
- `drain`, `cancel`, reset and stop gate new work and wait for producer/front
  leases. Reset rebuilds maps only after both roles release them, increments
  the generation and initializes a new front. Old generations cannot publish
  into the new scene.
- Producer failure quarantines the back image, rejects submission/promotion
  and requires reset. A failed job may be incomplete; counters do not relabel
  it as completed. The previous immutable front remains inspectable.
- Boolean begin/prepare/submit/wait errors use the existing pipeline's final
  drain/end behavior. The front lease releases only after the pipeline returns.
  The caller receives failure and can retry a full front presentation.
- Blocking lifecycle calls from the active presenter or producer thread reject,
  preventing service-callback deadlock. The owner must keep the Engine, external
  storage and hooks alive until `stop` returns. Destruction from one's own
  in-flight callback is forbidden and fails closed rather than freeing a lease.

This prototype requires display Sink and service callbacks to return through
their bounded interfaces without throwing. The experiment does not
add recovery from arbitrary C++ exceptions thrown by display methods. The
producer's test hook is caught and quarantined independently. No per-frame
allocation is present in the prototype code; host tests observe zero calls to
global C++ `new`/`new[]` across the frame sequence. This is not a universal
malloc/OS/FreeRTOS allocation audit.

## Memory and feasibility boundary

| Component | Bytes | Scope |
|---|---:|---|
| Shared immutable height/material maps | 24,576 | Original Amber world |
| Front native indexed cache | 76,800 | One byte per native pixel |
| Back native indexed cache | 76,800 | Added cache |
| External image/map arena | **178,176** | Baseline 101,376 + 76,800 |
| Host Engine + implementation | 2,032 in current MSVC probe | Includes two metadata/palette/context slots and synchronization objects; not an ESP32 size |
| Existing two 16-row RGB565 strips | 20,480 | Unchanged, supplied separately |

The previously observed target free heap 127,552 B minus the extra cache is
50,752 B; the previous largest block 86,004 B exceeds 76,800 by only 9,204 B.
These are arithmetic comparisons, **not allocation proof**. They exclude
target task/stack/synchronization overhead and capability/fragmentation effects.
The current `begin` API requires one contiguous 178,176 B span; the old 86,004 B
largest block cannot admit that whole span after the baseline is resident.
An actual target trial must independently admit that full span, or a future
explicit split-span adapter must admit the existing map/front and extra back
cache separately. That split-span API is not implemented here.
The whole 178,176 B arena also exceeds the application's existing 144 KiB scene
limit. A later gated target lab could admit the extra cache separately; this
experiment does not raise foundation budgets or silently replace its allocator.
Short storage is rejected before any worker is created. The frozen sequential
Amber factory remains available as the independent fallback/oracle.

## Reproduction and evidence

```powershell
python experiments/voxel-worlds-003/prototype-voxel-double-index-001/run_host.py --output experiments/voxel-worlds-003/prototype-voxel-double-index-001/evidence/host-NEW
```

The runner uses an installed CMake or the existing cached absolute path and
builds only this folder. Alternatively configure its `CMakeLists.txt` directly,
build Release and run `double_index_test`. All required Amber, display, sine,
palette and public-header inputs are frozen locally. The source baseline and
allowed factory/hook transformations are pinned in `source-provenance.json`.
No COM port, PlatformIO environment, shared build directory or firmware file
is used or changed.

[host-002.log](evidence/host-002.log) retains the initial sequential-only
891-frame/2,160-context checkpoint. The final
[host-004 result](evidence/host-004/results.json) and
[commands/output](evidence/host-004/commands.jsonl) record **1,782 full frame
comparisons / 4,320 supplied contexts**, including both producer strategies
against the same sequential oracle.
Both strategies cover three presets, three seeds,
eight palettes, groups 1..4, route/eye endpoints and horizon auto/32/144/80.
Caller inputs are poisoned immediately after submission, paused presentation
is repeated, map bytes and strip/arena guards are checked, and C++ allocations
are counted. Explicit barriers prove producer/front lifetime overlap and a
last-strip DMA borrow blocking scene reset/promotion. Tests cover cancellation,
error quarantine/recovery, stop before storage release, forbidden executor and
controls, scanline/4/8/16 strips, preparation off/on and all boolean I/O failure
stages. Earlier host/build receipts are retained.

This establishes a working bounded concurrent mechanism and exact displayed
snapshots under its host tests. It does not establish panel/optical cadence,
ESP32 SRAM admission, sustained stability, touch latency, power or FPS gains.
The ideal overlap budget uses the larger of **single-core producer time** and
**SerialRows plus SPI presentation time**, then adds synchronization/contention
cost. Existing dual-core projection measurements cannot substitute for that
single-core producer budget. Splitting roles can make projection itself slower
even when total work overlaps; the complete frame comparison must decide
whether the extra cache is worthwhile.
Next target work should first prove internal-8-bit cache/stack allocation and
FreeRTOS ownership, then compare sequential versus split roles on the same
image with identical displayed snapshots and explicit control latency.
