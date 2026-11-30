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

The independent [`tests/display/test_scenes.cpp`](../tests/display/test_scenes.cpp) passed optimized native execution, ASan/UBSan/float-cast-overflow with local leak detection disabled, and ThreadSanitizer. Each run covered all **16 scenes and 48 presets**, **1,056 exact frame comparisons**, **1,152 state/arena purity checks** and **48 injected submission-failure lifecycle recoveries**. This is additional to the synthetic pipeline fixture suite.

Snapshots after 0, 1 and 37 simulation updates exercise parameter endpoints and the midpoint, varied palettes, UI overlay, default seeds, `0x89abcdef` and `0xffffffff`. Rendering compares a direct full-image reference with blocking scanline, serial four-row strips, parallel seven/eight/sixteen-row strips, and parallel 31×19 exact dirty tiles. The uneven strip/tile sizes exercise final-block clipping. A delayed sink byte-swaps submitted storage and consumes it only at completion, detecting premature reuse. Entire arena contents and scene hashes must remain unchanged through rendering.

Every preset also experiences a failed submission followed immediately by another scene's admission into the same arena, then deterministic reset/replay. Worker shutdown/restart occurs between scenes. All successful outputs remain exact, unchanged dirty frames transmit no pixels, and guarded strip/arena boundaries remain intact. The [machine-readable receipt](../tests/display/evidence/actual-scenes.json) contains stable compilation source hashes and scoped sanitizer results.

Integration command: add a CMake executable for `tests/display/test_scenes.cpp`, link it to `visions_core`, and register it as `display_scene_qualification` with a generous sanitizer timeout (180 seconds is sufficient for the observed local runs).

The receipt intentionally records its source snapshot. Subsequent edits to `App` and MORPHOGEN appeared after that compilation; the recorded run is valid for its pinned sources, while final-head CI must rerun the integration test. Do not silently relabel that earlier receipt as final-head coverage.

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

The evaluator now prefixes commands with request identifiers and correlates status/begin receipts, closing the stale-status acknowledgment issue. At this follow-up snapshot the authoritative benchmark-setting comparison, telemetry-drop delta validation and additional pixel/transfer counters remain open items in the physical-capture section above. The principal is editing these paths; re-read the final sources before treating this snapshot as their final state.

The display timing audit also tightened `max_service_gap_us` to measure callback start-to-start intervals, including a preceding callback's cost. Measuring completion-to-start would understate acquisition spacing when a service callback itself was slow. A deterministic 1 ms callback fixture now verifies this independently of render and transfer costs. The field name and target integration remain unchanged; it still excludes gaps between separate frames.
