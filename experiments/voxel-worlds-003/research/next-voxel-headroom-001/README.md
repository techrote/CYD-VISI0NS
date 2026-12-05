# Next voxel headroom: independent review

Status: **Amber003 and double-index001 host reviews PASS; closed physical
batching data independently reproduced. Double-index002 target-backend review
pending its frozen checkpoint.** This lane changes no shared firmware, opens
no port and makes no new candidate target speedup or SRAM-admission claim.
The source baseline is `6802b11316588576eb86d6a4c81a35572256b740`, tree
`141fe681bd9f6e523c5728072998ceb5fb9de5349d63db30d355851fdf41145b`.
The parent owns target installation and physical measurements.

| Candidate | Intended mechanism | Required proof |
|---|---|---|
| Amber003 sky | Exact cached row indices/sun, live palette | Init/frame/horizon/preset invalidation; identical pixels/state |
| Amber003 math | Cheaper repeated integer work | Exact rounding, fog/rim order and camera/batch semantics |
| Amber003 worker | Synchronous independent columns | Immutable job, disjoint output, joined lifetime, no counter races |
| Double indexed pipeline | Produce next snapshot while presenting immutable front | Whole-frame lease through DMA drain, explicit latency, bounded admission/fallback |

[Amber002](../../prototype-amber-kernel-002/README.md) is useful prior host work,
not physical acceptance. Its expression counts and desktop timings do not prove
ESP32 cycle savings. The new work retains native resolution, maps, route and
quality while rebasing onto the current batch-aware scene.

The older [physical DMA report](../../evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md)
measured Amber stream P50 update 20.940 ms and complete interval 54.861 ms.
Prepared stream presentation across the three scenes was 32.070–32.375 ms.
These belong to that exact older image. They are planning facts, not results
for the new baseline. A 40 MHz full RGB565 payload takes at least 30.720 ms;
indexed storage still expands to the same 153,600 transmitted bytes.

Old timed minima were 127,552 free internal bytes and an 86,004-byte largest
block. A second 76,800-byte image alone leaves 50,752 bytes in total arithmetic
and is only 9,204 bytes smaller than the old block. Neither is a post-allocation
measurement or reservation. Re-measure compatible capability heap/block before
admission; task, snapshot, palette and allocator/RTOS costs are additional.
A palette is 512 bytes. Native std::thread memory is not an ESP32 task budget.

The current arena is 101,376 bytes: height 16,384 + material 8,192 + indexed
image 76,800. Two DMA strips add 20,480 bytes. Double indexed storage with maps
totals 178,176 bytes, exceeding the existing 144 KiB arena ceiling by 30,720.
Optional extra workspace needs explicit admission/resource accounting and
synchronous fallback. CPU busy ticks include waiting and do not prove spare
capacity; compare raster-worker off/on to expose producer contention.

## Completed independent checks

| Check | Result and exact scope |
|---|---|
| [Amber003](amber-review-001.json) | 108 cases, 6,912 group-state and 2,700 full native RGB565 comparisons; irregular/synchronous/threaded/fallback executor routes; no target timing |
| [Double-index001](DOUBLE-INDEX-REVIEW-001.md) | 1,782 full native RGB565 frames / 4,320 contexts and ownership/error harness replay against actual shared Amber source; host only |
| [Fixed physical batch audit](FIXED-REVIEW-001.md) | Closed 48-cohort / 4,608-present strict replay and independent arithmetic; original captures unchanged |
| [Trace physical batch audit](trace-independent-review-001.json) | Closed 24-cohort / 2,304-present strict replay, actual step endpoints/drop/clamp accounting; original captures unchanged |

The [combined physical report](../../evidence/voxel-update-batch-physical-001/PHYSICAL-RESULTS-001.md)
binds the current 6802 image and differentiates equal-work fixed trials from
ordinary accumulator traces. All 3,456 batched timed samples meet 12 FPS;
none of 6,912 total samples reaches 28 FPS. Current timed minimum free heap is
127,496 B, largest block 86,004 B and lifetime minimum 121,884 B; these supersede
the older-image planning minima above for this image. N=1 medians do not
improve meaningfully, and the retained +189 microsecond N=1 P95 negative is
explicit. Context batching removes repeated projections without changing detail.

[Next matched target plan](NEXT-PHYSICAL-PLAN-001.md) keeps the no-extra-cache
Amber variants separate from the async ownership/admission experiment.
Earlier frozen batch001/002 and DMA reviews stay unchanged. The initial Amber
receipt records the then-current CMake hash; the later actual-source
Double-index target was appended to that CMake file without changing the
already-tested Amber source or preserved receipt.

Reuse preserves [license status](../../../../LICENSE_STATUS.md),
[component notices](../../../../THIRD_PARTY_NOTICES.md) and exact source lineage.
There is no inferred repository-wide public license and no new donor code.
Executable target snapshots must enter the firmware fingerprint inputs;
host experiment source alone is not OTA provenance.
