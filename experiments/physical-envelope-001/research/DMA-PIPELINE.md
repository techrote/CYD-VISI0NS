# DMA-PIPELINE — repository comment snapshot

Source: https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7287823970

Posted: 2026-11-30T18:25:16Z; captured from PR conversation on 2026-11-30.
This is a historical snapshot; the live repository comment is authoritative.

**DMA-PIPELINE follow-up: tile dimensions, SPI saturation and buffer scheduling**

Assessment of the frozen graphics lab and complete captures. No firmware or hardware changes were made, no serial port was opened, and the ongoing O3 endurance run was left alone. Proposed experiments below are **NOT RUN**.

**The actual asynchronous path**

The inspected LovyanGFX 1.2.32 files match release commit [`e2cc321544fd4e2b6d02f613f3b8555210d2c690`](https://github.com/lovyan03/LovyanGFX/tree/e2cc321544fd4e2b6d02f613f3b8555210d2c690) after newline normalization. This matters because the API name alone does not establish how long submission blocks:

- Native RGB565 submission follows the conversion path: `writePixels` converts into alternating internal buffers and repeatedly starts transfers. The call blocks through most of a tile; its final chunk can remain in flight.
- Explicit LCD-order `swap565_t`, matching the panel format, follows `no_convert` and submits the contiguous caller buffer directly. The classic bus waits for the preceding transaction, installs DMA descriptors and starts SPI before returning. This permits generating the other tile during the transfer. The [panel image path](https://github.com/lovyan03/LovyanGFX/blob/e2cc321544fd4e2b6d02f613f3b8555210d2c690/src/lgfx/v1/panel/Panel_LCD.inl) and [ESP32 bus implementation](https://github.com/lovyan03/LovyanGFX/blob/e2cc321544fd4e2b6d02f613f3b8555210d2c690/src/lgfx/v1/platforms/esp32/Bus_SPI.inl) show the distinction.
- The outer `startWrite()` is essential: image calls nest their own start/end. Only the outermost end closes the transaction, waits and deasserts CS. Calling each image without an outer transaction can therefore turn an apparently asynchronous API sequence into per-image completion waits. See [nesting](https://github.com/lovyan03/LovyanGFX/blob/e2cc321544fd4e2b6d02f613f3b8555210d2c690/src/lgfx/v1/Panel.hpp) and [image wrapper](https://github.com/lovyan03/LovyanGFX/blob/e2cc321544fd4e2b6d02f613f3b8555210d2c690/src/lgfx/v1/LGFXBase.cpp).

The lab's double-buffer order is sound: generate tile A, submit A; generate B while A transfers; wait A, submit B; then reuse A, whose previous transfer has completed. It allows one active SPI transfer, not two simultaneous transfers. The final wait precedes `endWrite`, state swaps and buffer release. MODE 3 joins both tile producers before submission. MODE 5 renders immutable state A while core0 writes next state B, then joins before swapping state. The driver also reuses its descriptor storage, so removing waits or appending a third buffer does not by itself create a safe deeper queue. Source: [frozen renderFrame](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/src/main.cpp).

**Transfer-only strip sweep: already close to the wire limit**

A 320×240 RGB565 frame contains 153,600 bytes. At configured 40 MHz, payload-only time is **30.720 ms**, or **32.552 full payloads/s**. This is arithmetic from configuration, not a logic-analyzer measurement or the panel scanout rate.

The complete `iteration1-lcd` O2 cohort sends the same full-frame byte count for each strip height. Pattern generation and wire-byte swapping are outside timing; final wait/end are inside. Medians, n=36 per entry:

| Rows/strip | Bytes/strip | Calls/frame | Native push-dma | LCD-order wire-dma | Wire excess over 30.720 ms |
|---:|---:|---:|---:|---:|---:|
| 1 | 640 | 240 | 31.722 ms | 31.725 ms | 1.005 ms |
| 4 | 2,560 | 60 | 31.308 ms | 30.982 ms | 0.262 ms |
| 8 | 5,120 | 30 | 31.243 ms | 30.862 ms | 0.142 ms |
| 16 | 10,240 | 15 | 31.201 ms | 30.797 ms | 0.077 ms |
| 32 | 20,480 | 8, including tail | 31.173 ms | 30.768 ms | 0.048 ms |
| 120 | 76,800 | 2 | 31.103 ms | 30.742 ms | 0.022 ms |

At 16 rows the measured payload rate is approximately 4.987 MB/s, 99.75% of the nominal 5 MB/s payload ceiling. Increasing to 120 rows saves only 55 µs in this transfer-only test while increasing the contiguous allocation from 10,240 to 76,800 bytes. All 240-row allocations failed explicitly; these measurements do not establish that a full framebuffer is available. Native push-sync and push-dma timings are almost identical because the format-conversion path dominates their submission behavior; the sweep is not a computation-overlap test.

DMA descriptors are not a 4 KB tile-size limit: IDF defines [4092 bytes per descriptor](https://github.com/espressif/esp-idf/blob/v4.4.7/components/driver/include/driver/spi_common.h), and LovyanGFX chains descriptors for larger buffers. Its classic transfer path programs registers directly; the generic IDF queue/ISR overhead examples should not be pasted onto these timings. Espressif documents [transaction-size, DMA-memory and bus-speed considerations](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-reference/peripherals/spi_master.html).

**Whole-frame comparisons**

The `evidence/pooled-final/scenes.csv` groups combine only matching image/source/configuration and fresh-boot captures. The following are **pipeline FRI medians in milliseconds**, rounded to 0.001 ms. Each ordinary group has 120 samples/scene; the 8-row MODE 5 groups have 360 samples/scene across 3 fresh boots.

| Image / mode / rows | Plasma | Interference | Cellular | Feedback |
|---|---:|---:|---:|---:|
| O2 / 0 reference / 16 | 37.000 | 38.000 | 46.000 | 37.000 |
| O2 / 2 wire / 16 | 33.000 | 33.000 | 33.000 | 34.999 |
| O2 / 3 split generation / 16 | 32.000 | 32.000 | 33.000 | 34.999 |
| O2 / 4 wire / 8 | 32.000 | 32.000 | 33.000 | 35.000 |
| O2 / 5 next-state / 16 | 33.000 | 33.000 | 32.000 | 32.000 |
| O2 / 5 next-state / 8, 3 boots | 32.000 | 32.000 | 32.000 | 32.000 |
| O2 / 5 next-state / 4 | 32.000 | 32.000 | 32.000 | 32.000 |
| O3 / 0 reference / 16 | 38.000 | 39.000 | 45.000 | 37.000 |
| O3 / 2 wire / 16 | 32.000 | 32.000 | 32.000 | 35.000 |
| O3 / 3 split generation / 16 | 32.000 | 32.000 | 32.000 | 35.000 |
| O3 / 4 wire / 8 | 32.000 | 32.000 | 32.000 | 34.986 |
| O3 / 5 next-state / 16 | 32.000 | 32.000 | 32.000 | 32.000 |
| O3 / 5 next-state / 8, 3 boots | 32.000 | 32.000 | 32.000 | 32.000 |

The repeated8-row MODE 5 groups deliver approximately 31.250 measured completion intervals/s across all four scenes. FRI includes the runner's `delay(1)`, scheduling and inter-call overhead; it is not optical frame rate or tear-free panel refresh. A one-tick FRI change is not necessarily a compiler gain: O2/O3 MODE 2 plasma FR medians are 31.349/31.348 ms while FRI is 33/32 ms.

The same-image O3 comparisons demonstrate useful overlap. Medians in ms; n=360 for MODE 5, n=120 for MODE 2:

| Mode / scene / strategy | FR total | FRC main generation/preparation | FRW submission+wait | FRB background span | FRI interval |
|---|---:|---:|---:|---:|---:|
| 2 / plasma / wait-each | 38.600 | 7.758 | 30.807 | 0 | 39.000 |
| 2 / plasma / pipeline | 31.348 | 7.777 | 23.537 | 0 | 32.000 |
| 2 / feedback / pipeline | 33.955 | 4.941 | 28.980 | 0 | 35.000 |
| 5 rows 8 / plasma / wait-each | 38.738 | 7.791 | 30.892 | 0 | 40.000 |
| 5 rows 8 / plasma / pipeline | 31.192 | 7.786 | 23.345 | 0 | 32.000 |
| 5 rows 8 / feedback / wait-each | 32.946 | 1.983 | 30.894 | 2.613 | 34.000 |
| 5 rows 8 / feedback / pipeline | 31.018 | 1.975 | 28.973 | 2.614 | 32.000 |

FRW includes synchronous driver work and residual waits after already-overlapped computation. It is **not DMA duration**. In this driver `waitDMA` busy-polls SPI, so those spans are also **not idle CPU time**. FRB overlaps the main frame and must not be added to FRC/FRW as a CPU budget. Phase medians need not sum to the total median. MODE 5 hides the next simulation step under current rendering; the 32 ms interval leaves mathematical room for more work, but actual CPU availability requires task/runtime profiling.

MODE 5 also reserves a 3,072-byte worker stack plus RTOS metadata. All row modes retain **two 320×16 buffers = 20,480 bytes**, even at 8/4 rows; smaller rows change transfer granularity, not the reserved memory. The 8-row active tiles use 5,120 bytes each. Its benefit over 16 rows is lower pipeline start/drain latency, despite slightly greater transfer-only overhead. Four rows did not improve observed cadence and produced slightly longer FR than 8 rows in the O2 prefetch comparison.

**Partial updates already measured**

The original baseline `campaign-20261130-165602` used native RGB565 push-dma, with one rectangle per transaction, complete wait/end included. Median n=40; pattern generation was outside the rectangle timer, while driver format conversion remained inside:

| Rectangle | Bytes | Payload-only at 40 MHz | Measured rectangle |
|---|---:|---:|---:|
| 320×1 | 640 | 0.128 ms | 0.156 ms |
| 320×8 | 5,120 | 1.024 ms | 1.076 ms |
| 320×16 | 10,240 | 2.048 ms | 2.109 ms |
| 160×120 | 38,400 | 7.680 ms | 7.786 ms |
| 80×60 | 9,600 | 1.920 ms | 1.977 ms |
| 40×30 | 2,400 | 0.480 ms | 0.515 ms |

These support dirty-region experiments but do not measure a dirty-region planner, many rectangles per frame, LCD-order partial submission, or visual tearing. Coalesce rectangles by saved bytes versus added setup/copy work; sparse Life that settles to ash must not be presented as sustained dense animation throughput.

**Recommendations and NOT RUN follow-ups**

Keep the proven LCD-order, two-buffer pipeline and MODE 5 ownership/join discipline as the primary renderer candidate. Use 8-row strips for a broad default under the current tested scenes. Preserve 16-row as a supported alternative; the measurements do not justify large contiguous tiles solely for bandwidth.

1. **Actual smaller-buffer profile — NOT RUN:** build a distinct 8-row-only image reserving 10,240 total tile bytes, then repeat allocation, transition, DMA/canary, frame and endurance checks. The current runtime 8-row setting does not demonstrate that memory saving.
2. **One full-frame address window/continuous pixel stream — NOT RUN:** test whether keeping a single window and appending contiguous strips removes some per-tile command gaps while preserving row ordering and final drain. At 16 rows only 77 µs of transfer-only excess remains; do not promise a large full-frame gain.
3. **Deeper producer queue — NOT RUN:** only if a heavier kernel or jitter demonstrably starves SPI. It needs independent in-flight descriptor/buffer ownership and a bounded queue; a third buffer alone cannot make the current one-active-transfer bus queue-safe. Measure latency and SRAM cost as well as throughput.
4. **Dirty rectangles and scroll-assisted effects — NOT RUN as complete graphical pipelines:** use the existing partial timings to choose break-even cases, then include detection, coalescing, packing and display time. Validate orientation/wrap and representative moving output.
5. **Measure bus duty and remaining compute capacity — NOT RUN:** add separate submit/residual-wait timestamps and optional GPIO markers for external SCLK/CS observation, plus pinned-task runtime/stack statistics. Compare any event-driven wait with current polling only in a new driver/image. Keep the verified 40 MHz write/4 MHz read configuration; no clock increase is proposed.

Provenance: frozen source [`c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13`](https://github.com/techrote/CYD-VISI0NS/commit/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13), digest `dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5`; O2 image `53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315`; O3 image `7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0` (application-only O3, driver/framework O2). Pooled scenes CSV SHA256 `74c48527dc9b1ff8df6fa9cb8b979e44c19e792193d7c3a74a15f7c8f1fc4c53`. Supporting captures: `final-a-o2-m*-r0`, `repeat-a-o2-m5-rows8-r0..2`, `strip-a-o2-m5-rows4-r0`, `final-b-o3-m*-r0`, `repeat-b-o3-m5-rows8-r0..2`.

Strip-sweep source snapshot `06866c2cfbde994a6a3470d60b2aa4857ca08943`, image `92e053178a6badd9f7ab8675d7eee21cd0ef501873eec3e7c516061693b3f567`, raw RX SHA256 `051ead96e431c89d6f12bac17a84fe7d6274a9c6fa466bd2840478c9e688a8a6`. Partial baseline source `ec94e9efee7f574ed72ce53645a697a23754fb4e`, image `a8ddfc09e9c28c1314c43e7c1939f914b5ca86dcc690ceb50a29b9a5f0c8f80e`, raw RX SHA256 `6a14cfda560d55e36e63df526236a4803fce3beb2e8ded725bcf087527a14d13`. Newer captures/reports are pending the campaign archive commit at posting time. The ongoing endurance run is excluded from this completed-capture assessment.

