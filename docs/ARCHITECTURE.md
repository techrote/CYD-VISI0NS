# Standalone visual instrument

The classic ESP32 is the runtime target. The instrument uses the two physical SPI peripherals independently: ILI9341 display on SPI2 at 40 MHz, XPT2046 acquisition on VSPI at the touch library's 2 MHz setting. The LCD is 320×240 landscape with rotation 5; backlight is GPIO21. No audio, network service, external processor or PSRAM dependency is initialized by application code.

## Scene contract and ownership

`include/visions/scene.h` exposes lifecycle, a deterministic fixed-step update and a const RGB565 span renderer. Each scene chooses its own algorithm and representation. A scene may have no image surface, a low-resolution indexed field, packed states, particles, geometry commands or persistent RGB565 history. The interface only specifies the final pixels and ownership boundary.

An arena supplies trivial persistent arrays at initialization. Every specimen advertises an upper bound and checks allocation failures. The target allocates the largest registered bound once, then reuses it across transitions. The active scene object is small and separately allocated with nothrow new. Update/render do not allocate. Admission failures preserve the old scene when detected before release; unexpected initialization failure leaves an explicit empty/error state rather than a pointer into reused storage.

All rendering reads one immutable scene/palette/parameter snapshot. The primary task updates simulation and handles commands only between complete presentations. The optional core-0 worker renders disjoint rows, returns before the span call completes and never submits display work. Each presentation drains the last DMA transfer before scene, palette or arena changes. Input acquisition during rendering only enqueues observations.

`ComputeExecutor` gives suitable scenes an optional synchronous row operation. MORPHOGEN splits each chemical microstep, RETICULUM splits trail diffusion, and FLUID partitions advection and every pressure iteration over immutable source arrays and disjoint destination rows. Each operation joins before buffer exchange or subsequent work. Ordered particles, forcing and initialization retain their serial order. `compute` and render `parallel` independently select the same persistent worker; they do not create two tasks or extra image buffers. Engines with no useful row decomposition retain their own update model. Serial/parallel integration checks compare state and rendered pixels through parameter, preset and lifecycle changes.

MORPHOGEN additionally exposes a complete rolling-row FP32 model alongside its default rounded Q15 implementation. The application preserves that model through preset/reset and laboratory reconstruction, records it in status/capture receipts and returns to the default when changing specimens. FP32's dependent scratch-row update remains serial; its immutable raster still supports parallel rendering. The two implementations use the same 84,672-byte arena and 112×84 resolution. Their numerical trajectories are compared against a double reference, with exact replay required within each selected implementation.

FLUID uses an independent 64×48 staggered velocity/pressure domain, weighted-Jacobi projection and byte dye transport. The corrected MacCormack and retained first-order models use the same 79,872-byte arena. Dead velocity work planes supply pressure and dye scratch at different phases; no extra framebuffer is introduced. Both models optionally use the existing compute worker, with 25 synchronous row dispatches per corrected update or 24 per first-order update. The admitted pre-dispatch serial implementation remains an independent test reference. Native shared execution is slower in the retained cohort, so serial remains the default pending target comparisons. Their immutable raster can independently use either rendering worker mode. Model selection follows the same lifecycle/preservation rules as MORPHOGEN.

## Independent clocks

Interactive simulation uses 1/60-second model steps, with at most four catch-up steps per presentation. Dropped catch-up steps and wall time clamped beyond 100 ms are separately reported. Rendering/presentation defaults to a 30 FPS cap, which is a scheduling ceiling and not a claimed achieved rate. `cap 0` removes the frame cap while retaining a cooperative RTOS yield.

Finite `bench` windows reset the selected seed and use one fixed model step per presentation, 30 excluded warmups and 1–128 measured presents. This makes workloads comparable across strip widths and worker modes. It is deliberately a different cadence from interactive real-time scheduling. Serial samples are dumped only after collection; CPU tick counters delimit the sampled interval, excluding the dump.

The kernel laboratory reclaims the scene arena, runs numerical gates and matched kernels with caller-provided timing, then reconstructs the prior scene from seed. It preserves separate float/fixed/reference alternatives. It does not promise cross-chip or cross-compiler bit identity for floating-point visual models.

## Resource budgets

| Reservation | Ownership and accounting |
|---|---|
| Scene arena | 84,672 bytes for the current maximum declared scene budget, allocated once in internal byte-capable SRAM; actual used bytes reported per scene |
| Two 320×16 RGB565 buffers | 20,480 actual reserved bytes, allowing 4/8/16-row switching without reallocating; eight-row active payload is 10,240 bytes |
| Benchmark samples | 128 fixed records; retained outside the scene arena |
| UART output | 4,096-byte bounded application ring; driver TX buffering is disabled so fitting writes enter the hardware FIFO |
| Shared compute/render worker | Optional persistent core-0 task, 4,096-byte requested stack plus RTOS overhead; stack high-water reported independently |
| Driver/RTOS | Additional stacks, DMA descriptors, UART/SPI objects and allocator overhead; native scene budgets do not include these |

The optional exact dirty-tile implementation needs a 153,600-byte comparison cache. It is exercised natively and is not admitted by the default target configuration. Damage rectangles need no full-frame cache but require complete changed-pixel knowledge from the caller. The target exposes blocking scanline, pipelined strips, continuous-window streaming and conservative source-owned damage. Its default remains window submission with serial eight-row generation until physical comparisons justify a change.

`PresentationDamage` uses the optional `contentBounds` contract, unions previous/current bounds and forces complete refresh on lifecycle, palette or overlay changes. Unbounded scenes retain full updates; an unchanged paused image can transmit no pixels. A failed uncommitted attempt invalidates history because a partial transfer may have changed the panel. The policy uses fixed rectangle/mask storage, with no colour framebuffer. Streaming and damage are incompatible and are rejected explicitly.

## Interaction

A scene transition initializes its geometry and any initial simulation warmup synchronously. These bounded warmups include MORPHOGEN's 180 chemical microsteps, ASHFIRE's 100 propagation steps, RETICULUM's 80 initial steps and FEEDBACK's 42 initial transformations. The optional compute worker does not accelerate initialization. Touch and serial commands are not serviced inside an initializer; `transition_us` includes that cost. Native lifecycle checks cover completion and resource admission, while physical transition latency and watchdog headroom remain NOT-RUN.

A tap reveals the compact overlay. Left/right header arrows select scenes, the centre header cycles presets, and bottom controls change palette, pause/play, reset and hide. A drag through the visual area controls the named X/Y parameters. A stationary hold toggles pause; BOOT toggles the overlay after debounce. Invalid acquisition is not a release. Benchmark transitions discard queued gestures and require an observed release before rearming touch.

The initial calibration maps XPT rotation-0 raw coordinates 200–3900 using the inherited landscape orientation. This is a starting configuration for the named board, not a measured calibration of every CYD variant. The physical guide requires checking corners, direction and touch feel.

## Measurement limits

Frame statistics distinguish simulation, raster wall time, per-core render work, worker join, composition, comparison, submission, explicit DMA waiting and full software present completion. Main/worker work overlaps. Explicit DMA waiting is not total transfer duration. Software present completion is not LCD scanout, vertical synchronisation or contact-to-photon latency.

CPU occupancy uses registered RTOS tick callbacks and current-task-versus-idle attribution. It is sampled scheduling evidence, not a cycle-exact CPU meter; interrupts and sampling aliasing remain limitations. Largest available internal block is separate from total free heap. A successful build does not establish available heap on a particular powered board.

The unbuffered UART configuration closes a source-audited measurement problem: the pinned driver's buffered `availableForWrite()` and hardware-idle check cannot establish total software-ring emptiness. The application drains its own ring and uses bounded `uart_wait_tx_done` before a timed cohort, outside its measured interval. Kernel output is drained through that barrier after each case. Unexpected commands invalidate a finite frame cohort; pending input or a failed UART barrier invalidates a kernel cohort. Kernel numerical success and successful scene reconstruction have separate receipts.

Interactive touch receipts report maximum acquisition spacing, acquisition cost, event queue delay and queue occupancy. These are software observations, with intentional laboratory pauses excluded from the acquisition-spacing cohort. They do not establish physical contact-to-photon latency.

Native and firmware binaries carry a build-identity marker containing the source revision and clean/dirty state. Packaging rejects a stale marker even if the surrounding checkout was committed afterward. CI's firmware rebuild gate compares application, ELF, partition, bootloader and OTA-selection seed bytes from an independent checkout path. Compiler path mappings and commit-derived `SOURCE_DATE_EPOCH` keep checkout location and wall-clock compilation time out of the intended reproducible inputs. The final ELF must place the CPU sampler's callback code and counters in internal instruction/data memory before packaging succeeds.

The underlying display library can allocate DMA descriptors lazily and does not expose a transfer-error return through this API. Warmups exercise selected strip sizes before timed samples. Project-level no-allocation checks do not claim that every dependency allocates nothing or that unreported physical SPI faults are detectable in software.

Distribution qualification binds its evidence to actual files. The Windows wrapper hashes the executable before and after its identity query and real GDI smoke run, then binds the captured bitmap and native receipt to those bytes. Packaging checks those bindings and all five firmware rebuild hash/size/equality records against the files copied. Local dirty execution remains useful for development, but a local unqualified package cannot enter the combined owner evaluator.
