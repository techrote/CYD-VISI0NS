# Display pipelines and computational architecture

## Recommended starting configuration

Use **eight-row, native RGB565 ping-pong strips with sequential scene generation** for the first owner evaluation. It balances a small working set with 30 submissions per fullscreen frame and permits generation of the next strip while the preceding strip transfers. The optional core-0 row worker remains an experiment until matched board measurements establish its benefit for each specimen. **Physical CYD execution of this implementation is NOT-RUN.**

This is a provisional engineering choice, not a claim that eight rows are fastest. Four- and sixteen-row alternatives, a blocking single-row reference, exact dirty tiles, and caller-specified damage rendering are implemented and retained. No full framebuffer is mandatory.

## Implemented alternatives

| Path | Minimum pixel storage | Fullscreen submissions | Work saved | Practical limitation |
|---|---:|---:|---|---|
| Blocking scanline reference | 640 B | 240 | Minimal memory | Generation and transfer are sequential |
| Two four-row strips | 5,120 B | 60 | Generation overlaps previous transfer | More address-window submissions |
| Two eight-row strips | 10,240 B | 30 | Same overlap, moderate batching | Initial and final strip latency |
| Two sixteen-row strips | 20,480 B | 15 | Fewer submissions | Larger reservation and larger service interval |
| Exact 16×16 dirty tiles | 154,624 B | 0–300 | Skips unchanged transmitted tiles | Full image generation and 153,600 B comparison cache |
| Explicit damage, eight-row chunks | 10,240 B | Workload dependent | Skips both generation and transfer outside damage | Caller must supply every changed old/new region |

Storage includes the pixel buffers used by that path, not scene memory, the application, OS, stack, driver metadata, or a native display window. A shell that reserves sixteen-row buffers once and switches to eight-row operation still reserves **20,480 B**; it must not report the 10,240 B logical requirement as its actual allocation. `Pipeline::scratchBytes()` reports the supplied capacity and `cacheBytes()` reports the optional exact cache.

All fullscreen paths send 76,800 RGB565 pixels, **153,600 pixel bytes**. Strip batching does not reduce those bytes. A sparse path reduces bytes only when it actually omits pixels. No lossy tile hash is used to decide whether a tile can be skipped.

The additional [`TileDamage`](../include/visions/display/damage.h) helper supplies source-owned conservative damage with **40 bytes of persistent mask storage**. It marks 16×16 tiles from changed old/new geometry bounds, merges matching horizontal runs vertically, and writes rectangles into caller-supplied scratch. If that scratch cannot hold all rectangles, it safely falls back to one bounding rectangle. It never requires an old RGB565 image. A caller clears the mask only after successful presentation. The qualification suite covers checkerboard worst-case fragmentation (150 rectangles), bounded fallback, offscreen/extreme coordinates and a sparse repaint matching a full reference. This helper is available to scenes and shells that can account for their changes; it is not an automatic change detector for arbitrary procedural fields.

`LovyanStreamSink` is a second implemented target submission architecture. It sets the full display address window once per frame and then submits contiguous full-width bands using `writePixelsDMA`, preserving the same two-buffer ownership rules. It rejects gaps, reordered bands and partial-width rectangles. This can remove repeated address-window commands; it does not remove any pixel bytes. The normal `LovyanSink` remains the default and supports arbitrary rectangle windows. The streaming alternative is available for an explicit physical comparison, not selected as a measured winner.

## Ownership and synchronization

The implementation is in [`pipeline.h`](../include/visions/display/pipeline.h), [`pipeline.cpp`](../src/display/pipeline.cpp), [`esp32.h`](../include/visions/display/esp32.h), [`esp32.cpp`](../src/display/esp32.cpp), and the native worker equivalents.

A frame follows these rules:

1. The application completes simulation and freezes scene state, parameters and palette.
2. Generation writes only the free strip. A row executor returns only after all writers have completed.
3. An optional compositor overlays UI into that completed strip.
4. The previous submission drains before the next one is accepted. The newly accepted strip is owned by the sink until its next `wait()` returns.
5. The final submission drains before `present()` returns. Scene destruction, palette changes, reset, pause actions and pipeline reconfiguration occur only after that return.

The SPI sink may destructively byte-swap a completed strip. It submits typed `lgfx::swap565_t` data so LovyanGFX's matching-format path can use the admitted DMA allocation directly. The scene contract remains host-endian RGB565. Cache copies happen before submission, so dirty comparisons never confuse wire order with scene order.

The target validates four-byte alignment and DMA capability before taking a buffer. Allocate it using `MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA`. Buffer capacities are even in pixels, preserving a complete padded word for small SPI writes. The sink rejects inappropriate storage instead of silently claiming an asynchronous path for an unsuitable pointer.

`Esp32Rows` creates one persistent FreeRTOS task, normally on core 0, and one completion semaphore. Each block is split into disjoint upper and lower row ranges. The caller renders the first range and the worker the second. An atomic publication and completion protocol covers the job's immutable inputs, output pixels and timing; the semaphore provides blocking wakeup. There is one outstanding job and no retained scene reference after `render()` returns. Display calls remain on the application task. Worker creation failure leaves a serial fallback. `end()` acknowledges task shutdown before releasing task/semaphore storage.

`NativeRows` uses one persistent thread and the same synchronous disjoint-range contract. It does not create a thread per strip or per frame. Native thread scheduling costs are not estimates of FreeRTOS scheduling costs.

Both workers also implement [`ComputeExecutor`](../include/visions/compute.h). `forRows(rows, callback, context)` reuses the existing worker for an independent simulation kernel before rendering begins. A ready worker handles `[ceil(rows/2), rows)` while the caller handles `[0, ceil(rows/2))`; the call joins before returning and releases its context pointer. Zero rows or a null callback produce no work. An unavailable worker, or a one-row request, runs the complete nonempty range on the caller. The split arithmetic is tested through `UINT_MAX` without overflow. This adds no second worker task or worker stack; callbacks must read immutable source data and write disjoint output rows, and must not allocate, throw or recursively enter the executor.

MORPHOGEN shares its chemical stencil rows and joins before each buffer swap. RETICULUM shares diffusion rows, then preserves sequential particle ordering. Simulation work and raster work are separate synchronous calls on the same worker. The independent `compute 0|1` experiment keeps simulation sharing disabled at startup; render sharing remains separately selectable. Neither native throughput nor source-level synchronization tests establish physical CYD performance or stack headroom.

Once either target worker option successfully admits the persistent task, turning both options off leaves that task and its 4,096-byte stack resident until shutdown. This avoids repeated worker allocation and preserves the other option's independent lifecycle. A cold serial boot and a serial run after worker admission can therefore have different free-heap baselines; compare their actual resource receipts rather than assuming that `parallel 0` and `compute 0` reclaim the task.

The optional service hook runs between blocks. It can poll and enqueue input or yield; it cannot apply parameter changes, modify the scene/palette, issue LCD commands, or enter a second frame. This keeps touchscreen acquisition serviced without changing a frame midway through transmission. Actual action application remains a frame-boundary operation.

## Timing semantics

`FrameStats` keeps the following separately:

| Field | Meaning |
|---|---|
| `raster_us` | Wall duration of all row-executor calls, including synchronization |
| `main_render_us`, `worker_render_us` | Each participant's observed render duration; these may overlap |
| `worker_join_us` | Time the caller waits for the worker after its own rows finish |
| `compose_us` | UI/compositor work on generated pixels |
| `compare_us` | Exact dirty-cache comparison and update |
| `submit_us` | Submission call, including target byte swapping |
| `wait_us` | Explicit transfer-wait calls, excluding time already hidden behind rendering |
| `transfer_ownership_us` | Sum of submit-entry through observed buffer-release intervals; overlaps rendering |
| `completion_observed_us` | Last observed transfer completion, relative to the start of this frame |
| `present_us` | Whole pipeline call through final drain and end |
| `service_us`, `max_service_gap_us` | Hook cost and maximum start-to-start hook interval inside the frame, including the preceding hook's own cost |
| Pixel/submission counters | Actual generated/transmitted pixels, accepted submissions and skipped tiles |

`transfer_ownership_us` is an **observed ownership window**, not an interrupt timestamp of the last SPI bit. A transfer may finish during generation before the subsequent wait observes it. LovyanGFX exposes completion here but not a transfer-error result. `present_us` is CPU/driver presentation completion, not LCD scanout or contact-to-photon latency. Do not add overlapping columns to infer a frame budget. Simulation timing, inter-frame scheduling, whole-CPU occupancy and actual input-to-visible latency belong to the application/physical evaluator.

## Native qualification and comparative evidence

[`test_pipeline.cpp`](../tests/display/test_pipeline.cpp) verifies exact pixels across serial and parallel 1/4/7/8/16/32-row paths, non-divisible final strips, a true single-buffer row reference, delayed consumption at DMA completion, destructive sink byte swapping, guard words, exact dirty tiles, clipping including extreme signed coordinates, failure cleanup, recovery and in-frame reconfiguration rejection.

[`test_allocations.cpp`](../tests/display/test_allocations.cpp) injects failure into native worker-state and thread-state creation, verifies fallback/recovery, and checks **zero C++ heap allocations across 200 alternating computation/raster cycles** after initialization. Each cycle includes zero/one/odd/large-range computation calls followed by a complete parallel frame. This claim covers project C++ allocation paths; it does not claim that an OS or third-party driver never allocates.

The display suite passed GCC warning-clean native compilation, AddressSanitizer/UndefinedBehaviorSanitizer with leak detection disabled, and ThreadSanitizer. LeakSanitizer could not run under this local executor's ptrace environment; its failure is not a leak finding and is retained as an execution limitation. CI may run ordinary leak checking on its own supported host.

The [shared-worker receipt](../tests/display/evidence/compute-shared-worker.json) additionally records exact-once row coverage, unchanged source arrays, output guards, synchronous completion, caller/worker ownership, render/compute alternation and teardown/restart under optimized, ASan/UBSan and TSan builds. The same range fixtures execute against both `NativeRows` and the actual `Esp32Rows` source with narrow FreeRTOS doubles. A classic Xtensa translation-unit build also passed; its stack-usage report covers individual compiled functions, not complete callback call chains or physical high-water marks.

The independent [actual-scene integration test](../tests/display/test_scenes.cpp) additionally covers all 18 specimens and 54 presets, including FLUID, overlays and unusual partial-block dimensions. Optimized, ASan/UBSan/float-cast-overflow and ThreadSanitizer runs each passed 1,188 exact full-mode frame comparisons, 1,296 state/arena purity checks and 54 failed-submission/reinitialization recoveries. The same runs add 639 exact source-owned damage presentations for KALEIDO, ATTRACTOR and ORGANISM, plus 550 exact presentations through the application's `PresentationDamage` policy: **2,377 exact frames per run in total**. Damage tests include palette/UI/lifecycle invalidation, paused unchanged frames and partially transferred failures whose attempted bounds must not be forgotten. [The refreshed scoped receipt](../tests/display/evidence/actual-scenes.json) pins source snapshots and detailed counts; earlier 17-scene runs belong to their previous snapshots, and future source edits require the relevant integration gate to run again.

The [actual firmware harness](../tests/firmware/README.md) now executes the unchanged target orchestration against narrow native hardware doubles. Its normal run verifies 629 JSON protocol records, matched pipeline/compute witnesses, telemetry pressure, failure diagnostics and numerical-model restoration. A separate [target stack audit](DISPLAY-REVIEW.md#target-stack-audit-and-timing-array-relocation) identified and removed 1,600 bytes from the kernel-lab compiler frame by using already reserved Arena storage; no task stack or target arena reservation increased. These source-level results supplement the target build and retain physical CYD qualification as NOT-RUN.

The [target-adapter source test](../tests/display/test_esp32_adapter.cpp) executes `esp32.cpp` itself with native RTOS/LCD doubles. It passed byte-order and rejected-buffer checks, task/semaphore allocation-failure recovery, 40 worker lifecycles and 60 exact frames across both submission architectures under optimized, address/undefined and thread sanitizer builds. This strengthens source-level ownership qualification while leaving actual hardware and FreeRTOS implementation behaviour unmeasured; see [the audit and reproduction command](DISPLAY-REVIEW.md).

[`bench_pipeline.cpp`](../tests/display/bench_pipeline.cpp) compares a changing procedural wave field, static geometry and moving geometry using the same exact pixels. The [host CSV](../tests/display/evidence/host-benchmark.csv) records 31 cases, three warmup frames and 60 measured frames per case. Every measured frame is compared with a separately generated full image: **1,860/1,860 exact frames** in this snapshot. [The manifest](../tests/display/evidence/manifest.json) pins compiler, flags, source hashes and artifact hashes.

Selected findings from this host-memory-sink cohort:

| Workload/path | Median present | Generated pixels / 60 frames | Transmitted pixels / 60 frames |
|---|---:|---:|---:|
| Wave field, serial eight-row strips | 1,214 µs | 4,608,000 | 4,608,000 |
| Wave field, two-thread eight-row strips | 1,748 µs | 4,608,000 | 4,608,000 |
| Static geometry, exact dirty tiles | 228 µs | 4,608,000 | 0 |
| Moving box, serial eight-row strips | 200 µs | 4,608,000 | 4,608,000 |
| Moving box, exact dirty tiles | 256 µs | 4,608,000 | 122,880 |
| Moving box, explicit damage | 4 µs | 60,000 | 60,000 |

The two-thread implementation is **slower in this host cohort**. In particular, dispatching a worker per tiny tile is a poor default. Exact dirty tiles save wire pixels for sparse changes but still spend compute rendering everything and require a large cache. Explicit damage is substantially better for a scene that can account exactly for its changes. None of these host durations is a claimed ESP32 time or a display FPS result. The static empty-damage median is below the one-microsecond clock resolution; the CSV's zero means no resolved elapsed microsecond, not literally zero execution cost.

The separate [scheduling-model CSV](../tests/display/evidence/scheduling-model.csv) is explicitly **assumed**, using ideal 40 MHz pixel transport, a chosen 12 µs per window and chosen rendering costs. It demonstrates initial/final-strip latency and overlap accounting. For example, at an assumed 400 ns generated pixel, the blocking row reference takes 64,320 modeled µs and the eight-row path 32,104 modeled µs. These values are not board observations or promises. The historical donor's measured 32.28 ms transfer remains a separate cohort.

Reproduce the independent suite with:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pthread -Iinclude \
  src/display/pipeline.cpp src/display/native_rows.cpp src/display/damage.cpp tests/display/test_pipeline.cpp \
  -o display-tests
./display-tests
g++ -std=c++17 -O2 -fno-fast-math -ffp-contract=off -pthread -Iinclude \
  src/display/pipeline.cpp src/display/native_rows.cpp tests/display/bench_pipeline.cpp \
  -o display-bench
./display-bench --frames 60
./display-bench --model
```

### Interleaved actual-scene comparison

[`bench_scenes.cpp`](../tests/display/bench_scenes.cpp) adds a matched comparison using the actual portfolio. The [raw samples](../tests/display/evidence/actual-scene-benchmark.csv) and [pinned-source receipt with summaries](../tests/display/evidence/actual-scene-benchmark.json) cover **16 scenes, 48 presets, seven pipeline choices and 11,760 exact measured presentations**. Each case has seven warmup samples and 35 measured samples. A sample advances the simulation once, then every path renders the same immutable state. The first path rotates through all seven positions, balancing ordering over the measured window. Reference rendering, comparison and CSV output occur outside measured presentation.

That retained cohort predates RETICULUM and later specimen refinements. The CI gallery job reruns the same executable against the current complete scene registry; keep its source revision distinct from this earlier checked-in snapshot.

Selected preset-zero median presentation durations in this **native memory-sink cohort**:

| Scene | Serial, 8 rows | Two host threads, 8 rows | Two host threads, 16 rows |
|---|---:|---:|---:|
| PLASMA | 1,001 µs | 1,123 µs | 836 µs |
| SPECTRAL | 1,616 µs | 1,389 µs | 1,147 µs |
| FRACTAL | 1,668 µs | 1,507 µs | 1,222 µs |
| GATE | 1,761 µs | 1,678 µs | 1,415 µs |
| MORPHOGEN | 1,995 µs | 1,603 µs | 1,375 µs |
| FEEDBACK | 328 µs | 904 µs | 529 µs |
| VOXEL | 206 µs | 632 µs | 379 µs |

The heavier field reconstruction and iterative workloads recover time from parallel generation on this host. The lightweight feedback and precomputed heightfield spans spend more time on worker synchronization than they recover. Increasing the band from eight to sixteen rows reduces dispatch frequency, with a doubled strip reservation. These findings justify keeping granularity and core mode independently selectable and qualifying their benefit per workload. This is a single shared-host cohort; it establishes neither FreeRTOS scheduling costs nor a target speedup. The complete receipt retains p95 and observed maximum durations as well as medians.

Build this additional executable from `tests/display/bench_scenes.cpp` linked with `visions_core`, then run `display_scene_benchmark --frames 35 --warmup 7`. Optional `--scene gate` limits the comparison to one scene's three presets. The raw CSV labels every observation `host-scene-memory-sink` and carries its simulation step, deterministic seed, pixel hash, memory accounting and exactness result.

### Sharing simulation rows with the existing worker

[`bench_compute.cpp`](../tests/display/bench_compute.cpp) compares serial updates with the same update distributed through `NativeRows`. It maintains two independent Apps at identical seeds, presets and parameter values, alternates which update runs first, and directly compares their used arena bytes and all 76,800 rendered pixels after each step. Rendering, comparisons, hashes and CSV output occur outside update timing. The [raw cohort](../tests/display/evidence/compute-benchmark.csv) and [source-pinned receipt](../tests/display/evidence/compute-benchmark.json) cover MORPHOGEN and RETICULUM, all three presets and parameter values 0, 0.5 and 1: **36 execution cases, 4,572 measured records and 2,286 exact measured frame pairs**, plus 576 exact warmup pairs.

At default parameter values, the retained host medians are:

| Scene / preset | Serial update | Shared-worker update |
|---|---:|---:|
| MORPHOGEN / 0 | 477.5 µs | 580.0 µs |
| MORPHOGEN / 1 | 480.3 µs | 394.6 µs |
| MORPHOGEN / 2 | 480.7 µs | 407.7 µs |
| RETICULUM / 0 | 127.9 µs | 177.5 µs |
| RETICULUM / 1 | 119.7 µs | 166.7 µs |
| RETICULUM / 2 | 158.8 µs | 190.8 µs |

This shared host shows both gains and regressions for MORPHOGEN; RETICULUM regresses in all nine parameter/preset cases. Four stencil barriers per MORPHOGEN update and RETICULUM's remaining sequential particle work limit the useful parallel portion. Scheduler contention is uncontrolled, and these results cannot predict FreeRTOS handoff costs or classic ESP32 throughput. Retain `compute 0` as the target default and compare matched physical update timings, tail observations, task occupancy and stack high-water marks before selecting any workload-specific default.

Build `tests/display/bench_compute.cpp` against `visions_core`, then run `display_compute_benchmark --frames 127 --warmup 32`. It selects scenes advertising parallel-update support by default; `--scene ID` can include an unsupported scene as a control. Every CSV observation is labeled `host-shared-worker-update` and records whether the scene actually advertises that capability.

The current executable also records the numerical `model` and exercises **both FLUID models**. `--scene fluid` includes MacCormack correction and first-order advection; each receives a separate exact serial/shared comparison. The earlier two-scene cohort above remains retained with its original source snapshot. The expanded [CSV](../tests/display/evidence/compute-fluid-benchmark.csv) and [receipt](../tests/display/evidence/compute-fluid-benchmark.json) cover MORPHOGEN, RETICULUM and both FLUID models: **72 execution cases, 9,144 measured records and 4,572 exact measured frame pairs**, plus 1,152 exact warmup pairs. Parameters remain 0, 0.5 and 1, with all three presets. Every comparison checks complete used Arena bytes and all output pixels; hashes are additional witnesses.

The following expanded-cohort medians are native microseconds at parameters `(0.5, 0.5)`:

| FLUID model / preset | Serial update | Shared-worker update |
|---|---:|---:|
| MacCormack / 0 | 236.5 | 617.0 |
| MacCormack / 1 | 248.9 | 626.5 |
| MacCormack / 2 | 242.3 | 885.7 |
| First-order / 0 | 196.4 | 259.3 |
| First-order / 1 | 203.2 | 596.2 |
| First-order / 2 | 202.3 | 805.0 |

Sharing is slower in **all 18 FLUID model/preset/parameter cases** in this host cohort. MacCormack uses 25 synchronous row dispatches per update and first-order uses 24, including 20 pressure-iteration barriers. The small 64×48 grid and repeated handoffs make synchronization a plausible contributor; this cohort does not isolate it from cache and scheduling effects. RETICULUM also regresses in all nine cases; MORPHOGEN improves in eight of nine in this later cohort. The source, ordering and CPU-affinity receipt distinguish this run from the earlier cohort, and p95/observed maximum values retain substantial shared-host variability. These results do not predict classic FreeRTOS timing. Target `compute 0` remains the baseline; the exact alternative stays available for matched owner measurements and future larger-workload experiments.

## Display-controller opportunities and boundaries

The [ILI9341 manufacturer datasheet, hosted by Newhaven Display](https://support.newhavendisplay.com/hc/en-us/article_attachments/4414532271639), sections 7.6.2, 8.2.26, 8.2.30, 8.2.32 and 8.2.33, documents 16-bit RGB565 and 18-bit RGB666 serial pixels. RGB666 requires three transmitted bytes per pixel, increasing pixel traffic by 50%. There is no documented 8-bit palette or packed 12-bit serial mode. Idle mode's eight displayed colours do not create a three-bit wire format.

Commands `0x33` and `0x37` define scrolling within the controller's native memory rows. That axis is not automatically landscape vertical: rotated use requires explicit coordinate/address mapping. A ring-buffer scroller could update only newly revealed strips, but arbitrary rotation/feedback cannot be replaced by controller scroll. No scroll mode or alternate pixel format is activated by this firmware. Their physical behaviour on the owner's CYD remains unmeasured. Window updates are already exercised through the normal RGB565 sink; timing benefits still need board measurement.

### Retained byte-order experiment

[`bench_byte_order.cpp`](../tests/display/bench_byte_order.cpp) compares the shared [`swapRgb565Scalar` and `swapRgb565Pairs` kernels](../src/display/byte_order.cpp). The actual display adapters call the scalar function; the packed implementation remains an experimental alternative. The packed version uses `memcpy` and checks alignment before supplying a compiler alignment assumption, preserving C++ aliasing rules. It handles odd tails and falls back to scalar conversion for a two-byte-offset buffer. Optimized native and ASan/UBSan qualification cover all 65,536 RGB565 code values, guard words, empty input and both alignments. The [receipt](../tests/display/evidence/byte-order.json) preserves compiler details and the [host CSV](../tests/display/evidence/byte-order-host.csv) retains the negative/neutral result: this native cohort shows no consistent packed-path speed advantage.

The pinned classic Xtensa compiler emits six loop-body instructions per scalar pixel versus eight per packed pair, using aligned `L32I`/`S32I` transfers with no `memcpy` call. Those instruction counts exclude setup, tails and memory latency; they do not establish a cycle reduction or frame-rate improvement. The packed function occupies 126 bytes plus eight literal bytes in the shared translation unit, including its inlined scalar fallback, compared with 39 bytes for the scalar function. The default firmware retains scalar conversion pending a matched physical comparison.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude \
  src/display/byte_order.cpp tests/display/bench_byte_order.cpp -o byte-order-bench
./byte-order-bench --check
./byte-order-bench
```

Compile `src/display/byte_order.cpp` with `-Iinclude` and the pinned Xtensa toolchain to inspect the same two functions without the native harness. Both are part of `visions_core` and the target source filter, so target-callable benchmark cases can exercise the actual production scalar implementation alongside the candidate. This experiment requires no S3 instructions or additional pixel storage. The actual ESP32 adapter source was requalified under optimized, address/undefined and thread sanitizer builds after this extraction; no sink selected the packed path.

## Provenance and remaining experiments

The display pipeline and worker implementations are original code. The read-only donor [`cyd-diviner`](https://github.com/techrote/cyd-diviner) was inspected for its MIT license, HAL, eight-row architecture and physical evidence at `771064d419c4391f8252a31107606f4a801e8186`. Its [baseline](https://github.com/techrote/cyd-diviner/blob/771064d419c4391f8252a31107606f4a801e8186/evidence/BASELINE-FINDINGS.md), [colour experiment](https://github.com/techrote/cyd-diviner/blob/771064d419c4391f8252a31107606f4a801e8186/evidence/COLOR-FINDINGS.md) and [S3 comparison](https://github.com/techrote/cyd-diviner/blob/771064d419c4391f8252a31107606f4a801e8186/evidence/S3-COMPARISON.md) remain historical evidence. They establish neither VISI0NS speed nor a benefit from generic packed intermediates.

Driver API/byte-order inspection used [LovyanGFX tag 1.2.32](https://github.com/lovyan03/LovyanGFX/tree/e2cc321544fd4e2b6d02f613f3b8555210d2c690). Its matching-format `Panel_LCD` path and ESP32 `Bus_SPI` path accept DMA-capable pixel storage without a conversion surface. The driver may allocate small DMA-descriptor storage lazily when a larger transfer is first used. Those allocations are outside the scene arena and native allocation test; the evaluator should warm each strip size before collecting steady timings and retain startup/transition measurements separately.

Next physical comparisons should hold scene, seed, preset, palette, update count and CPU/SPI clocks fixed while varying 4/8/16 rows and serial/core-0 rendering. Retain median, tail, observed maxima, service gaps, heap minima, largest internal block and both task stack high-water readings. Inspect stripes, tearing, byte order and interaction with actual panel presentation. The next architectural experiment after that evidence is a coarser worker batch or three-buffer producer/consumer pipeline, whose extra memory is justified only if synchronization or DMA starvation is measured.
