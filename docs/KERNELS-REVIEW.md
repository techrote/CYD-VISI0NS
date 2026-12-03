# Target kernel-runner review

Review date: 2026-11-30. This source review covers the target `kernels N` integration at commit `0c50059`, with the mathematical suite containing 17 cases and 11 numerical checks. No hardware was flashed or exercised. Physical timing, stack margin, UART behavior and owner visual acceptance remain **NOT-RUN**. The principal owns target integration changes; this document records findings and their closure conditions.

The subsequent exact column-cache, RGB565 byte-order and rounded color-blend comparisons expand the current suite to **23 cases and 14 gates** within its existing arena reservation. The later timing-array relocation changes the used payload from 56,080 to 57,696 bytes. The acceptance contract below refers to that expanded suite; the original source hashes at the end identify the initial integration reviewed. Findings in the first table describe the initial checkpoint. The closure review below records the later integrated implementation.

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

The command executes between completed calls to `Pipeline::present()`. That presenter joins row work and drains its final transfer before returning. Consequently no active render worker or DMA submission retains the scene when `App::release()` deletes it and resets the arena. The common arena is then reused for the laboratory, with no extra full-screen buffer allocation. The original aligned payload was 56,080 bytes; the timing-array relocation below raises it to 57,696 within the unchanged reservation.

The timer callback reads `esp_timer_get_time()` and multiplies its nonnegative microsecond count by 1,000 into a `uint64_t`. Its unit conversion is correct. Output must still be interpreted at **1,000 ns resolution**; small cases can legitimately quantize to zero. The runner checks for a backward clock before subtraction. It reports chronological raw observations, the upper middle sample for an even-sized cohort, nearest-rank p95, and maximum. All values are wall-clock durations, including preemption and timer-call overhead.

Input resets, numerical checks, output hashes, result printing and the explicit yield callback are outside measured intervals. Four warmups precede each case. The packed Life cohort evolves native bit-plane state; packing and unpacking are excluded and the receipt says so. The two particle layouts reset identical coordinates and velocities before every iteration. The spatial-field comparison includes preparing the strip's separable axes, so it should not be relabeled as an entire-frame workload with reusable axes.

The `raw_ns` pointer is consumed synchronously inside the result callback, satisfying its callback-lifetime contract. The numerical reporting callback substitutes JSON `null` for a nonfinite observed value. The present limits are finite. The suite stops before performance measurement if any numerical gate fails.

Gesture cancellation clears queued UI actions before and after the laboratory and requires a release before accepting a new gesture. `select()` resets simulation timing debt and invalidates the display pipeline. Restoring the selection **reinitializes its deterministic seed**: it does not restore the old evolving field or frame counter. Preset, seed, normalized controls and pause state are reinstated; palette/HUD remain application settings. Documentation should state this reset explicitly.

The original two 101-element `uint64_t` timing arrays occupied 1,616 stack bytes together. A result callback's 1,536-byte formatting buffer and ordinary call frames can be live on the same task stack. This motivated the later relocation below. The final status reports task high-water marks; actual classic hardware must establish their remaining margin. Native arena accounting does not establish target stack sufficiency.

A separate GCC 8.4.0 classic-Xtensa `-O2 -fno-fast-math -ffp-contract=off -fstack-usage` compilation originally reported a **1,856-byte static frame** for `runBenchmark`, including its local timing arrays and other locals. The dispatcher frame was 64 bytes; the separable field frame was 48 bytes. The same compiler reported 48 bytes for INTERFERENCE's cached `renderSpan` and 96 bytes for FRACTAL's two-cache renderer. These are individual function frames, not complete call-chain or interrupt-inclusive stack bounds. In particular, library transcendental calls, recursive sorting, caller telemetry and RTOS context must be accounted separately; hardware high-water observations remain necessary.

### Timing-array relocation closure

The display workstream's broader task-stack audit identified the benchmark's nested telemetry path as a useful target for reduction. Both 101-entry timing arrays now belong to `Workspace` in the already-reclaimed arena. Allocation and zeroing complete before numerical checks, warmups or clock reads. The aligned arena payload rises by exactly 1,616 bytes to **57,696**, within the existing **65,536-byte reservation** and the application's larger common arena. Workload inputs retain their previous offsets. The raw chronological buffer remains separate from its sorted copy and retains callback lifetime semantics.

The pinned Xtensa compilation now reports a **256-byte `runBenchmark` frame**, an actual compiler-frame reduction of **1,600 bytes**; pointer and alignment changes explain why this is 16 bytes less than the relocated arrays. The named kernel-to-telemetry-to-newlib subtotal falls from 5,184 to 3,584 bytes in the display audit. These remain incomplete static call-chain observations, not physical stack bounds; see the [display review](DISPLAY-REVIEW.md), its [source/linked-ELF comparison](../tests/display/evidence/stack-audit.json) and [original frame evidence](../tests/display/evidence/stack-audit-before.json).

The [source-pinned relocation receipt](../tests/kernels/evidence/timing-arena-qualification.json) records **565 passing kernel checks** under optimized execution and ASan/UBSan/float-cast-overflow. New tests verify arena-backed and aligned callback samples, fixed arena usage at every clock callback, failures at capacities 56,080, 56,887, 56,888 and 57,695, intact bytes beyond each failed capacity, exact 57,696-byte admission and a misaligned input base. Failed admission invokes no timer, warmup, result or yield callback. The suite remains **23 cases /14 gates**; all 23 output fingerprints match the previous source-pinned cohort, and raw-order/upper-median/nearest-rank-p95 behavior remains independently checked.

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

The earlier metadata distinction is now closed: `KERNEL_WORKLOADS` independently fixes all 23 work-unit/workload/equivalence tuples, `KERNEL_LIMITS` fixes all 14 numerical tolerances, and seven exact-layout output-hash groups are checked. The [independent contract review](../tests/kernels/evidence/kernel-contract-review.json) compares every tuple directly with the C++ case table and every limit with the executed runner, and replays both complete successful cohorts in its identified 604-record actual-target-source synthetic-hardware transcript through the evaluator. Packed-versus-byte Life, AoS-versus-SoA particles and bounded float/rotation/field approximations are deliberately excluded from same-hash groups because their output representations or numerical contracts differ. Hash checks remain supplementary to numerical oracles. Inflated limits, wrong work units, altered equivalence descriptions and disagreement within exact-layout groups are rejected by executable owner-tool tests.

The earlier failed-cohort restoration gap is also resolved: after a complete end receipt, the evaluator records any cohort-validation failure, still awaits the correlated restoration and post-status, then preserves the original failure. A fake-link test verifies that successful restoration cannot promote a failed numerical cohort to PASS. Incomplete streams still cannot establish a restoration outcome they never received. Restoration request correlation is enforced by `Link.until()`, whose default correlated mode accepts only the current request ID.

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

## Independent installer, package and linked-artifact audit

This follow-up read the complete owner installation path, packaging/bundling scripts, version generators, independent rebuild tool and CI job sequence. Every device operation in the exercised installer tests was replaced with a fake. No serial device was opened and no physical identification, read or write command was issued. The 20 evaluator/installation unit tests passed. Local checks of the existing firmware and ELF below establish file consistency and placement only.

### Confirmed installation and identity behavior

`checked_installation()` requires a clean 40-character source commit, the classic 4 MiB/no-PSRAM hardware profile, the exact four-image offset list, file lengths/hashes, admitted image regions and the application build marker. The application-only path compares the existing partition table before writing. Both installation modes identify the selected MAC, require detected 4 MiB flash, save and hash a complete 4 MiB backup, identify the MAC again, then write and verify only the selected images. Full installation additionally requires the explicit system-image flag. These are concrete owner CLI actions; package extraction, native launch, capture and build do not invoke them.

The finite tests establish that a different app-only partition layout, incomplete backup, changed identity or missing full-install flag prevents a write. Successful fake runs verify that the backup and WRITING receipt exist before the write call and that verification follows it. They do not establish electrical reliability, USB/serial behavior or flash endurance. The full installation intentionally replaces bootloader, partition and OTA-selection regions; its guide states that previous layouts may become inaccessible.

Native and firmware markers include the short source revision and clean/dirty state. The package tool compares that marker with the checkout identity, preventing a binary built before the most recent commit from acquiring the newer manifest identity merely by being copied. The inspected local firmware still said `VISIONS_BUILD:0397aca107e2:dirty`; attempting an ordinary package from clean commit `0db077d5eaa4b4707ff7491a4793347ef5bce159` correctly rejected that stale/unqualified image before copying a package. This is a negative qualification check, not a failed candidate build.

CI checks out the explicit pull-request head revision for all jobs, uses commit-derived `SOURCE_DATE_EPOCH`, normalizes project/PlatformIO paths and performs an independent-path firmware rebuild. The rebuild receipt compares exact bytes for the application, ELF, partition table, bootloader and OTA-selection seed. The combined bundle requires matching native/firmware source commits and gallery identity, verifies input file manifests and retains the source archive and qualification receipts.

### Follow-up packaging findings

| Priority | Finding in inspected source | Concrete closure |
|---|---|---|
| Medium for retained evidence | `package.py` accepts a rebuild proof when its source and top-level pass match, but does not compare that proof's recorded reference SHA-256/size for each of the five files with the files being packaged. The current CI creates the proof immediately before packaging, which narrows the practical risk, but the retained proof is not independently bound to those delivered bytes by the packager. | Require all five named records, both matching hashes, exact byte counts and equality flags; compare their reference hashes/sizes with the current build outputs before admitting the proof. This also prevents a stale ELF/partition from being paired with a newer application under one source label. |
| Low for retained evidence | The Windows execution proof records source, painting/input checks and a frame hash, but not the executable's SHA-256. The CI sequence executes and packages the same named binary; the receipt itself cannot establish that file binding independently of the job ordering. | Add an executable digest to the execution receipt through the CI/test wrapper and verify it in packaging, or state explicitly that execution-to-file attribution relies on the CI job sequence. |
| Documentation | `source.zip` contains committed files without Git metadata. The PlatformIO version hook deliberately labels such a build `source-archive:dirty` with epoch zero; CMake labels it unversioned/dirty. It can compile, but it is not the same identity or byte-reproducibility cohort as the clean Git checkout. | Tell owners who need an independently qualified rebuild to clone and check out the manifest's full commit. Treat the included archive as corresponding review/build source unless a separately validated archive identity mechanism is added. |

These were source-level evidence findings, without an observed mismatched hosted package, defective flash image or physical installation failure. The first two are closed by the implementation below; the archive identity distinction remains explicit.

### Proof-binding implementation and validation

`package.py` now requires the exact five-file rebuild record set, positive integer lengths, matching valid reference/rebuild SHA-256 values, and true per-file equality flags. It compares every record with the actual inputs and repeats validation against the copied output files before writing the package manifest. The packaged ELF supplies resource accounting, so reporting and proof validation refer to the same delivered file.

`tools/qualify_window.py` hashes the EXE before querying its `list` identity and running its real `window-smoke` command, then hashes it again after execution. It requires the native receipt's source to match `list`, checks drawing/input success and BMP completeness, and binds the EXE, BMP and original native receipt by exact byte count and SHA-256. The original receipt is preserved as `.bmp.raw.json`; the augmented `.bmp.json` contains those bindings. Each invocation uses a fresh private output directory and invalidates any old passing receipt first, so a failed command cannot reuse an earlier capture. Current failure diagnostics are retained with an explicit failed wrapper result.

The packager validates that augmented proof against both the incoming and copied EXE/capture/raw receipt, including the unchanged before/after executable digest and the declared source state. Default native/firmware packaging now requires its corresponding proof. `--allow-dirty` explicitly permits an unqualified local package and records `local_unqualified: true`; it does not invent a successful rebuild or Windows execution. Dirty Windows test execution likewise requires an explicit local flag. The combined owner bundle rejects dirty or explicitly unqualified packages.

Reproduce the Windows execution wrapper with:

```text
python tools/qualify_window.py --exe build/Release/visions.exe --out build/windows-window.bmp
```

The complete Python suite passed **41 tests** after these changes, including all five missing/changed firmware files, same-length corruption, wrong hashes/sizes/equality flags, altered EXE/BMP/raw receipt, inconsistent drawing/source results, timeout/failure retention, stale output rejection, normal/local package paths, and corruption introduced during package copying. These tests use deliberately non-executable/non-flashable files and fake native subprocesses. The actual previous hosted BMP and original receipt also pass the stricter format checks. Execution of the new wrapper on Windows remains the independent hosted Windows gate; these Python tests do not simulate a physical GDI pass.

### Inspected image and ELF constraints

The read-only inspection decoded the installed esptool package's documented header/segment/checksum structures and compared the application's embedded ELF hash with the actual ELF. Both application and bootloader have valid segment XOR checksums and appended SHA-256 digests, classic chip ID 0, DIO mode and the 4 MiB/40 MHz header value `0x20`. The partition table's MD5 is valid and its decoded entries match `partitions.csv`, including the 3 MiB application region at `0x10000`.

| Artifact or accounting item | Observed value for this local snapshot |
|---|---|
| Application image | 502,224 bytes; fits its 3,145,728-byte region |
| Application SHA-256 | `ffdd20b7fccb998795fe440572bd1ecf80437cd4eb4f610cdca7fb1a9c1b1b29` |
| Matching ELF SHA-256 | `7eb948efec341fb50116a72bb63d2d9dedb782d6aad5741d8d130638ef332975` |
| ELF architecture | Little-endian `EM_XTENSA` |
| Static DRAM | 40,732 bytes in `.dram0.data` plus `.dram0.bss` |
| RTC retained data | 16 bytes in `.rtc_noinit` |
| Allocated IRAM sections | 62,327 bytes including vectors and the end marker; the serialized load segment includes one padding byte |
| Scene arena, additional dynamic allocation | Current maximum 84,672 internal byte-capable bytes |
| Display strips, additional dynamic allocation | Two 320×16 RGB565 buffers, 20,480 internal DMA-capable bytes reserved |
| Optional shared worker | 4,096 requested stack bytes plus task/semaphore/allocator overhead |

The fixed benchmark records and telemetry ring are already included in static DRAM; adding them again would double-count them. Task/driver allocations and allocator overhead are additional. None of the file-level totals establishes available contiguous SRAM, successful scene transitions or stack margin on powered hardware.

All six sampler symbols required by the packager were present in the appropriate internal sections: `tick`, `tick0`, `tick1` and `xTaskGetCurrentTaskHandle` in `.iram0.text`; idle handles and counters in `.dram0.bss`. This confirms placement for the identified ELF. The application requests the large arena with `MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT` and the strips with `MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA`; it does not fall back to external RAM.

The image is explicitly a local dirty-build snapshot and must not be substituted for the source-matched clean CI package. Final delivery needs its own exact artifact hashes and successful independent rebuild receipt.

### Follow-up source identity

| Reviewed file | SHA-256 |
|---|---|
| `tools/package.py` | `0a3a975a1f0a92df60675390015ec2fb848b7c6ff0a598c738b65f2d99d2f593` |
| `tools/bundle.py` | `8c9ba4ee34d1c4140eeab6c90f01ac7c83ad0d029e0c050120736ac84d963db8` |
| `tools/reproducibility.py` | `d1697a148f309057b45d4a294bfd2744e472bd6cf48a8506fa8f3f04a1ac637d` |
| `tools/pio_version.py` | `9743c84d1e5464b7654bbcd58901448c3102fb511bbd783007624929522cdb66` |
| `tools/evaluate.py` | `a170c56ffcf0e0077a12e0c2849171b43c7683713513cb891d55d2184008de09` |
| `cmake/SourceIdentity.cmake` | `f80c705f5c6b6d80b45304a1e151772bf7cb883ad0c70b4d28e52f9568eca34c` |
| `.github/workflows/qualification.yml` | `ffc2bbea3d1815db3b5e625c4588d9dacac6af1199463e1012c5fbb8a537791f` |

Primary binary-format interpretation came from the installed pinned esptool sources: `bin_image.py` SHA-256 `bd150606f530073465c7e98363dc83f02de76121a504ffebadf4370b22140481`, `cmds.py` SHA-256 `3471115b836b24dacb08534d613067c1e2535cb3c312e36e7749d24747939372`, and classic `targets/esp32.py` SHA-256 `32b5e7f8b3e971705f57bb9cdf54e847eefd96e2168baa6120d3643beb224bb5`. The audit used local file decoding rather than issuing any esptool device command.

## Independent FLUID projection review

The kernel workstream independently reviewed `compare_projection.cpp`, the [projection study](../tests/population/PROJECTION-SPECTRUM.md), the production pressure operators and the complete scene's buffer lifetimes. A fresh optimized build reproduces all **40 measurement objects and the complete CSV byte for byte**. The [source-pinned review receipt](../tests/kernels/evidence/projection-independent-review.json) records the scope; no target performance or physical observation is inferred.

Backward face divergence and forward pressure gradient are negative adjoints on the periodic grid. Their composition is the stated nearest-neighbor Laplacian. Weighted Jacobi with weight 2/3 consequently has Fourier error multiplier `q = 1 - lambda/6`, including the negative checkerboard response. Cold gradient inputs retain velocity factor `q^n`; the selected one-quarter aligned warm pressure retains `0.75*q^n`. The constant pressure gauge has no gradient, while uniform velocity has no divergence. The test distinguishes these zero modes and directly checks exact preservation. Its energy nonincrease assertion covers cold and aligned warm inputs; it is not presented as a guarantee for arbitrary previous-frame pressure. The ideal lowest-mode sweep counts were independently recomputed and agree with the documented tables. Exact FP32 checkerboard cancellation is correctly limited to the symmetric fixture.

The proposed coarse storage also has a valid lifetime argument: after velocity advection completes and pointers swap, `next_v_` is unused throughout projection. The corrected dye stage subsequently overwrites the complete plane before reading its prediction. Three buffers at each of 32×24, 16×12 and 8×6 need **3,024 floats /12,096 bytes**, leaving 192 bytes in the existing 3,072-float plane. This establishes room for an experiment, not an implemented multigrid solver. Restriction, prolongation, coarse scaling, pressure-gauge handling, warm starts and visual trajectory effects remain unqualified. The current twenty-sweep solve remains unchanged by this study.

The projection study explicitly defines kinetic energy as `mean((u*u+v*v)/2)`. The scene's existing `FluidMetrics.kinetic_mean` uses `mean(u*u+v*v)`; those absolute values must not be compared without the factor of two. The study's energy ratios are unaffected. The population owner added the explicit distinction to the public metric declaration.

The final cross-workstream audit additionally identified a separate Counter-rotors phase issue: forming an unsigned 32-bit phase and then dividing by three creates a discontinuity when that phase wraps. With seed `0xffffffff`, the first transition moved two rotor coordinates abruptly by 8.14746 and 8.45505 grid cells. This does not affect the pressure study's fixed fixtures.

The integrated correction retains an independent numerator modulo 196,608, initialized from the seed, advances it by 193 after each update and divides by three when sampling the Q16 sine. The identity `floor(N/3) mod 65536 = floor((N mod 196608)/3)` closes both intermediate phase rollover and the eventual 32-bit update-counter rollover. The largest addition is 196,800, so the production step needs only bounded 32-bit addition and one conditional subtraction. Its four-byte scene-object state adds no Arena payload and is included in `stateHash()`.

The [independent phase test](../tests/kernels/test_fluid_phase.cpp) calls the actual production helper for all **196,608 valid states**, checks its complete **196,608-state orbit**, and compares **3,456** additional observations around seed/phase/counter boundaries with a wide-integer oracle. Optimized and ASan/UBSan/float-cast-overflow results agree exactly; [the receipt](../tests/kernels/evidence/fluid-phase-independent-review.json) pins the source and binaries. Every visible phase increment is 64 or 65 codes. Scene initialization, sampling, post-update advance and hash inclusion were inspected separately. The population workstream supplies whole-scene seed-wrap replay and retains the canonical original serial reference unchanged. Original-versus-corrected equality is limited to the unaffected domain; candidate serial-versus-parallel state equality remains required. Kernel-scene rollover evidence elsewhere remains explicitly scoped to the five kernel-owned scenes.
