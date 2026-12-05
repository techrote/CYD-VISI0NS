# Integrated Saltglass optimization review 001

Read-only review of the integrated Saltglass source, the physical
`physical-saltglass-smoke-001` cohort, the available partial
`physical-saltglass-full-001` A/B records, native route-wrap evidence, display
pipeline and existing Xtensa byte-order evidence. No firmware or prototype
source was edited, and no serial port or hardware was accessed by this review.

The active acceptance gate is **strictly above 28 FPS per sample**: every
measured interval must be at most **35,714 µs**. The smoke run used a classic
ESP32-D0WD-V3 at 240 MHz, a 40 MHz ILI9341, no PSRAM, window transport, 16-row
strips, dual-core rendering, preset 0, and parameters 0.5/0.5. Its source-tree
fingerprint is `463d618337ee76dae45b0cf6e92d451705076c8563bbebf2bc2d3e7d6e73eb1d`;
firmware SHA-256 is `ffb3af56f7e594b4643d53b69488b45b03b1e3b43104cd4d36dca3abca7e9110`.

## Physical smoke baseline

The 96-sample cohort is below the revised gate on every reported summary:

| Measure | Median | p95 | Max |
|---|---:|---:|---:|
| Frame interval | 38,033 µs | 38,099 µs | 38,132 µs |
| Simulation step (`app->step`) | 2,073 µs | 2,127 µs | 2,131 µs |
| Raster wall time | 4,079 µs | 4,148 µs | 4,155 µs |
| Main / worker span time | 3,515 / 3,492 µs | 3,537 / 3,549 µs | 3,547 / 3,551 µs |
| Worker join | 398 µs | 473 µs | 497 µs |
| Present through final DMA drain | 34,155 µs | 34,223 µs | 34,226 µs |
| Submit (byte swap plus DMA submission) | 3,053 µs | 3,069 µs | 3,070 µs |
| DMA ownership, summed across strips | 33,775 µs | 33,792 µs | 33,793 µs |
| Explicit wait calls | 26,119 µs | 26,186 µs | 26,235 µs |
| Max service-callback gap | 2,262 µs | 2,268 µs | 2,271 µs |

Every frame generated and transmitted all 76,800 pixels in 15 submissions;
there were no skipped tiles. To meet the gate at the smoke p95 requires about
**2,385 µs** less per frame. `present_us`, `raster_us`, DMA ownership and
simulation overlap in the pipeline; do not add or subtract those columns as
independent costs. The 40 MHz full-frame RGB565 wire-only floor is 30,720 µs.

The smoke `results.json` reports `heap_free=126,036` in each of its 96 samples;
its cohort summary correspondingly reports `min_heap_free=126,036` and
`min_largest_block=86,004`. The initial status snapshot separately reports
`heap_free=126,036` and allocator low-water `heap_min=120,472`; the final status
snapshot after the cohort reports current `heap_free=126,036` and allocator
low-water `heap_min=118,276`. Thus 118,276 bytes is the final status
low-water-mark field, not the minimum of the 96 sample `heap_free` values.
Resource telemetry reports a 101,376-byte scene arena and two 10,240-byte
DMA-capable strip buffers. The smoke sample and status fields leave plausible
room for larger strips, but heap and allocator low-water figures must be
rechecked after any allocation change.

## Ranked quality-neutral candidates

### 1. Overlap byte-order conversion with the preceding DMA

This is the strongest near-term opportunity. `LovyanSink::submit()` currently
calls `swapRgb565Scalar()` before `pushImageDMA()`. In `Pipeline::block()`, the
next strip is rendered while the previous DMA is outstanding, then the
pipeline drains that DMA before calling `submit()`. As a result, the roughly
3.05 ms summed submit path is serialized after each previous transfer. The
existing two buffers make the *next* strip safe to convert while DMA reads the
other buffer.

Add a sink preparation step after rendering/comparison of the current block
but before draining the previous transfer. The window and stream sinks can
byte-swap the free current buffer there; `submit()` then only starts DMA. Keep
pixel comparison/cache copies in native byte order before preparation, and
never mutate the buffer already owned by DMA. For 16-row strips, each render
is about 0.27 ms, and scalar conversion averages roughly 0.20 ms per strip;
render plus conversion should fit well inside the roughly 2.25 ms strip
transfer. This could hide most of the per-frame conversion cost (roughly
2.6–2.8 ms after the first strip), enough in principle to close the smoke
shortfall. It is an estimate from the measured stage timings, not a measured
gain. Internal SRAM contention between CPU writes and DMA reads could reduce
the overlap, so the A/B must use full interval timing.

Record a separate `prepare_us` counter so conversion is not made to disappear
from the evidence. Compare full software-frame hashes, transmitted pixel
counts and repeated p95/max frame intervals before claiming a gain.

### 2. Keep the stream transport comparison active

The earlier read-only review observed an on-disk partial
`physical-saltglass-full-001/results.json` capture with repeated preset-0,
16-row, no-damage window/stream comparisons. Those rows were captured before
the present campaign moved beyond read-only work; they are historical partial
evidence, not measurements from the current COM28 campaign. At the earlier
observation the file was marked `RUNNING`, so no completed-cohort status or
final timestamp was established. The current correction did not reopen that
full-matrix file. In the previously observed x=0/y=0 rows, window transport
was around 38.03 ms median / 38.08 ms p95; stream was around 37.00 / 37.03 ms.
Present time fell by about 0.29 ms and DMA ownership by about 0.25 ms; the
approximately 1 ms interval step also reflects scheduling granularity. Keep
these as partial, pre-campaign comparison data: the revised 35.714 ms limit
was still missed by about 1.3 ms. Stream sends the same full-frame bytes and
removes repeated LCD address-window setup, but retain it as experimental until
a matched current campaign, panel-image check, and long-run stability review
are complete.

### 3. A/B the existing aligned RGB565 pair-swap kernel

`swapRgb565Pairs()` already has exact exhaustive native coverage, alignment
fallbacks and Xtensa GCC 8.4 `-O2` compilation. The recorded target assembly
uses eight loop instructions per two pixels versus six per pixel for the
scalar loop. Current DMA buffers are four-byte aligned, and full-width
16-row strips contain an even 5,120 pixels, so the fast path applies to the
smoke workload. This is target-compiler evidence only; it does not prove a
33% physical speedup. Use it as the preparation kernel, or compare it against
scalar submit timing if preparation overlap is not implemented. It adds a
small code-size cost and must retain the scalar fallback for other alignment
and tail cases.

### 4. Try 32-row strips after the conversion A/B

The generic display pipeline accepts up to 32 rows, but the firmware currently
sets `kMaxRows=16` and allocates 10,240 bytes per DMA buffer. Raising the cap
to 32 requires 20,480 bytes per buffer, **20,480 additional internal DMA
bytes total**. Current free/largest-block measurements suggest this can fit,
but require a new startup-allocation and minimum-heap check. It would reduce
15 submissions to 8 and halve row-worker wake/join and service-call counts.
Measured window-versus-stream differences suggest LCD window setup itself is
only about 0.25 ms per full frame, so 32 rows is a secondary opportunity,
likely hundreds of microseconds rather than the required 2.4 ms. Confirm
touch-service gap, worker timing, DMA allocation, and exact full-frame output.

### 5. Profile the scene update only after the display-path A/B

`app->step()` takes about 2.07 ms and runs before `Pipeline::present()`, so
unlike span rendering it is not hidden under current-frame DMA. The integrated
projection has a hard 11,520 visit cap, precomputed projected rows, and
precomputed route centers. Quality-neutral candidates include replacing the
per-sample `ray * depth` product with a bounded incremental ray offset and
using an incremented destination pointer for the row-strided span writes.
Inspect Xtensa assembly first; constant multiplication by 320 may already be
strength-reduced. These changes may save some update time, but no current
physical phase counters attribute the 2.07 ms to specific scene operations.

## Lower-priority work

`raster_us` is about 4.08 ms in aggregate, but each 16-row render block is
roughly 0.27 ms while its preceding transfer owns about 2.25 ms. Current span
rendering is therefore largely hidden by DMA; optimizing palette lookup alone
is unlikely to improve frame interval until that balance changes. The display
path renders and transmits the full screen with zero skipped tiles, so generic
pixel-diff comparison or damage mode is not a free win. Do not remove the
loop's `delay(1)` yield as a quick FPS fix: it gives the idle/watchdog/input
tasks time, and any replacement must first preserve those scheduler and touch
properties under endurance testing.

The CPU tick sample during the smoke cohort shows core 1 busy on about 95% of
ticks and core 0 on about 17%. This is consistent with a main-core path that
remains active through presentation while the shared worker is mostly idle
outside its render work; the counter labels active tasks as busy and does not
measure useful work. It supports testing the swap/transfer overlap, but it is
not proof that the DMA wait itself is safe to remove or that a yielding wait
would improve frame cadence.

## Suggested qualification order

1. Preserve the smoke build and run as the matched window/16-row baseline.
2. Test preparation-before-drain with the current scalar kernel and both
   window and stream transports. Confirm exact software image hashes and
   screen appearance.
3. Compare the aligned pair-swap preparation kernel against scalar, then
   compare 16 versus 32 rows if heap headroom permits.
4. Keep 240 MHz CPU and 40 MHz LCD fixed. Capture at least 96 samples per
   candidate at the smoke parameters and at high update workload; include all
   three presets and camera/horizon endpoints in repeated qualification.
5. Accept a candidate only when **every measured interval is ≤35,714 µs**,
   with p95/max reported, telemetry loss zero, no deadline misses, stable
   heap/minimum block, exact render hashes and no LCD corruption.

## Evidence and implementation references

- `../../evidence/voxel-scene-29fps-001/physical-saltglass-smoke-001/results.json`
- `../../evidence/voxel-scene-29fps-001/physical-saltglass-smoke-001/summary.json`
- `../../evidence/voxel-scene-29fps-001/physical-saltglass-full-001/results.json`
  (partial pre-campaign snapshot; marked `RUNNING` at the earlier observation;
  not reopened during this correction)
- `../../prototype-saltglass-dunes-001/evidence/route-wrap-fix-001/current/native-run.txt`
- `../../../../src/population/saltglass_dunes_voxel.cpp`
- `../../../../src/display/pipeline.cpp`
- `../../../../src/display/esp32.cpp`
- `../../../../src/display/byte_order.cpp`
- `../../../../tests/display/evidence/byte-order.json`

