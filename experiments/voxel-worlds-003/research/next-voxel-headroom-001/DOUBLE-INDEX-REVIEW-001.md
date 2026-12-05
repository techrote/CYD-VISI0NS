# Double indexed Amber: independent host ownership review

**PASS within the isolated host contract; no target allocation or speed claim.**
The frozen host004 input receipt matches all 20 named files. The independent
build reuses the published lifetime/error harness while replacing its frozen
reference with the actual integrated `src/population/stormglass_lmn_m.cpp`.
Both Sequential and Batched producer strategies pass **1,782 full RGB565 frames
and 4,320 contexts** across three presets/seeds, caller input poisoning, live
controls/horizon/palettes, and immutable-map/strip/arena guards. This is a second
actual-source oracle run, not an independently invented concurrency harness.

No blocker was found in front/back ownership under its explicit contracts:
the producer owns back data, front readers use copied metadata/palette only,
and publication/promotion are locked. The presentation lease survives the
real Pipeline's final DMA wait/end, including each boolean failure stage.
Reset/cancel/stop gate submissions, wait accepted producer work and active
front readers, and reject reentrant blocking lifecycle calls from owner
callbacks. Cancelled accepted contexts execute once but are not published.
The documented nonthrowing Sink/service requirement and caller-owned Engine,
span/hook lifetime remain essential; this is not a proof for concurrent
object destruction or arbitrary C++ display exceptions.

There is no eager image/state digest in prepare/publication/presentation.
Full hashes are on-demand under the appropriate lock, and context metadata
hashing defaults off. The Batched default preserves exact updateBatch gains;
Sequential is a labelled control that repeats intermediate projections.
Host lifetime overlap counters do not measure CPU utilization or speed.

The 178,176-byte contiguous API and 2,032-byte host object are explicit.
Neither the old 86,004-byte free block nor native object size proves target
admission. The current scene arena ceiling remains 144 KiB. Before hardware,
require explicit split/gated span allocation with capability/overlap checks,
a classic ESP32 worker backend and task teardown proof, truthful worker roles,
and matched unique-frame cadence/service-gap/memory measurements. Pinning the
producer to core 0 also changes contention with the current raster worker;
existing compute/raster tick percentages cannot predict the result.

Evidence: [source/hash receipt](double-index-review-001.json),
[compile log](double-index-build-001.log), [execution](double-index-execution-002.log),
[actual-source reference wrapper](double_index_root_reference.cpp),
[CMake target](CMakeLists.txt) and
[frozen original host result](../../prototype-voxel-double-index-001/evidence/host-004/results.json).

Reproduce from repository root with CMake 3.20+ and MSVC/GCC C++17:

```powershell
$review = "experiments/voxel-worlds-003/research/next-voxel-headroom-001"
cmake -S $review -B "$review/build-double-NEW"
cmake --build "$review/build-double-NEW" --config Release --target double_index_actual_root
& "$review/build-double-NEW/Release/double_index_actual_root.exe"
```

Builds use current source; compare the recorded 41 input hashes before treating
a new replay as the same checkpoint. No shared source, port or PIO environment
was changed. The frozen prototype and its original receipts remain untouched.
