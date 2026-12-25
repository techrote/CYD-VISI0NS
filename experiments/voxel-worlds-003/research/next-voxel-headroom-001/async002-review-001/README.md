# Double-index 002 checkpoint 004: independent review

**PASS as an isolated implementation/probe, with physical integration gates.**
No shared source or port changed. This replay substitutes the actual Amber
implementation from immutable Git source `6802b11` for the specimen's frozen
oracle factory. Both contiguous/split storage and Sequential/Batched strategies
pass **3,564 full native RGB565 comparisons and 8,640 contexts**.

The same FreeRTOS adapter's host-kernel model passes notify-before-take,
stale/spurious wakes, 100 reuses, fifth-waiter rejection, startup failure/early
completion and owner retirement before mock idle cleanup. This reuses the
published concurrency harness; it is a second immutable-source oracle run,
not a new concurrency harness or actual FreeRTOS execution.

The 31 host inputs, 32 local target inputs, 77 compiler dependencies and
13 target artifacts match their frozen receipts; all 23 specimen-001 files
remain unchanged. The SDK object is ELF ET_REL with entry zero, not firmware.
Actual aligned internal 8-bit allocation, RTOS calls and named methods survive
compilation. Target costs are control 2,272 B aligned to 8, back cache 76,800 B,
stack request 8,192 B and StaticTask_t API size 344 B. Their nominal 87,608 B sum
excludes allocator overhead, fragmentation and deferred cleanup. It proves no
heap admission; StaticTask_t is not a measured dynamic allocation charge.

No host ownership blocker remains under the documented lifetime/nonthrowing
callback contracts. Producer writes back only; front metadata/palette are
copied. The front lease extends through final DMA wait/end, including boolean
errors. No asynchronous ComputeExecutor is borrowed or nested. Batching stays
default and diagnostic hashes stay outside the normal hot path.

Two findings are fixed/tested: synchronization-failure reset preserves permanent
quarantine, and control/task startup precedes caller-span rebaking. Late world-
bake failure still requires fallback reinitialization. Ordinary producer-hook
failure retains its separate drained-reset recovery path.

Notification registration/wakeup uses the same data mutex. Quiesce blocks new
work until accepted contexts and front leases finish. Callback guards return
before the completion release-store; join acquire-loads it. The
[Xtensa disassembly](final-owner-access.txt) ends owner access with the store at
address `0x2b`; later instructions call self-delete and the defensive delay loop.
RTOS stack/TCB idle reclamation remains separate from owner-memory retirement.

Before a resident lab, require exclusive primary-span handoff; real capability
allocations/failures/fragmentation and stack/idle-cleanup cycles; core/priority/
watchdog/contention checks; stop/drain before OTA or workspace release; complete
image/self-test/VALID provenance; unique snapshot versus repeated-front timing;
and motion/control-latency/endurance review. The current API uses SerialRows;
a competing raster-worker arrangement needs its own variant. No FPS gain is
claimed. Existing mission update authorization remains with the root operator.

Evidence: [hash receipt](review.json), [build](build.log), [2/2 tests](tests.log),
[host 004](../../../prototype-voxel-double-index-002/evidence/host-004/results.json),
[SDK 004](../../../prototype-voxel-double-index-002/evidence/target-004/results.json)
and [contract](../../../prototype-voxel-double-index-002/README.md).
The ignored reference/build folders are disposable. Recreate the reference
from Git `6802b11` include files and Amber/display/palette/sine sources, then
configure this [CMake project](CMakeLists.txt), build Release and run CTest.


Reproduce in a fresh checkout with Python 3.10+ and CMake 3.20+:

```powershell
$review = "experiments/voxel-worlds-003/research/next-voxel-headroom-001/async002-review-001"
python "$review/prepare_reference.py"
cmake -S $review -B "$review/build-REPRO"
cmake --build "$review/build-REPRO" --config Release --parallel 2
ctest --test-dir "$review/build-REPRO" -C Release --output-on-failure
```

The [preparation helper](prepare_reference.py) verifies every reference byte
against the frozen receipt and refuses an existing output directory.
[Temporary extraction/overwrite rejection](prepare-validation.json) passed.
It requires Git history containing the recorded source and opens no network.
