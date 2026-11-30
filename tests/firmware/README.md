# Actual firmware source qualification

This harness compiles and executes the production `src/platform/esp32/main.cpp`
state machine on a native host. Its `board.h` and `telemetry.h` dependencies and
the actual `src/display/esp32.cpp` adapter also execute unchanged. The test
translation unit includes `main.cpp` directly, which makes its internal state
observable without adding a test hook to production firmware.

**This is source-level software qualification. Physical CYD qualification is
NOT-RUN.** Synthetic timing, chip identity, heap counters and LCD memory must
never be interpreted as measurements from an ESP32 or a panel.

## Coverage

| Scenario | Executed production behaviour |
|---|---|
| `normal` | Board construction and setup; framed serial configuration; worker admission failures; invalid command and incompatible configuration rejection; warmup, collection, dump and finish; benchmark cancellation; gesture lifecycle; model selection; mathematical benchmark protocol and restoration |
| `lcd-fail` | LCD initialization failure; correlated nonready status with its persistent failure reason; help/stop availability; rejection of application-mutating commands |
| `heap-fail` | Capability-allocation failure during startup, including the same diagnostic/rejection contract and cleanup of successful sibling allocations |
| `touch-fail` | Touch initialization failure while standalone simulation and presentation continue |

The normal run compares complete final LCD-model images and post-window software
frame hashes across serial strips, parallel strips, continuous-window transport,
blocking scanlines and independent parallel simulation. These runs use matching
MORPHOGEN seeds, parameters and update counts. KALEIDO additionally exercises the
actual application damage tracker, with exact full-versus-partial output and
lower accepted pixel counts. A paused unchanged damaged frame transmits no
pixels.

During an induced UART stall, the real telemetry ring fills and sample dumping
must retry without losing samples, incrementing its discard count or advancing
the simulation. After small-capacity writes resume, every indexed sample and the
complete finish batch must arrive. Request identifiers remain associated with
the original benchmark even when a status command is received during collection.
An injected delay after collection must not change the saved CPU interval; the
post-window software hash must issue no extra LCD submission.

Gesture tests execute the actual target queue consumer and touchscreen
coordinate mapping. They check a touch-driven transition that flushes queued
events, serial selection with stale events, a held contact spanning a transition,
and an invalid acquisition between valid press/release samples. Tests stop
benchmarks in warmup, collection and dump, preserving the preceding pause state.

The kernel-lab command executes the complete current portable benchmark suite,
checks emitted case/check/sample counts and restores scene, model, preset,
parameters, palette, seed, pause, HUD and compute configuration. Scene history
resets to its seed as documented. Restoration is exercised from both FP32
MORPHOGEN and first-order FLUID. The default/Q15 and default/MacCormack aliases
must produce matching witnesses; corrected and first-order FLUID must retain
their distinct witnesses. Both FLUID models also match exact state/frame witnesses when the actual target worker is enabled for simulation. Wrong-scene model choices reject without replacing
the scene, and first-order selection survives preset changes and reset.
A failed UART completion barrier must enter a nonready diagnostic state before
releasing the healthy scene, retain its failure reason in status, and reject
further scene-mutating commands.

The refreshed 18-scene-registry normal run checks **629 JSON records**, including
15 completed graphical windows, three cancelled windows and two full kernel-lab
invocations. Each kernel invocation retains the same 23 cases and 14 numerical
checks. These are source/protocol counts, not physical performance results.

## Narrow external boundaries

| Boundary | Deliberate test behaviour | What this cannot prove |
|---|---|---|
| Arduino setup/GPIO and SPI configuration | Records requested pins, rotation, clock and serial configuration | Electrical correctness, controller orientation or usable SPI frequency |
| XPT2046 acquisition | Supplies explicit contact/raw coordinate samples to the real board mapping | Physical calibration, noise, pressure behaviour or contact latency |
| LovyanGFX | Reuses the display tests' borrowed-buffer model; pixels are consumed only at `waitDMA`, and only the caller may submit | Actual LovyanGFX internals, DMA descriptors, bus throughput, scanout or tearing |
| FreeRTOS task/semaphore API | Reuses a persistent host thread and mutex/condition-variable handshakes; admission failures are injectable | ESP32 task priorities, scheduler timing, ISR behaviour or stack high-water headroom |
| Clock and CPU sampler API | Deterministic software counter and deterministic tick snapshots | Execution speed, occupancy, jitter or hardware sampler correctness |
| Capability allocator | Tracks its own allocations and can fail a selected call | ESP32 SRAM fragmentation, allocator metadata, C++ object sizes or driver/RTOS overhead |
| UART | Bounded accepted writes, byte capture and an explicit completion-barrier result | Physical baud rate, FIFO timing, USB bridge behaviour or host serial loss |

The actual profiler has a separate source-level concurrency test and a pinned
Xtensa/IRAM audit under `tests/display`; this harness intentionally doubles that
API. The target firmware build remains the check of actual Arduino, FreeRTOS and
LovyanGFX types/linkage. Owner evaluation remains the check of physical behaviour.

The hardware doubles are intentionally small and include no simulator event
engine. A source assertion proves only the behaviour it observes. Normal
production execution still has failure modes that these doubles cannot induce,
including internal driver allocation or transmission failures not exposed by
the chosen LovyanGFX API.

## Reproduction

The root CMake project builds `firmware_source_tests` and registers all four
scenarios. On a GCC/Clang host:

```sh
cmake -S . -B build-firmware-model -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DVISIONS_SANITIZERS=ON
cmake --build build-firmware-model --target firmware_source_tests
ctest --test-dir build-firmware-model -R '^firmware_source_' --output-on-failure
```

The same tests are registered for the Windows native build. ASan/UBSan are used
where supported. ThreadSanitizer requires a separate build without ASan; the
scoped local receipt records the exact compiler command and environment used.
Local leak detection is disabled only where the execution environment prevents
LeakSanitizer from operating. This does not qualify leak freedom; the harness
also checks that its explicitly tracked capability allocations, worker tasks and
semaphores are released.

To execute one scenario and save the complete protocol transcript:

```sh
build-firmware-model/firmware_source_tests normal firmware-model-normal.json
```

The optional second argument is a report path. The report wraps every original
JSON record with an explicit synthetic-source scope and physical `NOT-RUN`
status. Its timing fields are useful for testing protocol and measurement-window
boundaries only. Never feed these reports into a physical-result cohort.

## Integration contract

The executable compiles `test_main.cpp`, `model.cpp`, `rtos_model.cpp` and the
production `src/display/esp32.cpp`, links `visions_core`, and places
`tests/firmware` before `tests/display/esp32_mock` in its include search path.
It defines `ARDUINO=1`, `ARDUINO_ARCH_ESP32=1`, `VISIONS_LCD_HZ=40000000` and
`VISIONS_DEFAULT_STRIP_ROWS=8`. Do not compile `main.cpp` a second time or link
the production profiler into this harness.

The local evidence records compiler invocations and SHA-256 fingerprints of all
relevant production and harness sources. A receipt describes that source
snapshot; later changes require the registered tests to run again. Hosted CI
reports provide the corresponding integration-head confirmation.
