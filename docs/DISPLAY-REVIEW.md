# Independent target-glue review

Review snapshot: initial foundation implementation in `src/platform/esp32/{main.cpp,board.h,telemetry.h}` and `src/app/app.cpp`. Findings are about implemented software behaviour; physical CYD testing remains NOT-RUN. This file does not itself claim a finding was fixed. The principal should reconcile each item against the final integrated source.

## Findings requiring integration review

| Priority | Location | Concrete finding | Suggested closure |
|---|---|---|---|
| High for evidence | `Telemetry::line`, `status`, `startBench` | Ring-full returns false without incrementing `dropped_`; fire-and-forget callers ignore the return. A saturated UART can lose a status or benchmark receipt while the reported drop count remains zero. `dumpBench` correctly retries samples, but `bench_begin` does not. | Distinguish retryable backpressure from deliberately discarded events; admit/retain a benchmark receipt before starting collection. Include queued/dropped record accounting in capture validation. |
| Medium | `commandLine("stop")` | `stop` restores `bench_previous_pause` even when no benchmark is running. An idle paused scene can be unpaused by an unrelated stop command. Active cancellation also leaves timing debt from the previous mode. | Only restore benchmark state for an active benchmark; reset accumulator and loop timestamp on cancellation. |
| High for interaction | Last Collect frame, `dumpBench`, input queue | The final Collect frame's service hook can queue touch events. Dump/Finish returns before draining input. Once Idle resumes, those benchmark-era events are delivered to `App::input` and can alter scene/preset/palette unexpectedly. | Flush or generation-tag queued samples at start/end/stop and rearm input deliberately. A held gesture crossing the benchmark boundary must not authorize an old UI action. |
| Medium for evidence | `loop`, simulation accumulator | `accumulator_us += min(elapsed,100000)` discards elapsed time beyond 100 ms without incrementing `dropped_steps`. Slow work can therefore lose more simulation time than reported. | Count clamped time separately or include its dropped fixed steps with remainder semantics documented. |
| Medium for evidence | Touch-driven `App::input` → `App::action` → `App::select` | Touch scene changes bypass the target `select` wrapper. `transition_us` then reports serial/startup transitions but not the equivalent touchscreen transition, and accumulator debt is not reset by that route. | Route all lifecycle transitions through one observable boundary or expose a transition receipt from `App` for the platform to account and reset timing. |
| Low | BOOT HUD edge detection | BOOT input has no debounce; mechanical bounce can issue repeated HUD toggles. | Use a short stable-state debounce while preserving nonblocking acquisition. |

## Confirmed design strengths

The application mutates simulation, palette and scene lifecycle only outside `Pipeline::present()`. The pipeline drains its final transfer and joins all row writers before returning. The service hook only polls/enqueues touch and drains serial output, so it preserves immutable render input. No frame-spanning worker reference was found in this review.

The target reserves maximum-strip storage once, explicitly reports that real 20,480-byte reservation, and uses internal DMA-capable memory. Largest-block telemetry is separate from total free heap. Benchmark collection uses fixed sample storage and a separate dump phase. The declared one-fixed-step-per-present benchmark mode correctly distinguishes matched update counts from real-time simulation cadence.

## Driver and byte-order audit

LovyanGFX 1.2.32 `swap565_t` has `rgb565_2Byte` depth, matching the panel write format. The project swaps native RGB565 words exactly once before submission, then uses that typed pointer. The matching `Panel_LCD` path does not require an intermediate pixel-conversion surface. The display sink now rejects non-DMA-capable or misaligned buffers.

The underlying driver may allocate DMA descriptors lazily for a newly larger transfer. It does not return a transfer-error status through the API used here. Scene/strip admission and project-level allocation tests must not be described as complete proof of driver allocation-failure recovery. Warm each selected strip size before timing, retain startup and transition costs separately, and retain physical qualification as open.

## Actual-scene qualification

The independent [`tests/display/test_scenes.cpp`](../tests/display/test_scenes.cpp) passed optimized native execution, ASan/UBSan/float-cast-overflow with local leak detection disabled, and ThreadSanitizer. The refreshed run covers all **18 scenes and 54 presets**, **1,188 exact full-mode frame comparisons**, **1,296 state/arena purity checks** and **54 injected submission-failure lifecycle recoveries**. This includes the admitted FLUID specimen and is additional to the synthetic pipeline fixture suite.

Snapshots after 0, 1 and 37 simulation updates exercise parameter endpoints and the midpoint, varied palettes, UI overlay, default seeds, `0x89abcdef` and `0xffffffff`. Rendering compares a direct full-image reference with blocking scanline, serial four-row strips, parallel seven/eight/sixteen-row strips, and parallel 31×19 exact dirty tiles. The uneven strip/tile sizes exercise final-block clipping. A delayed sink byte-swaps submitted storage and consumes it only at completion, detecting premature reuse. Entire arena contents and scene hashes must remain unchanged through rendering.

Every preset also experiences a failed submission followed immediately by another scene's admission into the same arena, then deterministic reset/replay. Worker shutdown/restart occurs between scenes. All successful outputs remain exact, unchanged dirty frames transmit no pixels, and guarded strip/arena boundaries remain intact. The [machine-readable receipt](../tests/display/evidence/actual-scenes.json) contains stable compilation source hashes and scoped sanitizer results.

Integration command: add a CMake executable for `tests/display/test_scenes.cpp`, link it to `visions_core`, and register it as `display_scene_qualification` with a generous sanitizer timeout (180 seconds is sufficient for the observed local runs).

The receipt intentionally records each build's source snapshot. Later changes require final-head CI to rerun the integration test; a prior receipt must not be silently relabeled as final-head coverage.

The same optimized/ASan/TSan runs additionally cover **639 exact frames** using source-owned bounds for KALEIDO, ATTRACTOR and ORGANISM (all nine presets), with 303 sparse presentations and nine retained-mask failure recoveries. A separate test of the actual root-owned `PresentationDamage` policy covers those presets plus an unbounded PLASMA case: **550 exact frames**, 40 unchanged-image skips and ten partially transmitted failure recoveries. That policy occupies 380 bytes on this host. It invalidates after an uncommitted attempt so a later smaller geometry cannot leave pixels from a partially drawn intermediate state. The tests also exercise paused parameter changes, palette/HUD/pause-label changes, reset and explicit invalidation. Total exact comparisons are **2,377 per sanitizer/optimized run**. Earlier 17-scene receipts remain associated with their earlier repository snapshots; these counts describe the refreshed pinned-source receipt.

## Physical-capture contract follow-up

The initial `tools/evaluate.py` snapshot preserves raw serial bytes, validates sample ordering/counts and keeps failed captures separate. The following details should be closed before interpreting an owner campaign as a matched comparison:

- `validate_window` currently checks boundaries/counts/numeric samples but does not check that `bench_begin` matches the selected scene, preset, seed, palette, parameters, row mode, parallel setting and cap. A touch change after the last configuration receipt can change the benchmark's actual workload. Validate the authoritative begin receipt against the planned case and common settings; retain a mismatch as failure.
- `Link.configure` accepts the next status without a command identifier. A buffered startup/status record can be mistaken for the new command's acknowledgment. Correlate a command receipt or verify all requested settings in the authoritative begin receipt. Checking only final scene/preset/rows/parallel does not establish every common setting.
- The pre-window status and `bench_end` expose telemetry loss counters, but the validator does not reconcile their delta. Preserve and classify any changed counter; do not claim a loss-free cohort merely because the received sample indices happen to be complete.
- The firmware's `FrameStats` already contains actual generated/transmitted pixel and submission counters plus observed transfer-ownership timing. These are absent from the initial target `Sample`/dump schema. Include them if the evaluator is to account for accepted wire-pixel workloads and overlapping display stages directly, while preserving the distinction between accepted submission and physically verified LCD output.

Optional validation hardening: reject nonfinite or nonpositive CLI timeouts; identify the classic chip family explicitly rather than accepting every `ESP32...` name except S3/C3. No flash or identity command was run in this review.

## Actual ESP32 adapter source under host test doubles

[`test_esp32_adapter.cpp`](../tests/display/test_esp32_adapter.cpp) compiles the actual `src/display/esp32.cpp` against narrow native FreeRTOS and LovyanGFX test doubles. It is distinct from testing the separate `NativeRows` implementation. Optimized execution, ASan/UBSan (local leak detection disabled), and ThreadSanitizer all pass.

Coverage includes RGB565 byte order, inappropriate DMA storage/alignment rejection, dimensions/depth rejection, a single outstanding submission, caller-only display API calls, semaphore/task creation failure recovery, 40 worker creation/teardown cycles, height-one fallback and exact full frames across the real target adapter code. The subsequent continuous-window alternative extends coverage to 60 exact frames and verifies one address-window command per streaming frame plus rejection of gaps/partial-width submissions. The [receipt](../tests/display/evidence/adapter-model.json) pins sources and explicitly lists what the doubles do not model. No claim is made about actual FreeRTOS scheduling, ESP32 timings, DMA registers, physical stack usage or LCD scanout.

Reproduce on a GCC/Clang native host:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pthread \
  -DARDUINO=1 -DARDUINO_ARCH_ESP32=1 -Itests/display/esp32_mock -Iinclude \
  src/display/pipeline.cpp src/display/esp32.cpp src/display/byte_order.cpp \
  tests/display/esp32_mock/freertos_mock.cpp tests/display/test_esp32_adapter.cpp \
  -o esp32-adapter-model
./esp32-adapter-model
```

For CI, compile `esp32.cpp` with those mock include paths/defines. Either compile `pipeline.cpp` directly as above or obtain its object from `visions_core`; do not compile that same source twice into the executable. The byte-swap expression now uses portable shifts, keeping the actual adapter source compatible with the Windows host compiler as well as GCC/Clang. The principal's CMake integration uses `visions_core` for the common pipeline and compiles `esp32.cpp` once for this test.

## Optional implementation additions for principal review

- `TileDamage`, in `include/visions/display/damage.h` and `src/display/damage.cpp`, adds a 40-byte source-owned damage mask with bounded rectangle coalescing. It feeds the existing damage pipeline without a full-image cache. Existing `test_pipeline.cpp` now links `damage.cpp`; the core source glob already includes it.
- `LovyanStreamSink`, alongside the existing target sink, sets a fullscreen address window once and writes contiguous bands. It can be selected experimentally with a second sink instance and a frame-boundary choice of `Sink&`. Keep normal rectangle submission as baseline. A physical comparison must retain scene/seed/preset/palette, row count, update count, core mode and all clocks. No hardware timing benefit is claimed from the host API doubles.

## Follow-up review of principal fixes

The source read on 2026-11-30 after the initial findings includes concrete fixes for all six entries in the initial target-glue table: `line` now counts discarded records while `tryLine` preserves retry semantics; benchmark entry checks free ring capacity; idle `stop` preserves pause state; benchmark transitions cancel and rearm gestures; clamped simulation time is separately accumulated; `App::generation()` exposes touch lifecycle changes to the target; and BOOT edges require 30 ms stability. These are source-review closures, not physical interaction measurements.

The evaluator now prefixes commands with request identifiers and correlates status/begin receipts, closing the stale-status acknowledgment issue. A subsequent source review also confirms closure of the physical-capture follow-ups: `validate_begin` checks authoritative scene/preset/seed/palette/parameters/HUD, fixed-step mode, warmup, frame cap and transport/damage choice; all samples/end receipts carry the benchmark request identifier; the capture reconciles telemetry loss before/end/after; and target samples now include pixel/submission counters and observed ownership/completion timings. The classic-chip allowlist, finite positive timeout check and RETICULUM portfolio entry are present. Capture and summary preserve the distinction between accepted driver pixels and optically verified output.

The display timing audit also tightened `max_service_gap_us` to measure callback start-to-start intervals, including a preceding callback's cost. Measuring completion-to-start would understate acquisition spacing when a service callback itself was slow. A deterministic 1 ms callback fixture now verifies this independently of render and transfer costs. The field name and target integration remain unchanged; it still excludes gaps between separate frames.

## Additional actual-scene performance experiment

`tests/display/bench_scenes.cpp` is integrated as the `display_scene_benchmark` CMake target and the gallery CI job is configured to collect its CSV. Its default seven warmup / 35 measured samples compare seven row/core choices on each identical simulation state and rotate path order. The checked-in host cohort covers the earlier 16-scene/48-preset snapshot, 336 cases and 11,760 exact measured presentations. Raw observations, compilation hashes and summaries are in `tests/display/evidence/actual-scene-benchmark.{csv,json}`; the command recorded in the JSON reproduces that standalone build. CI reruns the executable for the current registry, including subsequent specimens.

The result is workload dependent: preset-zero MORPHOGEN improved from 1,995 µs median with serial eight-row generation to 1,603 µs with two host threads and eight rows, while FEEDBACK regressed from 328 µs to 904 µs. Sixteen-row parallel bands reduced handoff overhead in the retained cohort. These native findings support the existing optional worker and selectable batching; default target eight-row serial generation remains unchanged. The experiment does not model LCD transport or establish target speed.

## CPU sampler interrupt audit

The current `src/platform/esp32/profiler.cpp` was compiled independently with the pinned classic Xtensa GCC 8.4 toolchain, `-O2`, the framework's declared include order and classic DIO QSPI SDK configuration. Disassembly and SDK linker inspection found no interrupt-safety blocker. The [audit receipt](../tests/display/evidence/profiler-audit.json) pins the project source, compiler configuration and relevant SDK archive/linker hashes.

- `tick`, `tick0`, `tick1` and their literal pools occupy `.iram1.*`. The atomic increments compile into inline `MEMW`/`S32C1I` instructions; there is no call to a generic atomic library or blocking lock.
- Counters and idle-task pointers occupy ordinary BSS, mapped to internal DRAM by the pinned linker. Each core has one tick writer. The generation counter supplies a coherent snapshot of that core's two counters.
- The hook's only external call is `xTaskGetCurrentTaskHandle`. The pinned `libfreertos` task code is mapped to IRAM. Its short interrupt-mask restore calls `_xtos_set_intlevel`, resolved to ESP32 ROM address `0x4000bfdc`. There is no allocation, UART write, logging, delay or semaphore operation in the tick hook.
- The pinned SDK uses a 1,000 Hz FreeRTOS tick. Per-core snapshots are coherent individually; they are read sequentially. The reported percentage attributes sampled ticks to idle/non-idle tasks. It cannot separate all interrupt execution or establish cycle-exact occupancy.

The audit is scoped to the compiled translation unit and pinned SDK linker rules. Confirm the same placement in the final linked ELF and retain hardware overhead/aliasing qualification as NOT-RUN. The current one-time setup call to `startCpuSampler` is appropriate; repeated registration is not an exposed operation. No root-owned source was changed by this review.

An additional native test executes the actual profiler source with narrow task/hook API doubles. [`test_profiler.cpp`](../tests/display/test_profiler.cpp) passes registration-failure rollback and retry, then runs **500,000 tick calls from two concurrent writers** while repeatedly checking coherent snapshots and exact final simulated 75%/80% task attribution. Optimized and ThreadSanitizer runs pass; [the receipt](../tests/display/evidence/profiler-model.json) pins sources and states its hardware limits. This tests counter/snapshot logic independently of the Xtensa placement audit. Reproduce with:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pthread \
  -Itests/display/profiler_mock -Isrc/platform/esp32 \
  src/platform/esp32/profiler.cpp tests/display/test_profiler.cpp -o profiler-model
./profiler-model
```

For CMake, compile those two sources with the profiler mock directory first in the include search path. Linking `visions_core` is permissible for inherited sanitizer/Threads settings because it does not contain `profiler.cpp`.

## Recommended target exposure for experimental sinks

The principal has implemented frame-boundary `transport window|stream` selection independent of `pipeline 1|4|8|16` and `parallel 0|1`. One `LovyanSink` and one `LovyanStreamSink` share the LCD, with only the selected `Sink&` passed to `present`. The existing end-of-frame drain makes switching safe. Status/begin receipts and capture plans carry the choice. `window` remains the startup default. The command layer explicitly rejects stream+damage and blocking-scanline+damage combinations.

Both sink implementations also pass a fresh standalone target translation-unit compilation against the actual pinned LovyanGFX 1.2.32 headers and classic Xtensa compiler; [the receipt](../tests/display/evidence/adapter-target-compile.json) separates this check from final firmware linking and physical execution.

The implemented `damage 0|1` policy queries the explicit scene bounds contract and conservatively repaints lifecycle/overlay changes. The actual-scene tests above verify the integrated policy. Unbounded evolving scenes request full images; unchanged paused frames can skip pixels safely. A failed uncommitted presentation forces a full refresh on the next attempt.

One retained granularity limitation is concrete: ATTRACTOR's conservative rectangle `{8,6,304,226}` rounds to every 16×16 tile, so the current application mask produces a fullscreen update for this scene. Its damage capture case is therefore a useful negative comparison. An exact rectangle-union policy could retain the 8,096-pixel margin omitted by those analytic bounds; that separate optimisation has not been selected or physically measured. KALEIDO and ORGANISM already produce sparse submissions in the native integration tests.

## Small retained output-conversion experiment

`tests/display/bench_byte_order.cpp` exercises shared scalar/packed RGB565 kernels in `src/display/byte_order.cpp`, exposed by `include/visions/display/byte_order.h`. Native exactness and ASan/UBSan pass for every 16-bit colour, odd lengths and both relevant alignments. The classic Xtensa compile reduces the inner loop from twelve instructions for two scalar pixels to eight for one packed pair, at a larger code footprint. Native timing shows no consistent benefit, so both target sinks continue to call the scalar function. `tests/display/evidence/byte-order.json` and `byte-order-host.csv` retain the refreshed shared-source result; the discussion and reproduction command are in DISPLAY.md. A native CMake executable can link this harness with `visions_core`; `--check` runs qualification without benchmarking. The shared all-colour/guard qualification also runs in the existing hosted adapter CTest, so this coverage does not depend on adding a new CMake target. The kernel workstream has added target-callable `rgb565_swap_scalar` and `rgb565_swap_pairs` cases, with identical 320×8 input restored outside each interval and a direct per-pixel oracle for both variants. No physical speedup is claimed.

The shared extraction was followed by fresh optimized, ASan/UBSan and TSan runs of the actual ESP32 adapter source against the existing narrow RTOS/LCD doubles: all 60 frame comparisons and 40 worker lifecycle cycles passed. The standalone classic target adapter compilation also passed against pinned LovyanGFX headers. The refreshed receipts include the shared byte-order source/header; final firmware linking remains a separate CI gate.

## Windows checkpoint-two failure and repair

The Windows `display_actual_scenes` failure at `fd8915ce` terminated with `0xc0000409` before printing a test assertion. The new diagnostic setup used `setvbuf(stdout, nullptr, _IOLBF, 0)`. Microsoft documents that `_IOLBF` behaves as full buffering on Win32 and rejects a zero buffer size through the invalid-parameter handler. The test now requests `_IONBF`, for which the size argument is ignored, and checks the return value. This repair does not change test scope or increase the stack limit. See the [Microsoft CRT contract](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/setvbuf?view=msvc-170). The principal subsequently confirmed the Windows job passing at checkpoint `5962aeb`, along with the other four jobs in [CI run 46483620339](https://github.com/techrote/CYD-VISI0NS/actions/runs/46483620339).

## Final touch-queue and benchmark-boundary review

The updated target loop removes a queued sample before calling `App::input`. A touch-triggered scene transition can therefore clear the remaining queue without the consumer subsequently advancing an already-reset tail. Serial scene/preset/reset selection also calls `cancelGestures` before replacing scene state. Both changes satisfy the intended lifecycle boundary: the new scene waits for a physical release before accepting another gesture. The poll callback only acquires/enqueues samples; all scene changes remain outside `Pipeline::present`, after its worker and transfer drains.

The UART barrier now drains the application ring and calls `uart_wait_tx_done` with a bounded timeout after unbuffered serial writes. Warmup collection boundaries and each kernel benchmark callback use this barrier; ring emptiness alone was insufficient evidence that the final UART byte had left the transmitter. Input dispatch and sample callbacks are software observations, and the `touch_status` record explicitly retains physical contact latency as NOT-RUN. No new source-level blocker was found in these changes; physical scheduling, contact latency and LCD presentation still require owner measurement.

## Shared simulation and raster worker

`NativeRows` and `Esp32Rows` now also implement the principal's `ComputeExecutor` contract. Their existing persistent worker and completion handshake process either a render job or a generic row callback. No additional task, worker stack, queue or per-call allocation was introduced. The caller and worker operate on disjoint ranges, and the same completion barrier precedes a caller-side simulation buffer swap or the next raster operation. Native fields are cleared under the completion mutex; the ESP32 atomic job pointer is cleared after the completion semaphore and acquire observation. Calls remain non-reentrant and sequential with `render`/`end`.

The shared fixture in `tests/display/compute_checks.h` checks zero, one, two, odd and even row counts; source immutability; exact-once visits; prefix/suffix guards; worker-thread ownership; and an overflow-safe `UINT_MAX` endpoint split. Native tests alternate those jobs with 45 rendered blocks across five worker lifecycles. Actual-adapter model tests add generic jobs to the existing 40 worker lifecycles and 60 complete frames, including semaphore/task creation failures and serial fallback. Optimized, ASan/UBSan and TSan runs passed for both implementations. The allocation test also passed 200 alternating generic-work/full-frame cycles with zero C++ heap allocations after worker creation. See [the pinned-source receipt](../tests/display/evidence/compute-shared-worker.json).

The actual target adapter compiles with the pinned classic Xtensa toolchain. Its `-fstack-usage` report lists 96 bytes for the caller-side `forRows` frame, 48 bytes for the worker loop and 176 bytes for the render submission frame. These are individual compiler-generated frames and exclude callback/driver/RTOS call chains. They establish neither a worst-case stack bound nor physical headroom. The existing worker stack reservation remains 4,096 bytes; owner high-water readings remain the qualification gate. MORPHOGEN, RETICULUM and FLUID callbacks are supplied by the population workstream. The independent App-level [compute integration receipt](../tests/kernels/evidence/compute-integration.json) now covers 18 scenes/54 presets plus six numerical-model alternatives, with 3,312 arena comparisons, 540 frame comparisons and 84 lifecycle checks under optimized, address/undefined and thread sanitizer builds.

An additional matched native experiment is ready in `tests/display/bench_compute.cpp`. Link it with `visions_core` as `display_compute_benchmark`; no new runtime dependency is required. The standalone warning-clean build and 36-case experiment passed, with 2,286 exact measured frame pairs and 576 exact warmup pairs. Every sample compares arena bytes and full output pixels, and executor order alternates. Raw timings, source fingerprints, compiler invocation and percentile summaries are in `tests/display/evidence/compute-benchmark.{csv,json}`. MORPHOGEN results are mixed (default preset-zero median 477.5 µs serial versus 580.0 µs shared; preset-one 480.3 versus 394.6 µs). RETICULUM is slower in every retained case. Shared-host scheduling is uncontrolled; target compute remains opt-in, and this negative/positive evidence must not be presented as physical board performance. The DISPLAY document contains the full default-parameter table and reproduction command.

## Compute-control and expanded-status review

The target sets the App's nonowning executor pointer only after successful worker admission. Simulation and render toggles are independent, disabling either does not destroy a worker still needed by the other, and all commands run after the preceding synchronous update/presentation has completed. App scene release/selection preserves the executor configuration, so benchmark reset and kernel-lab scene restoration retain the selected compute mode. Serial initialization of MORPHOGEN/RETICULUM does not dispatch a job during scene construction. No new lifecycle blocker was found.

The current status format has a conservative **1,287-byte payload bound** when every `%u`/`%llu` receives its full type width, with 40-character source identity, the current longest scene ID, the longest relevant classic chip name from the pinned framework's `Esp.cpp`, numerical-model names (including FLUID's `first-order`), the longest literal fatal reason, and fixed boolean/transport strings. This includes the new `ready` and `failure` diagnostics and fits the 1,536-byte formatting buffer. Including newlines and the software frame-hash receipt fields, the status/touch/resource/end batch bounds are 1,288 + 273 + 376 + 373 = **2,310 bytes**. The principal's updated `dumpBench` guard requires `free() > 3000`, which admits the complete batch with at least 691 ring bytes remaining under this bound. No assumptions about smaller physical heap/counter values are needed for that check. [`check_telemetry_capacity.py`](../tests/display/check_telemetry_capacity.py) reproduces the format extraction, bound expansion and admission checks; [its receipt](../tests/display/evidence/telemetry-capacity.json) pins the reviewed source. The checker derives fatal-message bounds from actual literal call sites and rejects an unbounded dynamic fatal reason. This is a source-capacity review, not a UART throughput or physical-loss measurement. Other arbitrary command bursts can still exhaust the bounded ring; discard counters and capture rejection remain necessary.

The post-window frame hash safely reuses `strips[0]`: every preceding `Pipeline::present` has joined all raster workers, waited for the final sink borrow and ended its LCD transaction before control reaches Dump. The hash overwrites one full-width row at a time, invokes the same scene and overlay spans with frozen context, and submits no display work. Its service callback only polls/enqueues touch and drains telemetry. No input dispatch or simulation update occurs in Dump. The recorded sample interval and `bench_cpu_end` snapshot are already complete before this work starts, so neither hash rasterization nor its UART/input servicing enters measured samples or the CPU window. The receipt's `post-window-software-raster` scope correctly distinguishes this witness from an LCD readback or physical capture.

## Actual firmware orchestration under native doubles

The new [`tests/firmware`](../tests/firmware/README.md) harness includes the production `main.cpp` directly and executes its actual board setup, serial framing, command handling, telemetry ring, benchmark state machine and display adapters. No production source seam or alternative copy of the orchestration was introduced. Only external Arduino/SPI/touch/UART/heap/profiler boundaries are doubled; the existing display FreeRTOS and borrowed-buffer models are reused.

Optimized, ASan/UBSan/float-cast-overflow and ThreadSanitizer runs pass against the refreshed 18-scene registry. Each normal run checks **629 emitted JSON records**, including 15 completed graphical benchmark windows, three cancelled windows and two complete 23-case/14-gate mathematical benchmark invocations. Exact final frame/state witnesses match across independent simulation/render settings, strip dimensions and window/stream/scanline transport. KALEIDO's actual damage policy reduces accepted pixels while preserving exact output. UART pressure blocks dumping and later resumes with complete ordered samples and unchanged discard counts. Software hashing issues no additional LCD work and does not modify the saved CPU interval. The suite also executes stale/held/invalid touch cases, worker admission failure, model restoration and a failed kernel UART completion barrier. FLUID's default/MacCormack alias matches exactly; first-order evolution remains distinct, survives preset/reset, and restores correctly after kernel benchmarking. Q15/FP32 choices reject on FLUID and first-order/MacCormack choices reject on MORPHOGEN without replacing the scene.

The initial harness exposed a concrete failed-boot diagnostic gap: `serialInput` discarded valid commands when `app` was null, despite the displayed instruction to inspect serial status. The principal moved status/help/stop handling ahead of the availability guard and added persistent `ready`/`failure` fields. Separate LCD-init and capability-allocation failure runs now each check nine actual records, including correlated nonready identity/status and rejection of unsafe application commands. A touch-init failure run confirms continued standalone rendering.

The harness uses a deterministic software clock and synthetic hardware identity. Its results establish neither ESP32 timing nor LCD/FreeRTOS electrical or scheduling behaviour. The actual profiler remains covered by its separate source-model and Xtensa audit. All physical qualification remains **NOT-RUN**; captured synthetic transcripts are explicitly wrapped with that scope and are unsuitable for a physical performance cohort. Source hashes, exact invocations and sanitizer environments are retained in the harness evidence. CMake registers `firmware_source_normal`, `firmware_source_lcd-fail`, `firmware_source_heap-fail` and `firmware_source_touch-fail`; hosted integration runs are the confirmation for each published revision.

## Target stack audit and timing-array relocation

The new [`audit_stack.py`](../tests/display/audit_stack.py) replays the classic ESP32 compiler flags, defines and ordered includes exported by PlatformIO, adding only `-fstack-usage`. It also extracts Xtensa `ENTRY` frames and call sites from an explicitly fingerprinted linked ELF. The audit compiled 40 translation units, including the Arduino task wrapper source, and collected 388 compiler frame records. The [before receipt](../tests/display/evidence/stack-audit-before.json) and [after receipt](../tests/display/evidence/stack-audit.json) retain source hashes, exact commands and the separate local ELF identities. They must not be relabeled as a later published artifact without its own matching check.

The dominant avoidable application frame was the kernel laboratory's two 101-element `uint64_t` timing arrays. They occupied 1,616 payload bytes on the loop task's stack. The kernel workstream moved them into its existing reclaimed Arena before any numerical gate or timed interval. Actual aligned arena use changed from **56,080 to 57,696 bytes**, below the unchanged 65,536-byte benchmark contract and the target's already reserved 84,672-byte scene arena. This requires no additional target heap reservation and changes no workload, sample order, numerical gate or timing interval. The raw-sample pointer remains valid only during its callback.

| Compiled function | Before | After |
|---|---:|---:|
| `kernels::runBenchmark` | 1,856 B | **256 B** |
| `Telemetry::formatted` | 1,600 B | 1,600 B |
| `status` | 400 B | 400 B |
| `loop` | 368 B | 368 B |
| `Pipeline::present` | 272 B | 272 B |
| `Esp32Rows::render` caller | 176 B | 176 B |
| `Esp32Rows::forRows` caller | 96 B | 96 B |

Both compiler reports and the rebuilt local ELF confirm the **1,600-byte compiler-frame reduction**. The payload and frame reductions differ because the compiler also lays out pointer bookkeeping, spills and alignment. No loop or worker stack size was increased.

A concrete kernel-check formatting path previously contained 5,184 bytes of named frames: Arduino `loopTask`, the compiled `loop` containing the inlined serial command machinery, `runBenchmark`, its check callback, the two telemetry wrappers, `vsnprintf`, `_vsnprintf_r`, `_svfprintf_r` and `_dtoa_r`. After the change that same named subtotal is **3,584 bytes**. The corresponding interactive status-formatting subtotal is **3,632 bytes**. These figures are neither worst-case stack bounds nor measured remaining headroom: deeper newlib arithmetic/allocation, ROM routines, RTOS or interrupt context, exceptional paths and unresolved indirect calls are additional. Native sanitizer execution does not measure an ESP32 task's stack.

The worker never calls telemetry or the kernel-lab orchestration. Its currently reviewed MORPHOGEN row path contains 32 + 48 + 64 + 112 = **256 bytes** of named project frames; RETICULUM's analogous subtotal is **208 bytes**. MORPHOGEN rasterization has a 272-byte named project subtotal through its appearance helper. Caller and worker stacks are distinct, so the caller's `forRows` or `render` frame must not be added to the worker's subtotal. The reserved stacks remain **8,192 bytes for the Arduino loop task** and **4,096 bytes for the optional worker**.

The only compiler record marked dynamic in the project translation units is an inherited LovyanGFX alpha-fill effect that uses a width-dependent `alloca`. Neither strip sink invokes that effect; ordinary scene rendering uses project RGB565 spans. It is not evidence that every virtual driver path has a fixed stack bound. The benchmark's `std::sort` recursion is depth-limited for at most 101 observations and finishes before the result callback, so its recursive frames do not overlap that callback's telemetry formatting.

The justified change is the completed timing-array relocation. Current evidence does not justify increasing the task stacks or reserving another permanent formatting buffer. Physical high-water qualification remains **NOT-RUN**. Owner evaluation should include status/transition paths, the maximum 101-repetition kernel command and all worker-enabled simulation/render workloads, retaining the minimum observed task headroom. Reproduce the static audit after a target build with:

```sh
pio project metadata -e cyd --json-output-path artifacts/stack-metadata.json
python tests/display/audit_stack.py --metadata artifacts/stack-metadata.json --elf .pio/build/cyd/firmware.elf --out artifacts/stack
```

If source or ELF content changes while the audit runs, its receipt reports `SOURCE_CHANGED` and the command fails instead of asserting a stable snapshot.

## FLUID shared-computation follow-up

The current `bench_compute.cpp` automatically covers FLUID’s MacCormack and first-order models and adds a canonical model column to its CSV. The expanded [matched host receipt](../tests/display/evidence/compute-fluid-benchmark.json) and [raw samples](../tests/display/evidence/compute-fluid-benchmark.csv) retain 72 execution cases, 4,572 directly compared measured frame pairs and 1,152 directly compared warmup pairs. Every serial/shared pair matches complete used Arena bytes and all rendered pixels. FLUID shared-update medians regress in all 18 cases across both models, three presets and three parameter settings. The DISPLAY document lists the default-parameter table and preserves the earlier two-scene cohort separately. No physical benefit is inferred; target compute remains opt-in.

Source inspection confirms that each FLUID closure remains live until the synchronous `forRows` completion barrier. Velocity advection reads immutable old planes and writes separate destination rows. Pressure iterations read one complete immutable pressure plane while writing the other; pointer swaps occur only after completion. Gradient subtraction writes each worker’s own velocity cells and reads immutable pressure. Dye correction finishes its full predictor before any worker samples it. Sequential force/injection/appearance work and all buffer swaps remain outside row callbacks; there is no nested executor use or retained callback context. Current caller storage aliases dead velocity planes deliberately, with the same stage ordering in serial and shared execution.

The final local ELF audit includes these live callbacks and is bound to SHA-256 `6b74b9b52f07491ce3ac2329754d9001c4608383e0cc0aef5582301b0c9c0e3c`. Its largest FLUID row callback frame is 112 bytes and the sampling helper adds 32. The named worker path is therefore 32 + 48 + 112 + 32 = **224 bytes**, with the same exclusions as the other worker subtotals. Caller frames are 192 bytes for FLUID update, 144 for projection, and at most 176 for a dispatching wrapper; those caller frames belong to the loop task. The kernel-lab frame remains 256 bytes after the Arena relocation. Physical stack high-water qualification remains NOT-RUN.

The actual firmware source harness also executes matched serial/shared FLUID benchmark windows for both models. Its refreshed 629-record transcript passes optimized, ASan/UBSan/float-cast-overflow and ThreadSanitizer, retaining exact state and post-window software frame hashes. This executes the actual `Esp32Rows` adapter through the real command/benchmark state machine under narrow native RTOS/LCD doubles; it does not establish ESP32 scheduling cost or physical output.
