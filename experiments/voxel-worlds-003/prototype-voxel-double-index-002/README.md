# Amber double-index 002: split storage and classic ESP32 backend

**Implemented and host-tested; compiled against the actual classic-LX6 SDK.
Not installed, fully linked or physically qualified.** The frozen 001 specimen
and its receipts are preserved. This folder supplies the missing split-storage
and FreeRTOS pieces without changing shared firmware, CMake or PlatformIO.

## Changes from 001

- `beginSplit` admits a 101,376 B map/front span and a separate 76,800 B back
  indexed cache. The contiguous 178,176 B `begin` remains a compatibility path.
- One persistent FreeRTOS producer is pinned to core 0. Presentation is bound
  to the task that starts the engine on core 1; it uses `SerialRows` and one SPI
  owner. Host tests deliberately permit presentation-role transfer for barriers.
- A small platform boundary supplies mutex, condition and worker operations.
  The host uses native C++ threads. The ESP32 path uses static mutex/binary
  semaphore storage and one RTOS-owned task/stack, with no pthread dependency.
- Final-only batched projection remains the default. The sequential strategy
  is retained as an explicit baseline. All accepted normal/cancelled contexts
  execute in order; no asynchronous `ComputeExecutor` borrowing or nested worker
  is allowed. State/image hashes remain explicit, untimed diagnostics; context
  audit hashing defaults off.

The existing indexed-cache/render snapshot mechanism is retained: producer
writes only the free back image; front pixels, full palette, frame, horizon,
seed/preset and camera/control state remain immutable. Promotion waits for the
actual pipeline's final RGB565 DMA drain. The overlap schedule displays the
previous snapshot while preparing the next, giving one prepared-frame control
latency. A group of four simulation steps still produces one next snapshot.

## Admission and startup contract

```cpp
Engine engine;
bool ready = engine.beginSplit(
    {existing_map_and_front, 101376},
    {separately_allocated_back, 76800},
    seed, preset, palette); // default: batched projection, audit hashes off
```

Both complete declared spans must be non-null, large enough, disjoint and free
of address/length overflow. On ESP32 their endpoints must be internal and byte
accessible. This is a capability/range check, not proof that the pointers name
live allocations of the declared capacities. The caller owns both spans,
keeps them separate from RGB565 strips, and grants exclusive scene ownership
before entry. All APIs run in task context, never an ISR.

The control object is allocated with explicit `alignof(Impl)` and internal,
8-bit heap capabilities. Synchronization and the producer task are admitted
first; the worker parks before `world()` rebakes map/front bytes. Invalid span,
control allocation, constructor or task-start failure therefore does not publish
an engine or mutate caller spans. Host fault-injection checks the old bytes and
C++ heap cleanup. If the subsequent world bake itself fails, the parked task is
stopped and joined, but bytes may have changed: reinitialize the synchronous
fallback rather than resuming its old state. No old scene may still read them.

A separate back cache resolves 001's contiguous-span requirement; it does not
prove the CYD can allocate the new cache and task resources. No foundation
144 KiB scene limit or allocator is changed. Root owns any later gated adapter.

## Wake-up and shutdown ownership

The FreeRTOS condition has four fixed waiter slots. Registration, stale-token
drain and notifications use the same actor data mutex. Waiting releases that
mutex before taking its slot's semaphore, then reacquires it and rechecks the
predicate. Notification before the blocking take is retained. Spurious wakes
cannot bypass the predicate. A fifth waiter returns failure without corrupting
or unlocking the four existing slots.

Condition failure permanently quarantines the actor: failed/stopping state,
no new work/publication, accepted jobs and presentation leases drained before
storage can retire. Reset cannot relabel this failure as recovery. Ordinary
producer-hook failure is separately recoverable by a normal drained reset.
Lifecycle calls made from their own active producer/presenter reject to avoid
callback deadlock. Service callbacks enqueue controls; apply blocking lifecycle
changes outside presentation. The owner must await all other public callers
before destroying the engine or storage.

One tick is yielded after each producer job so the core-0 idle path has a
service opportunity. This is real future scheduling cost, not excluded timing
work. The probed SDK tick rate is 1,000 Hz; actual cadence, watchdog behavior
and contention remain untested on hardware.

The task uses `xTaskCreatePinnedToCore` with an 8,192-byte stack request and
priority 1. ESP-IDF specifies stack arguments in bytes and supports the explicit
core affinity used here. [ESP-IDF 4.4.7 task API](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-reference/system/freertos.html).

The trampoline copies its callback/context/completion addresses before calling
into the engine. After the callback and every owner-referencing guard have
returned, it records its own stack high-water observation and release-stores
completion as its **final owner-memory access**, then self-deletes. Join uses an
acquire load and yields; it never queries a possibly deleted task handle.
Owner-data quiescence is distinct from later RTOS stack/TCB reclamation. The
RTOS owns that memory, so delayed cleanup cannot refer to an embedded stack or
TCB in freed engine storage. ESP-IDF documents cross-core/deferred deletion and
recommends known-state/self deletion. [ESP-IDF SMP deletion guidance](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-guides/freertos-smp.html#deletion).

The retained [LX6 disassembly](evidence/target-004/disassembly.txt) checks this
specific code-generation boundary: the trampoline stores HWM first, then uses
`memw` and its completion-byte store at section offset `0x2b`; subsequent code
calls `vTaskDelete(nullptr)` without another owner-memory access. This is a
compiled-path check, not evidence that the task has run on the board.

## Evidence and exact target sizes

[Host checkpoint 004](evidence/host-004/results.json) and its
[commands/output](evidence/host-004/commands.jsonl) pass **3,564 full native RGB565
comparisons / 8,640 contexts**: split and contiguous storage, sequential and
batched producers, three presets/seeds, eight palettes, groups 1..4, varied
route/eye/horizon controls and poisoned caller inputs. Both layouts repeat the
real overlap, last-DMA ownership, cancellation, reset, stop and boolean-I/O
failure suite. Eight invalid span cases reject before allocation. Constructor,
control allocation and task-start failures leak no observed C++ allocation;
reset sync-failure injection preserves quarantine and the previous generation.
No per-frame C++ `new`/`new[]` calls are observed in the frame sequence.

The same FreeRTOS adapter source also runs against an explicitly fake host
kernel API. Tests cover notify-before-take, stale/spurious wakes, 100 waiter
reuses, exhaustion, task failure/start-before-handle publication and destruction
of owner memory before separate mock task cleanup. A stack high-water sentinel
is test data, **not a measurement**. This model is not actual FreeRTOS execution,
CPU affinity, cache contention, watchdog or timing evidence.

[Target checkpoint 004](evidence/target-004/results.json) compiles with the real
ESP32 SDK and Xtensa GCC 8.4.0. It retains actual engine/worker/condition/mutex
methods and task, queue and internal-allocation calls. The result is ELF
`ET_REL`, entry point zero, unresolved RTOS imports: no main/setup/Arduino loop,
bootloader, partition table, app manifest, firmware image or uploader. The
probe rejects the fake SDK. All local specimen inputs, compiler depfile headers,
package metadata and artifacts are hashed. These sizes come from real target
`sizeof` constants, not host guesses:

| Resource | Classic ESP32 bytes / value |
|---|---:|
| Public Engine object | 4 B |
| Internal control object, including both slots/synchronization | 2,272 B, alignment 8 |
| One indexed snapshot/job slot | 720 B, alignment 8 |
| One FrameContext / four copied contexts | 28 B / 112 B, alignment 4 |
| One palette | 512 B |
| One static mutex / four-slot condition / worker object | 88 B / 368 B / 20 B |
| Existing map/front span / separate back cache | 101,376 B / 76,800 B |
| Requested RTOS-owned producer stack | 8,192 B |
| StaticTask_t API control-storage size | 344 B; excludes allocator overhead |
| Waiter capacity / producer core / display-owner core | 4 / 0 / 1 |

The old 127,552 B free heap minus back cache, control object, requested stack
and nominal TCB storage is **39,944 B**. This arithmetic excludes allocator
headers/alignment, fragmentation, other services and any deferred task cleanup.
The earlier 86,004 B largest block exceeds the back request by only 9,204 B;
allocation order can change that margin. No successful target allocation,
stack watermark, complete firmware increment, bandwidth, latency or FPS is
claimed. The public Engine object, existing spans/strips and any retired
baseline worker must also be accounted for in a real integrated budget.

The probe object sizes in `sizes.txt` describe a relocatable retention specimen,
not an application flash/RAM delta. Earlier checkpoints remain preserved:
`target-001` records the missing SDK platform-include path; `target-002/003` are
superseded resource/provenance checkpoints. Host 001/002 precede the final
boundary/quarantine coverage. Prototype 001 remains independently reproducible.

## Reproduction and next gate

```powershell
$lab = "experiments/voxel-worlds-003/prototype-voxel-double-index-002"
python "$lab/run_host.py" --output "$lab/evidence/host-NEW"
python "$lab/build_target.py" --output "$lab/evidence/target-NEW"
```

Output folders must be fresh. The host runner uses only this folder's CMake
build; the target driver directly invokes the installed classic ESP32 compiler,
produces relocatable objects/descriptors and never runs PlatformIO or accesses
a port. `source-provenance.json` binds the frozen 001 baseline and original
6802b11 Amber inputs; final receipts bind the 002 implementation and dependencies.

A later owner-approved resident lab must first exercise capability-specific
allocations, task creation/failure/idle cleanup and real stack watermarks, then
full image self-test/source/VALID gates. Timing must distinguish displayed
snapshot from producer frame, retain one-frame control latency, keep audit
hashes off, and compare single-core production against full SerialRows+SPI
presentation. Target scheduling, DMA/CPU contention, smoothness and stability
remain pending. This is a reusable experiment, not an imposed application
architecture or a claimed speed improvement.
