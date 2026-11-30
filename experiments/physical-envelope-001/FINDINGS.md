# CYD-VISI0NS — Initial Physical Envelope Checkpoint

This checkpoint reports the frozen graphics-only image at source commit
`c7a4e2c1b26a7cbf291f83cd3a5ea3668dbedc13`. The physical campaign has produced
repeatable frame and kernel measurements, a bounded LCD transfer envelope, and
reusable portable kernels. It has **not** established optical scanout, panel
tearing, CPU occupancy, or the full-cycle visual quality of every effect.

The later compositing, packed transparency and bitplane modifier revision is
installed and measured separately in [current graphical results](GRAPHICS-FINDINGS.md).
The frozen C7 O3 image's 30-minute endurance and post-run qualification are
complete. This document remains the initial envelope checkpoint; its source,
tables and recommendations are scoped to the original four workloads.

## Tested target and exact image provenance

| Item | Captured value |
| --- | --- |
| Board | ESP32-D0WD-V3, silicon revision 3, two LX6 cores |
| CPU and flash | 240 MHz; 4 MiB flash at 40 MHz |
| External RAM | No PSRAM API memory available or initialized |
| Display | ILI9341, 320 × 240, SPI2; writes at 40 MHz and reads at 4 MHz |
| SDK and toolchain | Arduino ESP32 2.0.17 / ESP-IDF 4.4.7-dirty; Xtensa GCC 8.4.0+2021r2-patch5 |
| Platform and driver | espressif32 7.1.3; LovyanGFX 1.2.32 |
| Frozen source digest | `dfd7a90b5af2de94e8ffb60765a7afe555fdd1c52ebd1753091b6ff1553702a5` |
| O2 firmware SHA-256 | `53f00cb3f36e22e77bb3b036a7b252eb8509284cef41ca51cd1b8ee08ced7315` |
| Application-only O3 firmware SHA-256 | `7cc486fafaf64b618f4401c3b86d2607979aab838814d68a419e3d78f06a1ea0` |

The O2 and O3 images use the same application source digest. O3 changes the
application build; the framework and display library remain O2. No clock was
raised. The exact frozen digest inputs, image sizes, SDK and component versions
are in [`evidence/prefetch-image/build-manifest.json`](evidence/prefetch-image/build-manifest.json).
That checkpoint preserves both tested binaries and packages. The complete
17-capture final matrix and pooled summaries are in
[`evidence/pooled-final`](evidence/pooled-final).

## Displayed-frame envelope

The table compares complete O2 mode captures at 16-row strips with the pipeline
strategy. Values are calculated as `1,000,000 / mean FRI`, rounded to three
decimal places. The parenthesized interval is the mean FRI in milliseconds.
Each mode/scene has 120 measured samples from one fresh boot.

| Scene | Mode 0 reference | Mode 2 wire order | Mode 3 split generation | Mode 5 next-state prefetch |
| --- | ---: | ---: | ---: | ---: |
| Plasma | 27.027 FPS (37 ms) | 30.303 FPS (33 ms) | 31.250 FPS (32 ms) | 30.303 FPS (33 ms) |
| Interference | 26.316 FPS (38 ms) | 30.303 FPS (33 ms) | 31.250 FPS (32 ms) | 30.303 FPS (33 ms) |
| Cellular | 21.739 FPS (46 ms) | 30.303 FPS (33 ms) | 30.303 FPS (33 ms) | 31.250 FPS (32 ms) |
| Feedback | 27.027 FPS (37 ms) | 28.572 FPS (35 ms) | 28.572 FPS (35 ms) | 31.250 FPS (32 ms) |

FRI is the software interval between completed frame calls. It includes the
loop's 1 ms yield and scheduler/tick alignment; it is not a measured panel
refresh interval or scanout time. End-to-end FPS uses the reciprocal of the
mean raw FRI, not the median.

The mode results support two different conclusions. Direct wire-order output
improves displayed throughput by avoiding conversion work in the submission
path. MODE 3 reduces the measured foreground span for procedural fields, but
raises submit/wait span by nearly the same amount; total frame time improves
only about 0.2–0.3 ms in plasma and interference. It is not a compelling default
for stateful scenes. MODE 5 moves the cellular or feedback state update to a
worker while the current state is rendered and transferred. Relative to MODE 2
at 16 rows, complete frame median improves about 0.44 ms for cellular and
2.99 ms for feedback; mean FRI moves from 33 to 32 ms and 35 to 32 ms,
respectively. The worker span overlaps the frame and is not additive CPU time.

The strongest repeatability result is MODE 5 at 8 rows. Three fresh O2 boots
and three fresh O3 boots each produced a mean FRI of 32 ms, or 31.25 FPS, in all
four scenes. The O3 pipeline sample count is 360 per scene and scope (40 frames
× 3 repetitions × 3 boots). Its nearest-rank median and p99 results are:

| O3 MODE 5, 8 rows | FR median / p99 | FRC median / p99 | FRB median / p99 | FRW median / p99 | FRI median / p99 | Mean FRI / FPS |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Plasma | 31,192 / 31,192 µs | 7,786 / 7,787 µs | 0 / 0 µs | 23,345 / 23,345 µs | 32,000 / 32,000 µs | 32,000 µs / 31.250 |
| Interference | 31,219 / 31,220 µs | 8,448 / 8,451 µs | 0 / 0 µs | 22,707 / 22,709 µs | 32,000 / 32,000 µs | 32,000 µs / 31.250 |
| Cellular | 31,042 / 31,043 µs | 2,706 / 2,707 µs | 448 / 448 µs | 28,267 / 28,267 µs | 32,000 / 32,000 µs | 32,000 µs / 31.250 |
| Feedback | 31,018 / 31,019 µs | 1,975 / 1,979 µs | 2,614 / 2,626 µs | 28,973 / 28,975 µs | 32,000 / 32,001 µs | 32,000 µs / 31.250 |

FR is the retained full frame-call span. FRC is foreground simulation and
generation wall time; in MODE 3 it includes the per-strip join. FRB is the
background worker's elapsed state-step span and overlaps current rendering and
DMA. FRW is measured time in the LCD submit and explicit wait calls; the driver
wait path includes busy-waiting. None of these scopes measures CPU occupancy or
physical SPI wire occupancy. The 1 ms cadence steps between some builds are
consistent with scheduler/tick quantization. For example, O3 MODE 2 plasma FR
is 31,348 µs versus O2's 31,349 µs while FRI changes from 33 ms to 32 ms; that
does not establish a compiler speedup.

## Matched isolated kernels

The following are size-index 1 isolated timing cases in the final O2/O3
selected three-boot `OPT` cohorts, with 2,304 samples per kernel and profile. Speedup is reference
median divided by optimized median; it is a kernel result, not a frame-level
speedup.

| Matched workload | O2 reference → optimized | O2 speedup | O3 reference → optimized | O3 speedup |
| --- | ---: | ---: | ---: | ---: |
| Packed Conway Life → 32-cell bit-sliced Life | 5,965 → 292 µs | 20.43× | 5,962 → 291 µs | 20.49× |
| RGB565 reference blend → packed-lane blend | 619 → 470 µs | 1.32× | 619 → 470 µs | 1.32× |
| Feedback reference stencil → rolling byte stencil | 2,532 → 1,738 µs | 1.46× | 2,527 → 1,779 µs | 1.42× |

The Life competitor is a portable bit-sliced toroidal B3/S23 kernel. The
feedback competitor preserves the current integer rounding, torus edges and
phase-driven excitation. The blend clamps weights to 0–16 and preserves the
reference channel rounding. Their contracts and adoption notes are in
[`KERNELS.md`](KERNELS.md).

Two useful negative results should remain visible. First, the generic plasma
generator was slower than its specialized reference in the earlier matched
fast-convert cohort: about 601 versus 472 µs per 320 × 16 tile. In the same
earlier cohort, pipeline plasma FRC was 9,082 versus 7,122 µs. This is an
earlier source revision, not an O2/O3 row in the final matrix. The frozen final
image retains specialized LUT-based field generation; wire-order submission
helps complete-frame timing even when the math loop itself is not faster.

In the final selected three-boot cohorts, generic fast/wire plasma still costs
515 µs versus 472 µs for the specialized O2 reference (O3: 514 versus 471 µs).
Retain that negative result when choosing a field generator.

Second, earlier isolated palette and oscillator probes are kernel-only and
belong to an earlier image. At the larger measured size, direct 8-bit palette
expansion took 171 µs versus 1,319 µs for interpolated 4-bit expansion. The
4-bit path trades more palette work for a smaller index representation, but
both paths still send a full RGB565 image to the LCD. The interpolated Q15
oscillator measured 41 µs versus 609 µs for repeated scalar sine calls, but
they are not numerically identical methods: sampled native error was at most
3 LSB and the bounded target self-test reported at most 2 LSB. These timings do
not establish a full-frame gain or aesthetic equivalence.

## LCD transfer and update limits

The first full LCD strip sweep is a separate, hash-verified earlier capture
(`iteration1-lcd`, firmware SHA-256
`92e053178a6badd9f7ab8675d7eee21cd0ef501873eec3e7c516061693b3f567`, source
digest `17214d8eae3c8be7f4470439266eb27b821a8b3d7570c78d83237a811ed5b4fb`).
It sends a 153,600-byte, 320 × 240 RGB565 frame at 40 MHz, using 36 raw samples
per strategy and row height. Values below use nearest-rank p50 directly from
the SHA-verified raw records. The 8-row native DMA nearest-rank p50 is
31,243 µs, matching the regenerated summary for that capture.

| Strip rows | Bytes per strip | Native DMA p50 | Native sync p50 | Pre-swapped wire DMA p50 |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 640 | 31,722 µs | 31,722 µs | 31,725 µs |
| 2 | 1,280 | 31,444 µs | 31,444 µs | 31,236 µs |
| 4 | 2,560 | 31,308 µs | 31,308 µs | 30,982 µs |
| 8 | 5,120 | 31,243 µs | 31,238 µs | 30,862 µs |
| 12 | 7,680 | 31,214 µs | 31,214 µs | 30,818 µs |
| 16 | 10,240 | 31,201 µs | 31,201 µs | 30,797 µs |
| 24 | 15,360 | 31,173 µs | 31,173 µs | 30,776 µs |
| 32 | 20,480 | 31,173 µs | 31,173 µs | 30,768 µs |
| 48 | 30,720 | 31,158 µs | 31,158 µs | 30,755 µs |
| 60 | 38,400 | 31,143 µs | 31,143 µs | 30,751 µs |
| 80 | 51,200 | 31,134 µs | 31,134 µs | 30,747 µs |
| 120 | 76,800 | 31,103 µs | 31,103 µs | 30,742 µs |
| 240 | — | Not allocated | Not allocated | Not allocated |

The theoretical 40 MHz payload time is 30.72 ms for a full frame. The best
wire-order measurement, 30.742 ms at 120 rows, is close to this limit but still
includes driver/API timing and completion overhead. The measured effective
payload rate is not a separately measured wire rate. Native DMA and sync calls
were nearly indistinguishable in this sweep. Wire-order DMA saved about 0.36 ms
against native DMA at 120 rows. Strip heights from 8 through 120 changed total
frame time by less than 0.5 ms on the wire path; one-row strips cost roughly
1 ms more. The 240-row allocation was rejected/skipped and is not a measurement.

The payload ceiling is 32.552 full RGB565 frames/s. The selected 31.25 FPS sends
4.8 MB/s, 96% of the nominal 5 MB/s payload capacity. Pipeline edges, command
gaps, instrumentation and scheduler yielding occupy the remaining interval;
this is not a measurement of spare CPU capacity. Compositing must be measured
against this overlap budget rather than added blindly to the full transfer time.

Ordinary DMA rectangle updates were also timed. This command reissues a
rectangle address window with prefilled pixel data; it does not enable a
controller partial-refresh mode.

| Rectangle | Payload | Reported median |
| --- | ---: | ---: |
| 320 × 1 | 640 bytes | 156 µs |
| 40 × 30 | 2,400 bytes | 515 µs |
| 320 × 8 | 5,120 bytes | 1,076 µs |
| 80 × 60 | 9,600 bytes | 1,977 µs |
| 320 × 16 | 10,240 bytes | 2,109 µs |
| 160 × 120 | 38,400 bytes | 7,786 µs |

The ILI9341 vertical scroll address command (`0x37`, `VSCRSADD`) completed in
12 µs median over 160 calls for a 320-pixel scroll region and two-pixel step.
This establishes command-call time only. No optical test established visible
scroll behavior, smoothness, tearing, or strip reuse. The rectangle and scroll
measurements are software timings, not visual proof.

## Internal memory and endurance

| Allocation or observation | Size / result |
| --- | ---: |
| Static internal data | 25,176 bytes |
| Two maximum 16-row DMA tiles | 20,480 bytes total (10,240 bytes each) |
| Cellular state buffers | 4,800 bytes payload plus 32 bytes reported allocation overhead |
| Feedback helper working payload | 43,200 bytes, including 4,800 bytes of cell workspace |
| Free internal byte heap, MODE 2 | 251,996 bytes |
| Free internal byte heap, MODE 5 | 248,560 bytes |
| Largest contiguous block | 110,580 bytes |
| MODE 2 → MODE 5 free-heap difference | 3,436 bytes |

MODE 5 requests a 3,072-byte worker stack. The observed 3,436-byte heap
difference is 364 bytes larger; the exact task-control and allocator-alignment
breakdown was not measured separately. Tile buffers stay provisioned for the
maximum 16 rows even when `ROWS 8` or `ROWS 4` shortens a transfer. Smaller rows
therefore do not save the reserved 20,480 bytes. Capability heap figures
overlap: internal, byte-addressable and DMA-capable views must not be added as
independent pools. `MALLOC_CAP_32BIT` alone is not a safe request for byte,
halfword or ordinary floating-point data on this target. See the [ESP-IDF
memory types guide](https://docs.espressif.com/projects/esp-idf/en/v4.4/esp32/api-guides/memory-types.html),
[heap capability reference](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-reference/system/mem_alloc.html),
and [ESP32 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32_technical_reference_manual_en.pdf).

The final O2 endurance run completed 300 seconds and 9,374 frames. Pre- and
post-run SELFTEST/VERIFY passed; free internal byte heap was 248,560 bytes and
largest block 110,580 bytes before and after. This is a finite, single run, not
a general proof of zero leaks. O3 completed 1,800 seconds and 56,238 frames
(31.2433 whole-loop FPS), exercising all four scenes. Pre/post SELFTEST, VERIFY
and heap integrity passed; free internal byte heap returned to248,560 bytes and
largest block remained110,580 bytes. Raw RX SHA256:
`de876677381543518d58f5aec4089ffbbbc90149862d7246897d55d3ee10d0d1`.

A fresh-boot post-endurance scene cohort passed. Four transition cohorts exercised
20 MODE3/MODE5 cycles and40 VERIFY suites. Free heap varied from248,572 to248,548
bytes and settled at248,548 across the final two cohorts; largest block stayed
110,580. This bounded24-byte variation is preserved, not attributed to a specific
allocator/task mechanism or described as proof of zero leaks. The resource and
frame evidence is in `evidence/qualification-report/` and the raw transition captures.

## Correctness evidence and limits

- All 17 final fresh-boot cohorts completed `SELFTEST`, `VERIFY`, `OPT`, and
  `SCENES` without a reported check failure. Firmware identity and raw capture
  SHA-256 are retained per cohort.
- Native O2 and O3 ASan/UBSan checks compare full reference, fast, and wire
  frames at selected phases. The independent bit-sliced Life checker passed
  79 deterministic boundary and invalid-input cases. Native state tests compare
  canonical and prefetched state for 32 generations across resets.
- Target `VERIFY` compares eight successive MODE 2/MODE 5 frame sequences per
  scene using the selected final tile, not a full-frame framebuffer readback.
  `SELFTEST` includes primary-color display readback, numerical comparisons,
  and heap-integrity checks.
- The owner compared the retained static feedback verification frame with the
  native reference and said “Matches the reference.” This accepts that static
  pattern only. Full-cycle feedback aesthetics, tearing and scroll behavior
  remain unestablished.
- [`evidence/native-demo.mp4`](evidence/native-demo.mp4) is a host-generated
  four-panel simulation, not a camera recording of the physical display.

No timer here measures per-core CPU occupancy. FRW includes the driver wait
path's busy-wait time; FRB overlaps other work. FRI is software completion
cadence, not optical scanout. The build and test evidence do not establish
temperature margins, full-cycle visual preference, or how a separate
compositing workload will affect the frame budget.

## Renderer recommendation for the next integration step

1. Use MODE 5 with 8-row transfers as the qualified starting point. It held
   31.25 FPS in all four scenes across three fresh O2 boots and three fresh O3
   boots, and it improves the displayed stateful scenes over the MODE 2
   16-row reference path. Keep the 3,436-byte worker-related heap cost in the
   budget. MODE 2 remains a simpler option when that memory matters more than
   state-step overlap.
2. Keep the portable bit-sliced Life and rolling feedback kernels, and retain
   scalar/reference implementations as correctness oracles. Use the packed
   integer RGB565 blend only where its exact blend contract is useful.
3. Keep wire-order RGB565 output with correctly typed DMA buffers. Its benefit
   is avoiding conversion work; it does not reduce the 153,600-byte full-frame
   payload.
4. Keep the specialized LUT plasma path. The generic fast path has a measured
   generation regression in an earlier matched cohort; “fast” is not a
   performance result by itself.
5. Do not make MODE 3 split generation the default based on current results.
   Its lower foreground span mostly moves into submission/wait time, and the
   present timers cannot identify CPU occupancy or memory-bus pressure.
6. Keep `ROWS 8` as a cadence choice, not a memory optimization: it reduces
   used strip length while the two DMA allocations remain sized for 16 rows.

The later composite/transparency comparison implements those matched paths,
full logical checks, isolated timings and wait-each/pipeline comparisons.
Its heavier fields benefit materially from split-core generation. Adopt the
workload-specific recommendations in [GRAPHICS-FINDINGS.md](GRAPHICS-FINDINGS.md)
alongside this original-scene checkpoint.

## Further reading and raw evidence

- [Reusable kernel contracts and native reproduction](KERNELS.md)
- [Follow-up investigations and repository findings](RESEARCH.md)
- [Campaign chronology and final qualification status](CAMPAIGN.md)
- [Pooled frame, kernel, and provenance tables](evidence/pooled-final/report.md)
- [Iteration 1 LCD transfer and rectangle/scroll measurements](evidence/iteration1-report/report.md)
- [Iteration 1 LCD raw-sample summary](evidence/iteration1-lcd/summary.csv)
- [Frozen source and binary manifest](evidence/prefetch-image/build-manifest.json)
