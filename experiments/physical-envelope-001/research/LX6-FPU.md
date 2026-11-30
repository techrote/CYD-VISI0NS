# LX6-FPU — repository comment snapshot

Source: https://github.com/techrote/CYD-VISI0NS/pull/10#issuecomment-7287719812

Posted: 2026-11-30T18:21:05Z; captured from PR conversation on 2026-11-30.
This is a historical snapshot; the live repository comment is authoritative.

**LX6-FPU follow-up — what is documented, what is measured, and what remains to test**

Scope: the owner-identified ESP32-D0WD-V3 revision 3 at 240 MHz, using the campaign's Arduino ESP32 2.0.17 / ESP-IDF v4.4.7-dirty toolchain. The current O3 profile optimizes application sources while keeping the framework and display driver O2.

## Documented capability

The matching [ESP-IDF v4.4.7 ESP32 ISA configuration](https://github.com/espressif/esp-idf/blob/v4.4.7/components/xtensa/esp32/include/xtensa/config/core-isa.h) sets `XCHAL_HAVE_FP=1` and `XCHAL_HAVE_VECTORFPU2005=0`: this target has scalar single-precision floating point, without the vector FPU option. The [Cadence Xtensa ISA summary](https://www.cadence.com/content/dam/cadence-www/global/en_US/documents/tools/silicon-solutions/compute-ip/isa-summary.pdf) describes `ADD.S`, `MUL.S` and fused `MADD.S` operations. The reviewed ISA and Espressif documents do not give target-specific cycle latency or reciprocal throughput for these instructions on this ESP32 configuration. **ADD.S/MUL.S/MADD.S instruction latency and peak throughput: NOT MEASURED.**

ESP-IDF 4.4.7 documents lazy FPU context handling and automatic task pinning when a task first uses `float`; it also says `double` is software implemented. The [performance guide](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-guides/performance/speed.html) recommends `cpu_hal_get_cycle_count()` for short timings, notes the counter is per-core, and calls out timer overhead and flash-cache sensitivity. These points matter for a future instruction test.

## Physical kernels already measured

The tracked [qualification capture](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/evidence/qualification-final/serial-rx.bin) and [receipt](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/evidence/qualification-final/receipt.json) identify the CYD and O2 image (firmware SHA-256 `a8ddfc09e9c28c1314c43e7c1939f914b5ca86dcc690ceb50a29b9a5f0c8f80e`, source digest `f3d7ebbdafefc6ff1c31612ec625483adb671fd46c186c07bc7753d909e59f5a`, raw RX SHA-256 `792ab0c8788841e585ba00a7a10efc986bb1b912c6ca690c78dc11da85e50022`). Its `KERNEL_CONTEXT` records internal allocation, 256 samples per case, 3 repetitions, 3 warmups and a 1 ms delay outside each sample timer. Values below are on-device kernel wall-time medians; the small/large output cases are 320×4/320×16 field pixels and 128/512 oscillator samples.

| Physical O2 kernel | Small median | Large median |
| --- | ---: | ---: |
| Direct trigonometric RGB565 field | 2,841 µs (p95 2,972) | 11,361 µs (p95 11,904) |
| LUT/Q15 RGB565 field | 118 µs | 471 µs |
| Float oscillator | 109 µs (p95 127) | 609 µs (p95 632) |
| Q15 interpolated-table oscillator | 11 µs | 41 µs |

These are useful workload comparisons, not FPU instruction timings. In the pinned [kernel source](https://github.com/techrote/CYD-VISI0NS/blob/c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13/experiments/physical-envelope-001/src/lab_kernels.cpp), `oscillatorFloat` calls `sinf` and `lrintf`; the Q15 path interpolates a 256-entry sine table. The direct field calls `sinf` three times per output pixel; the LUT field performs a different integer/table algorithm. Current O2 and O3 application-object inspection shows scalar `float.s`/`mul.s` instructions alongside call boundaries in the float oscillator. The measured totals therefore include loop, conversion and math-library costs as well as hardware scalar FP instructions. The approximately 9.9×/14.9× oscillator and 24.1× field ratios must not be described as FPU speed ratios.

The latest matched physical frame cohorts use the same source digest `dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5`: O2 image SHA-256 `53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315`, and application-only O3 image SHA-256 `7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0`. In the matched plasma MODE2 captures, the first measured repetition reports O2/O3 `FR` 31,349/31,348 µs and `FRC` 7,778/7,777 µs; `FRI` is 33,000/32,000 µs with the frame-yield boundary. The O3 per-kernel matrix contains no float/Q15 oscillator or instruction-chain case. These displayed-frame and integer/pixel kernel results provide no isolated FPU throughput estimate. The newer final-A/O2 and final-B/O3 raw receipts remain local pending the next evidence archive commit: O2 `final-a-o2-m2-r0` RX SHA-256 `67c1243e96f1b90f52582334b7c3fcadc2f20f74b82b128c3032e2475c924f12`; O3 `final-b-o3-m2-r0` RX SHA-256 `017d47f623699bf30c92feb2c188b75fda6482bc124d53b739be2b5e9eae822a`.

## Bounded follow-up experiments — NOT RUN

1. **Separate dependency latency from independent-op throughput.** Add a small `noinline` native-target harness with distinct dependent chains and 1/2/4/8 independent scalar accumulators for add, multiply and multiply-add. Control contraction so the intended form is explicit; inspect each O2/O3 disassembly for actual `ADD.S`, `MUL.S` or `MADD.S` and for calls/spills. Use runtime-seeded operands, enough iterations to amortize counter reads, post-loop result checks, repeated warm-code runs, and a separately labeled cache-placement/cold-start run. Pin the task to one core and measure per-core cycles plus ordinary wall-time; keep the verified clock unchanged and retain the exact binary/source hashes.

2. **Use a real iterative image kernel.** Render a bounded Julia/Mandelbrot quadratic field with `zx' = zx*zx - zy*zy + cx`, `zy' = 2*zx*zy + cy`, and a capped escape count mapped to the palette. This creates a recurrence within each pixel and independent states across pixels, exposing both dependency chains and useful inter-pixel scheduling without `sinf`/log calls. Compare a fixed viewport's pixel escape counts and output hash against a host double-precision oracle; report mismatched classifications and maximum iteration error. Keep float contraction/rounding policy fixed, since fused `MADD.S` changes rounding. Then measure the isolated tile and the complete displayed frame separately.

Both the instruction-chain benchmark and the iterative fractal kernel remain **NOT RUN**. No public cycle claim or O3 FPU speedup is inferred from the current kernel ratios or frame cadence.

