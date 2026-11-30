# Target kernel-runner review

Review date: 2026-11-30. This source review covers the target `kernels N` integration at commit `0c50059`, with the mathematical suite containing 17 cases and 11 numerical checks. No hardware was flashed or exercised. Physical timing, stack margin, UART behavior and owner visual acceptance remain **NOT-RUN**. The principal owns target integration changes; this document records findings and their closure conditions.

The subsequent exact column-cache, RGB565 byte-order and rounded color-blend comparisons expand the current suite to **23 cases and 14 gates**, without increasing its arena allocation. The acceptance contract below refers to that expanded suite; the original source hashes at the end identify the initial integration reviewed. Findings in the first table describe the initial checkpoint. The closure review below records the later integrated implementation.

## Findings for integration

| Priority | Finding and consequence | Suggested closure |
|---|---|---|
| High for isolated timing | `drainTelemetry()` drains the application ring into `HardwareSerial`; it does not establish that the UART driver and physical transmitter are idle. The target enables a 1,024-byte TX buffer. The previous case's result/sample output can therefore still be transmitting during subsequent warmups and early timed samples. Printing is outside the timed callback, but UART interrupt activity is not necessarily outside it. | Establish and verify a driver-level TX-completion barrier before the measured cohort, outside its timers, or explicitly label the cohort as having uncontrolled concurrent UART transmission. Do not infer physical completion from `Telemetry::empty()`. Retain any timeout as a failed capture. |
| Medium for delivery | The Windows-friendly evaluator currently validates frame benchmarks, but has no `kernels` capture/validation path. A terminal log alone does not establish a complete matched kernel cohort. | Add a finite capture that binds the request/source/board receipt, validates all expected checks and cases, reconciles every chronological sample with median/p95/max, and rejects missing, duplicate or malformed records. Preserve the raw stream alongside the parsed result. |
| Medium for lifecycle reporting | `runKernels()` ignores the return from the final `select(old_index, old_preset, old_seed)`. The earlier `kernels_end.pass` describes numerical/timing completion, even if scene recreation later fails. The main loop safely sees a null scene, but a reader may mistake the kernel pass for complete recovery. | Report scene restoration separately and check the result. If restoration fails, retain the benchmark data and enter the existing explicit application error state. |
| Medium for interaction contract | The kernel command is synchronous. Its yield callback services TX and delays, but does not poll serial input or touch. `stop` is queued until the suite and its output complete; the display remains on the previous image during this interval. | Document a finite, deliberately paused laboratory mode. If cancellation is required, add a bounded callback that recognizes cancellation without allowing scene mutation while the arena is reclaimed. Do not call the general command dispatcher recursively from this callback. |
| Medium for evidence | `kernels_begin` identifies the source and 1 µs clock, but omits executing core, sampler state, task priority and the fact that display/simulation are inactive. The numerical suite itself does not measure CPU occupancy. | Bind the run to a full status receipt and include actual task/core context plus the idle-display cohort description. Preserve compiler/build pins in the candidate manifest. Do not interpret wall time as CPU cycles or as concurrent rendering performance. |
| Low for evidence | The emitted `telemetry_drops` is a lifetime count. A nonzero old count need not mean this kernel run lost data; an increase does. | Capture the count before and after the run and validate its delta, together with exact record completeness. |

### UART evidence and API distinction

The pinned Arduino framework implements `HardwareSerial::availableForWrite()` by querying UART capacity, and `HardwareSerial::write()` by queueing through `uart_write_bytes`. The application ring removes data as soon as `Serial.write` accepts it. That is sufficient for bounded application backpressure, but it is a separate event from physical transmission completion. At 115,200 baud with 8N1 framing, transmitting 1,024 bytes takes approximately 88.9 ms; this is a line-rate calculation, not an observed backlog.

The installed framework's `HardwareSerial::flush()` is TX-only and delegates to `uartFlushTxOnly`; the latter waits for hardware TX idle. The IDF `uart_flush()` function has a different meaning: it discards received bytes. A closure must use the correct layer and verify software-driver completion as well as hardware idle. The installed IDF header exposes `uart_wait_tx_done`; its pinned implementation and timeout behavior should be checked before selecting the final barrier. An RX-discard operation is not a timing barrier.

### Resolved barrier analysis against the pinned SDK

The installed version headers identify Arduino **2.0.17** and IDF **4.4.7**. The [IDF v4.4.7 driver source](https://github.com/espressif/esp-idf/blob/38eeba213aa695aabfd6d89aa9f5078dbe5a94c3/components/driver/uart.c) was retrieved by the tag and then by its resolved commit; both byte streams match. The installed `libdriver.a` member `uart.c.obj` was independently disassembled. Its control flow confirms the relevant source behavior; [uart-barrier-audit.json](../tests/kernels/evidence/uart-barrier-audit.json) records the source and binary identities.

**`uart_wait_tx_done()` alone does not prove that a buffered software TX ring is empty in this version.** It takes the TX mutex, clears an old completion notification, delays 2 µs to account for hardware status latency, and returns success when FIFO/FSM state is idle. Otherwise it enables TX_DONE and waits on the completion semaphore with a remaining tick budget. There is no ring-buffer occupancy query or `tx_len_tot` gate on the early success path. The corresponding installed object returns success after the hardware status loads at offsets `0x104`–`0x143`; it does not load the TX-buffer-size/current-item counters there.

The buffered `uart_tx_all()` path enqueues descriptor/data items and enables the TX-empty interrupt. The interrupt handler subsequently consumes the ring into the FIFO. Usual interrupt service makes this work in ordinary operation, but the wait function's early success path does not itself rule out queued data that has not reached the FIFO. Treating that path as a complete software-queue proof would be stronger than the implemented contract.

The capacity query does not supply the missing proof: `uart_get_tx_buffer_free_size()` subtracts the active item's remaining count from configured buffer size. It does not account for every queued descriptor/data item. Installed disassembly shows only those two loads and a subtraction. Consequently buffered `Serial.availableForWrite()` can also overstate total driver-ring capacity; a subsequent `uart_write_bytes()` can wait for ring space despite the application's nominally bounded service amount.

The recommended integration is therefore concrete and small:

1. Configure `Serial.setTxBufferSize(0)` before `Serial.begin()`. Retain the application's existing 4,096-byte telemetry ring.
2. Drain that application ring with a finite deadline. With the driver TX ring disabled, `availableForWrite()` falls back to hardware FIFO capacity, and accepted writes place their bytes into that FIFO before returning. Preserve one application TX writer during the benchmark.
3. Call `uart_wait_tx_done(UART_NUM_0, finite_timeout_ticks)` outside the measured intervals and require `ESP_OK`. With no driver TX ring, this barrier covers the remaining FIFO/transmitter state. Do not emit another receipt between the successful barrier and the measured cohort.
4. Mark the run invalid if either drain deadline or hardware-completion wait fails. Do not hide a timeout by altering timestamps. A bounded wait of 100 ms is comfortably above the approximately 11.1 ms line-rate time of a full 128-byte FIFO at 115,200 baud; physical operation still needs owner confirmation.

This removes the unobservable driver queue from the proof, also removes its SRAM reservation, and keeps application telemetry buffering. It does not establish that unrelated system interrupts disappear from a benchmark; FreeRTOS ticks, the enabled CPU sampler and any deliberately enabled services remain part of its reported wall-time context. An Arduino `flush()` busy loop has no explicit deadline and is not the selected bounded barrier.

## Confirmed behavior

The command executes between completed calls to `Pipeline::present()`. That presenter joins row work and drains its final transfer before returning. Consequently no active render worker or DMA submission retains the scene when `App::release()` deletes it and resets the arena. The common arena is then reused for the laboratory's 56,080 bytes, with no extra full-screen buffer allocation.

The timer callback reads `esp_timer_get_time()` and multiplies its nonnegative microsecond count by 1,000 into a `uint64_t`. Its unit conversion is correct. Output must still be interpreted at **1,000 ns resolution**; small cases can legitimately quantize to zero. The runner checks for a backward clock before subtraction. It reports chronological raw observations, the upper middle sample for an even-sized cohort, nearest-rank p95, and maximum. All values are wall-clock durations, including preemption and timer-call overhead.

Input resets, numerical checks, output hashes, result printing and the explicit yield callback are outside measured intervals. Four warmups precede each case. The packed Life cohort evolves native bit-plane state; packing and unpacking are excluded and the receipt says so. The two particle layouts reset identical coordinates and velocities before every iteration. The spatial-field comparison includes preparing the strip's separable axes, so it should not be relabeled as an entire-frame workload with reusable axes.

The `raw_ns` pointer is consumed synchronously inside the result callback, satisfying its callback-lifetime contract. The numerical reporting callback substitutes JSON `null` for a nonfinite observed value. The present limits are finite. The suite stops before performance measurement if any numerical gate fails.

Gesture cancellation clears queued UI actions before and after the laboratory and requires a release before accepting a new gesture. `select()` resets simulation timing debt and invalidates the display pipeline. Restoring the selection **reinitializes its deterministic seed**: it does not restore the old evolving field or frame counter. Preset, seed, normalized controls and pause state are reinstated; palette/HUD remain application settings. Documentation should state this reset explicitly.

The two 101-element `uint64_t` timing arrays occupy 1,616 bytes together. A result callback's 1,536-byte formatting buffer and ordinary call frames can be live on the same task stack. The final status already reports task high-water marks; actual classic hardware must establish their remaining margin. Native arena accounting does not establish target stack sufficiency.

## Capture acceptance contract

A complete run should preserve the following data and conditions:

1. The identified classic-CYD status, source SHA, dependency/build manifest, clocks, actual core/task context and a correlated `kernels_begin` with requested repetitions in 3–101.
2. All 14 named numerical checks, each successful with finite values where required. A workspace or monotonic-clock failure is a failed run, not a partial performance cohort.
3. Exactly one result for each of the 23 declared case identifiers, with the intended workload, work-unit count, approximation contract and repetition count.
4. Exactly `N` samples per case, ordered by indices 0 through `N−1`, with nonnegative integer nanoseconds and the declared 1,000 ns timer quantization. Recomputed median, nearest-rank p95 and maximum must match the result.
5. A successful correlated end receipt, unchanged telemetry-loss count during the run, and a separate successful scene-restoration receipt. Keep the raw log even on failure.

Host and target hashes need not agree for floating-point approximations across compiler/libm implementations. Exact integer alternatives within one target run should be compared under their declared representation; the packed Life hash is over packed bytes and is therefore not directly the same hash as byte-state Life. Their numerical gate unpacks outside timing before comparison. AoS and SoA hashes also encode different layouts; their equality is established by the explicit coordinate comparison, not by equating those hashes.

## Integration closure review

The later implementation in `src/platform/esp32/main.cpp` disables the driver's software TX buffer before starting Serial, retains the bounded application ring, and performs a finite application drain followed by `uart_wait_tx_done`. The application drain and driver completion each have a one-second budget. It checks the barrier before releasing the scene, after the begin receipt, and after every numerical/result/sample output batch. There is no new telemetry between a successful final barrier and the next measured cohort. This closes the source-level queue ambiguity identified above; physical UART completion and interrupt behavior still require owner observation.

The kernel callbacks now retain a shared completion flag, report numerical and UART success separately, and reject overall success when serial input arrived during the finite laboratory mode. Begin records identify core, priority, CPU-sampler state, inactive simulation/display and the zero-byte driver TX queue. The end record is followed by a separate checked `kernels_restore` result; reinitialization failure enters the application error state. The physical-evaluation guide describes the temporary suspension of touch, delayed processing of `stop`, and deterministic history reset.

The evaluator's `kernels` command now validates the fixed **23-case / 14-gate** set, all chronological observations, microsecond clock quantization, independently recomputed median/p95/maximum, source/board identity and unchanged loss counts. A passing capture additionally requires a successful restoration receipt and healthy post-run status. These are executable capture checks, separate from the target numerical tests.

Two evidence distinctions remain in the inspected evaluator and should be preserved when interpreting a capture. Work-unit counts are checked for positive integers and comparison descriptions for presence, rather than against a second complete per-case schema. A numerical or timing validation failure exits before awaiting restoration, so a failed capture does not establish whether subsequent scene restoration succeeded. Neither path can turn a failed numerical campaign into a passing capture; the latter constrains recovery evidence. The raw stream and failed receipt remain available. Restoration request correlation is enforced by `Link.until()`, whose default correlated mode accepts only the current request ID; it does not require another local comparison in `capture_kernels()`.

The retained packed RGB565 swap and blend candidates now each receive a direct per-pixel comparison outside timing. Matching hashes are supplementary and do not replace the independent equality gate. The shared byte-order routines remain display-owned; the display adapter retains its scalar baseline pending physical comparison.

This is a source-level closure, not a physical qualification claim. [The follow-up source receipt](../tests/kernels/evidence/kernel-integration-review.json) identifies the later files inspected. The initial source identities below are retained as historical review evidence; later integrated CI and owner capture must identify their own exact source revisions.

## Reviewed source snapshot

Hashes below identify the files actually inspected. They are not assertions that a later integrated source still has an open finding.

| File | SHA-256 |
|---|---|
| `src/platform/esp32/main.cpp` | `a7616f122b1425ffd3b1fbf44da1f3574900a81d1aae66665478a31ff2e86003` |
| `src/platform/esp32/telemetry.h` | `17b2f5d56903dcaa1a2d06a334d252961cc89849c58137efe42723a73a9a7bec` |
| `src/platform/esp32/profiler.cpp` | `5518a4499628f3e760f9a66cc05a7b7674227f7495da407dcb17160a30d3481e` |
| `src/kernels/benchmark.cpp` | `082b3df48e1eac5bf685817fb090ba07d1bdb4a6d18740b97524fcb1e224758e` |
| `include/visions/kernels/benchmark.h` | `f8be1bd81dc51618be59f1216669e11f238a9979b078c556fc71cacb6870b9d4` |
| `src/app/app.cpp` | `fb1db7eb616e67352f49524ec7991e75e7b480f53b2724d184b6634d56b931a2` |
| `tools/evaluate.py` | `e0e7b4781debf95f113e9111bc4dadaf684266571c2d52a471285db24f4568ec` |
| Framework `cores/esp32/HardwareSerial.cpp` | `a821505ba8adaa303ec771e881a794808f3814e26c5a63fae0da11431c75c7a9` |
| Framework `cores/esp32/esp32-hal-uart.c` | `f6d0bad5ac7dd6fb343a8f0ec0450610014bef456eb1e08ba8d0ed6beb278be9` |
| Framework classic `driver/uart.h` | `a26e896eee98ec017ed5fb8f8cc7403e67cca2b78067ba4ae5b9463e2c36226a` |

The framework files are primary installed dependency sources under `.platformio/packages/framework-arduinoespressif32`. No donor code was imported during this review.
