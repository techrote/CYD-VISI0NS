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

The independent [`tests/display/test_scenes.cpp`](../tests/display/test_scenes.cpp) passed optimized native execution, ASan/UBSan/float-cast-overflow with local leak detection disabled, and ThreadSanitizer. The expanded run covers all **17 scenes and 51 presets**, **1,122 exact full-mode frame comparisons**, **1,224 state/arena purity checks** and **51 injected submission-failure lifecycle recoveries**. This is additional to the synthetic pipeline fixture suite.

Snapshots after 0, 1 and 37 simulation updates exercise parameter endpoints and the midpoint, varied palettes, UI overlay, default seeds, `0x89abcdef` and `0xffffffff`. Rendering compares a direct full-image reference with blocking scanline, serial four-row strips, parallel seven/eight/sixteen-row strips, and parallel 31×19 exact dirty tiles. The uneven strip/tile sizes exercise final-block clipping. A delayed sink byte-swaps submitted storage and consumes it only at completion, detecting premature reuse. Entire arena contents and scene hashes must remain unchanged through rendering.

Every preset also experiences a failed submission followed immediately by another scene's admission into the same arena, then deterministic reset/replay. Worker shutdown/restart occurs between scenes. All successful outputs remain exact, unchanged dirty frames transmit no pixels, and guarded strip/arena boundaries remain intact. The [machine-readable receipt](../tests/display/evidence/actual-scenes.json) contains stable compilation source hashes and scoped sanitizer results.

Integration command: add a CMake executable for `tests/display/test_scenes.cpp`, link it to `visions_core`, and register it as `display_scene_qualification` with a generous sanitizer timeout (180 seconds is sufficient for the observed local runs).

The receipt intentionally records each build's source snapshot. Later changes require final-head CI to rerun the integration test; a prior receipt must not be silently relabeled as final-head coverage.

The same optimized/ASan/TSan runs additionally cover **639 exact frames** using source-owned bounds for KALEIDO, ATTRACTOR and ORGANISM (all nine presets), with 303 sparse presentations and nine retained-mask failure recoveries. A separate test of the actual root-owned `PresentationDamage` policy covers those presets plus an unbounded PLASMA case: **550 exact frames**, 40 unchanged-image skips and ten partially transmitted failure recoveries. That policy occupies 380 bytes on this host. It invalidates after an uncommitted attempt so a later smaller geometry cannot leave pixels from a partially drawn intermediate state. The tests also exercise paused parameter changes, palette/HUD/pause-label changes, reset and explicit invalidation. Total exact comparisons are **2,311 per sanitizer/optimized run**.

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
  src/display/pipeline.cpp src/display/esp32.cpp \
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
