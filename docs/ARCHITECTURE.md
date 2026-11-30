# Standalone visual instrument

The classic ESP32 is the runtime target. The instrument uses the two physical SPI peripherals independently: ILI9341 display on SPI2 at 40 MHz, XPT2046 acquisition on VSPI at the touch library's 2 MHz setting. The LCD is 320×240 landscape with rotation 5; backlight is GPIO21. No audio, network service, external processor or PSRAM dependency is initialized by application code.

## Scene contract and ownership

`include/visions/scene.h` exposes lifecycle, a deterministic fixed-step update and a const RGB565 span renderer. Each scene chooses its own algorithm and representation. A scene may have no image surface, a low-resolution indexed field, packed states, particles, geometry commands or persistent RGB565 history. The interface only specifies the final pixels and ownership boundary.

An arena supplies trivial persistent arrays at initialization. Every specimen advertises an upper bound and checks allocation failures. The target allocates the largest registered bound once, then reuses it across transitions. The active scene object is small and separately allocated with nothrow new. Update/render do not allocate. Admission failures preserve the old scene when detected before release; unexpected initialization failure leaves an explicit empty/error state rather than a pointer into reused storage.

All rendering reads one immutable scene/palette/parameter snapshot. The primary task updates simulation and handles commands only between complete presentations. The optional core-0 worker renders disjoint rows, returns before the span call completes and never submits display work. Each presentation drains the last DMA transfer before scene, palette or arena changes. Input acquisition during rendering only enqueues observations.

## Independent clocks

Interactive simulation uses 1/60-second model steps, with at most four catch-up steps per presentation. Dropped catch-up steps and wall time clamped beyond 100 ms are separately reported. Rendering/presentation defaults to a 30 FPS cap, which is a scheduling ceiling and not a claimed achieved rate. `cap 0` removes the frame cap while retaining a cooperative RTOS yield.

Finite `bench` windows reset the selected seed and use one fixed model step per presentation, 30 excluded warmups and 1–128 measured presents. This makes workloads comparable across strip widths and worker modes. It is deliberately a different cadence from interactive real-time scheduling. Serial samples are dumped only after collection; CPU tick counters delimit the sampled interval, excluding the dump.

The kernel laboratory reclaims the scene arena, runs numerical gates and matched kernels with caller-provided timing, then reconstructs the prior scene from seed. It preserves separate float/fixed/reference alternatives. It does not promise cross-chip or cross-compiler bit identity for floating-point visual models.

## Resource budgets

| Reservation | Ownership and accounting |
|---|---|
| Scene arena | Maximum declared scene budget, allocated once in internal byte-capable SRAM; actual used bytes reported per scene |
| Two 320×16 RGB565 buffers | 20,480 actual reserved bytes, allowing 4/8/16-row switching without reallocating; eight-row active payload is 10,240 bytes |
| Benchmark samples | 128 fixed records; retained outside the scene arena |
| UART output | 4,096-byte bounded application ring plus UART driver TX buffer |
| Render worker | Optional persistent core-0 task; stack high-water reported independently |
| Driver/RTOS | Additional stacks, DMA descriptors, UART/SPI objects and allocator overhead; native scene budgets do not include these |

The optional exact dirty-tile implementation needs a 153,600-byte comparison cache. It is exercised natively and is not admitted by the default target configuration. Damage rectangles need no full-frame cache but require complete changed-pixel knowledge from the caller. The target exposes native scanline and strip paths; its default remains serial eight-row generation until physical comparisons justify a change.

## Interaction

A tap reveals the compact overlay. Left/right header arrows select scenes, the centre header cycles presets, and bottom controls change palette, pause/play, reset and hide. A drag through the visual area controls the named X/Y parameters. A stationary hold toggles pause; BOOT toggles the overlay after debounce. Invalid acquisition is not a release. Benchmark transitions discard queued gestures and require an observed release before rearming touch.

The initial calibration maps XPT rotation-0 raw coordinates 200–3900 using the inherited landscape orientation. This is a starting configuration for the named board, not a measured calibration of every CYD variant. The physical guide requires checking corners, direction and touch feel.

## Measurement limits

Frame statistics distinguish simulation, raster wall time, per-core render work, worker join, composition, comparison, submission, explicit DMA waiting and full software present completion. Main/worker work overlaps. Explicit DMA waiting is not total transfer duration. Software present completion is not LCD scanout, vertical synchronisation or contact-to-photon latency.

CPU occupancy uses registered RTOS tick callbacks and current-task-versus-idle attribution. It is sampled scheduling evidence, not a cycle-exact CPU meter; interrupts and sampling aliasing remain limitations. Largest available internal block is separate from total free heap. A successful build does not establish available heap on a particular powered board.

The underlying display library can allocate DMA descriptors lazily and does not expose a transfer-error return through this API. Warmups exercise selected strip sizes before timed samples. Project-level no-allocation checks do not claim that every dependency allocates nothing or that unreported physical SPI faults are detectable in software.
