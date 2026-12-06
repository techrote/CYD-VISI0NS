# Voxel display pipeline: budgets, measured gains and next experiments

This guide records what the classic ESP32 CYD display path has demonstrated,
which changes preserve output, and which candidates still need device testing.
The working target is native 320×240 RGB565 on the mission ESP32-D0WD-V3 at
240 MHz with a 40 MHz ILI9341 SPI bus, 4 MiB flash and no PSRAM. Measurements
belong to their exact images. The [current board record](../CURRENT-STATE.md)
and [qualification contract](../QUALIFICATION.md) govern new runs.

## 1. Budget pixels and the bus before optimizing the scene

A full frame is 76,800 pixels × two bytes = **153,600 bytes**, or 1,228,800
bits. At 40 MHz the ideal payload-only floor is **30.720 ms**, equivalent to
32.55 full frames/s. Commands, CPU preparation, scheduling and synchronization
consume additional time. A smaller indexed field or greyscale palette can
reduce computation/storage but sends the same bytes when expanded into a full
RGB565 screen. This programme preserves native output resolution.

| Workload deadline | Complete interval | Budget beyond the ideal wire payload |
|---|---:|---:|
| 32 FPS | 31.250 ms | 0.530 ms |
| 30 FPS | 33.333 ms | 2.613 ms |
| 28 FPS | 35.714 ms | 4.994 ms |
| 24 FPS | 41.667 ms | 10.947 ms |
| 12 FPS floor used for the current detailed worlds | 83.333 ms | 52.613 ms |

These are arithmetic budgets, not performance results. For an interval floor,
every measured interval must meet the bound; a median or P95 pass has a
different scope. Rendering can overlap DMA, while current voxel projection
runs before presentation. Optimizing a stage already hidden under DMA may
leave the complete interval unchanged.

## 2. What the physical measurements actually show

| Exact image / workload | Relevant physical result | Scope |
|---|---|---|
| Historical retro candidate #18, 40 MHz, stream/16 rows/PIPE1 | Full 140-scene run: worst scene P95 30.774 ms; repeated 36-scene 32 FPS group: 30.776 ms | Different laboratory firmware with prepared wire-order tiles and cross-frame overlap. Three LCD GRAM readbacks match their host references. |
| Integrated Renaissance O3 image `93bab76b…594342` | Present P50 34.556 ms, P95 35.457 ms; complete interval P50 48.220 ms | 48 cohorts / 4,608 timed frames, four voxel families. Update, raster and display phases have separate costs. |
| Stormglass l/m/n O3 image `86e07ef4…6dc72` | Primary-scene present medians 34.941 / 34.700 / 34.849 ms; complete rates 23.71 / 17.53 / 18.11 median FPS | 36 primary cohorts / 3,456 timed frames. Same-image kernel comparison adds 24 cohorts / 2,304 frames. |
| Amber003 image `1abe1bbb…d735b` | Ordinary worker update/raster/present P50 9.912/4.417/31.898 ms; complete43.080 ms, average23.080 FPS | Fixed24 plus ordinary24 cohorts/4,608 presents, preset0 only. Cache-only loses; math+worker fixed medians20.14–21.26% lower, all final native pairs exact. |

The original [l/m/n baseline report](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/PHYSICAL-RESULTS-001.md)
binds the 60 cohorts / 5,760 frames to source
`9d3ce64d9933048e745a4977de1d61693929fc56`, clean tree
`5411fd31f6cf15d69abb43a873d3582860169853402e55e70c5b992665f32c45`,
and application SHA-256
`86e07ef403fbd50ff064aaab3f3f4f505afc3040d5f81cd68b05303d9576dc72`.
The image is 777,472 bytes. Each cohort has 30 warmups and 96 measured frames,
one fixed simulation step per present, HUD/cap/damage off and full native
generation/transmission. All intervals pass 12 FPS; none meets the 28 FPS
stretch. Final software frame/state pairs match the native oracles.

The earlier [Renaissance exact-image report](../../experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/final-physical-campaign-002/PHYSICAL-QUALIFICATION.md)
records simulation/update P50 12.405 ms, raster 6.003 ms, compose 0.068 ms,
submit 2.788 ms and explicit wait 24.445 ms. These durations overlap inside
presentation; summing them would count time more than once. That historical
unprepared Foundation path spends roughly 34–35 ms presenting these workloads.
The later measured preparation-on path is roughly32 ms (section6); each value
belongs to its named image and settings. Display improvements alone do not
remove Amber's roughly21 ms baseline projection.

The [retro transport qualification](../../experiments/physical-envelope-001/evidence/retro-catalog-candidate-002/TRANSPORT-QUALIFICATION-001.md)
shows that 30.77 ms is physically achievable on this board with another
pipeline. It does not prove that the current Foundation implementation or its
new DMA candidate attains that number. Service intervals do not measure panel
scanout, optical tearing or contact-to-photon latency. Current l/m/n software
hashes do not read back LCD GRAM.

## 3. The existing pipeline and its ownership contract

The relevant implementation is [Pipeline](../../src/display/pipeline.cpp), its
[interface and timing fields](../../include/visions/display/pipeline.h), and
the [Lovyan adapters and persistent worker](../../src/display/esp32.cpp).
The firmware [loop/configuration](../../src/platform/esp32/main.cpp) owns all
LCD API calls. `Esp32Rows` can render or compute on core 0, but it does not
submit LCD transfers. Each render/compute job completes before its call returns.

For ping-pong strips, the current sequence is:

```text
DMA reads A
  render B -> compose B -> optional native cache compare/copy B
  wait for A -> swap B to SPI byte order -> submit B
DMA reads B
  render A -> ...
```

Only one transfer is outstanding. Successful `submit()` borrows that buffer
until `wait()` returns. A rejected submit borrows nothing; wait releases its
borrow even when reporting failure. The peer is safe for CPU writes. Buffer
lifetimes extend through the final drain and `endFrame()`, before scene
release, reconfiguration, OTA receive or application transition can reuse memory.

This arrangement already overlaps row generation with transfer. Conversion
inside `submit()` occurs after draining the preceding transfer, so it remains
serialized between strips. Removing the wait without replacing its ownership
contract can let the CPU overwrite bytes still being read by DMA. The useful
change is to move safe CPU work earlier while preserving that barrier.

Service callbacks may poll/enqueue input and drain telemetry. They cannot
replace scenes, mutate palettes, reconfigure the pipeline, release buffers or
issue another display transaction during a frame. Preserve the explicit
scheduling/yield behavior and measure service gaps after pipeline changes.

## 4. Strip height: useful tuning, bounded by allocation and measured scope

| Buffer plan | Pixel-storage bytes | Qualification boundary |
|---|---:|---|
| One blocking 320×1 RGB565 row | 640 | Generic scanline reference can use one buffer. |
| Two 320×4 strips | 5,120 | Arithmetic storage requirement; existing firmware keeps maximum-size allocations. |
| Two 320×8 strips | 10,240 | Generic pipeline and historical physical comparisons. |
| Two 320×16 strips | 20,480 | Current l/m/n full-image allocation and physical campaign. |
| Two 320×32 strips | 40,960 | Generic pipeline and candidate host tests support 32; current firmware hard limit is 16, so this is not an admitted physical option. |

The current application allocates two buffers at `kMaxRows=16`, regardless of
the selected `pipeline 1/4/8/16` setting. Reducing the configured row count does
not release those reservations. DMA storage must be internal, DMA-capable and
four-byte aligned; preserve padding, odd-tail behavior and capacity checks.
Raising the hardware cap to 32 would add 20,480 bytes to the two-buffer plan
and needs startup/transition allocation, stack, touch-service and endurance checks.

The [historical Voxelworld 30-case sweep](../../experiments/voxel-worlds-003/evidence/voxel-pipeline-sweep-001/README.md)
tested 4/8/16 rows on one O2 image. Strip height alone made little difference
to most full intervals; preset 1 missed its 20 FPS floor in every tested mode.
Parallel rows reduced its raster median from about 8.9 to 4.8 ms, while the
complete interval remained about 54 ms. This is a useful example of optimizing
a slice that was largely hidden under transfer.

In the separate retro stream/PIPE1 firmware, 16/8/4 rows produced worst scene
P95 intervals 30.774/30.813/30.901 ms. Sixteen rows was the measured winner
there, by tens to hundreds of microseconds. That result does not qualify 32
rows or set a universal best size for a different scene/display implementation.

## 5. Window versus continuous stream

`LovyanSink` uses `pushImageDMA()` for each rectangle. `LovyanStreamSink`
sets one full-frame address window, then writes successive full-width bands
using `writePixelsDMA()`. Stream validates contiguous y order, starts at row
zero and holds exclusive LCD transaction ownership. Both send the same
153,600 pixel bytes for a full frame. Stream cannot silently accept sparse
damage rectangles or intervening LCD commands.

The [Stormglass v2 O2 A/B](../../experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/stormglass-v2-install-001/transport-stream-ab-001/PHYSICAL-TRANSPORT-AB-001.md)
measured 3,456 frames with matching software hashes. Stream improved pooled
median intervals by about 0.9 ms: v2a 46.082→45.179 ms and v2b
48.988→48.036 ms. Mean rates rose 21.562→21.890 and 20.443→20.682 FPS.
V2b's peak instantaneous rate did not improve even though its tail improved.

In the latest l/m/n preset-0 Lantern cohorts, stream versus window present
medians are 34.752 versus 35.297 ms, and complete medians 42.067 versus
42.827 ms. See the [configuration CSV](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/qualification-001/groups.csv).
The earlier Renaissance image showed small or negligible complete-rate
differences in several matched groups. Keep both transports available and
measure the current image; address-window savings are not a frame-rate multiplier.

## 6. Free-peer byte-order preparation: measured same-image gain

The [DMA candidate](../../experiments/voxel-worlds-003/prototype-dma-overlap-002/README.md)
is now integrated in the complete experimental target build. It moves the same
scalar swap before the preceding wait:

```text
DMA reads A
  render B -> compose/cache B -> swap free B -> wait for A -> submit B
```

Composition, dirty-cache comparisons and copies still operate on native
RGB565. Preparation checks that its range cannot overlap the pending DMA
borrow. Submission recognizes the prepared pointer/rectangle and avoids a
second swap. Repeated preparation, mismatched submission, invalid storage and
overlapping borrowed ranges reject; error cleanup cancels prepared state.
The default `Sink::prepare()` hook is a no-op for other sink implementations.
Final drain and first-frame OTA confirmation remain required.

The [live-control design](../../experiments/voxel-worlds-003/prototype-dma-overlap-002/RUNTIME-CONTROL.md)
is implemented as default-off `prepare 0/1`, allowing both modes to run on the
same image. Effective mode is reported by status and `bench_begin`, survives
strip, damage, transport and scene changes, and cannot change during an active
benchmark. The [pipeline](../../src/display/pipeline.cpp),
[ESP32 sinks](../../src/display/esp32.cpp) and
[runtime command/telemetry](../../src/platform/esp32/main.cpp) are the integrated
sources. The isolated preparation-only and combined patches remain provenance
artifacts; do not reapply them to this already integrated source.

`prepare_us` records conversion CPU work explicitly; `submit_us` measures
legacy conversion plus submission when disabled, and direct submission when
enabled. The new sample field costs **512 bytes** for 128 stored samples, plus
adapter metadata and one eight-byte `FrameStats` counter. It allocates no new
pixel buffer and performs no per-frame heap allocation. The complete target
build has 42,820 B linked static RAM, an increase of 576 B over the prior l/m/n
image; its BIN is 778,800 B, an increase of 1,328 B. These aggregate deltas include
metadata/alignment and are not runtime heap measurements. The scene arena stays
101,376 B and two 16-row strips use 20,480 B. The completed matrix observes minimum sampled free heap 127,552 B and largest block 86,004 B; these are not future allocation guarantees.

Host validation covers 120 exact frames across both adapters, preparation
off/on, rows 1/4/7/8/16/32, composition, dirty-cache/skips, damage and failure
recovery; the existing 60-frame adapter suite also passes. The live-control
firmware-source model passes five cases and retains a 720-record synthetic
transcript, including exact off/on image/state hashes and rejection during
warmup/collection/dump. These establish software behavior, not device timing.

The [installed candidate report](../../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md)
records clean source `49c8377`, source tree `ada9e830…5028b86`, app
`a367498a…b08bde`, the full O3-application/O2-dependency build log and archived
package. Retained installation, first-frame self-test, normal running/selected
VALID slot `0x190000`, source-matched 21-record native oracle set and live
preparation-off preflight have passed. The separate completed ABBA audit establishes the timing improvement below.

The [strict same-image ABBA rig](../../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/README.md)
now varies and groups preparation explicitly. It runs Lantern, Amber and
interleaved Breakwater at preset 0 with window/stream transports: six fixed
configurations, each ordered off/on/on/off, with two cohorts per mode. Thirty
warmups precede 96 measured fixed steps per cohort, giving **24 cohorts / 2,304
timed frames**. Native 320×240 output, 16-row strips, worker settings, palettes,
parameters, horizon, HUD/damage/cap and 240/40 MHz clocks are held fixed.

Package/retained-install/live MAC/source/VALID-slot gates precede configuration.
The analyzer audits effective modes, all raw begin/sample/end bodies, actual
raw temporal ABBA order, no intervening timed commands, native final hashes and
complete pixel/submission counts. Eight offline test groups pass, including
raw-order mutations with unchanged IDs/bodies. The completed
[physical report](../../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/PERFORMANCE-RESULTS-001.md)
records **2.053–3.058 ms (3.60–7.27%) lower complete interval medians** across
all six groups. P95 and maximum improve in every group and both repetitions
have the same direction. All 24 final software frame/state pairs match exact
native references. Preparation-on stream present medians are 32.070–32.375 ms;
complete frames still take 39.012 / 54.861 / 42.923 ms for Lantern / Amber /
interleaved Breakwater. Every sample passes 12 FPS; none reaches 28 FPS. This
short timing matrix does not replace motion review, LCD readback, touch checks
or endurance.

Its deterministic model uses fifteen strips, 270 µs rendering, 200 µs scalar
swap, 10 µs submission and 2,048 µs transfer per strip. Moving preparation
reduces **simulated** presentation from 34.140 to 31.340 ms while retaining
3.000 ms conversion work. The 2.800 ms saving is not a forecast: SRAM
contention, library waits, scene cost and scheduling must be measured on target.
This model remains separate from the completed physical measurements above.

The existing [aligned pair-swap implementation](../../src/display/byte_order.cpp)
is another exact alternative. It transforms two RGB565 pixels per 32-bit
operation, preserves odd tails and falls back on unsuitable alignment. The
[byte-order evidence](../../tests/display/evidence/byte-order.json) includes
all 65,536 values, guards/involution, sanitizers and Xtensa O2 compilation.
Its shorter assembly loop is a reason to test it after isolating overlap,
not evidence of a physical speed gain. Keep scalar preparation first so
scheduling and conversion-kernel changes can be distinguished.

## 7. Core allocation and memory bandwidth

The same persistent `Esp32Rows` worker supports update compute and row raster
jobs sequentially. Main and worker own disjoint ranges and join before later
code mutates job state or submits its output. A scene must dispatch work to use
the update worker; enabling the setting alone does not create parallelism.

The latest same-image Breakwater comparison demonstrates this: the serial
variant stays around 18.737 ms update / 55.115 ms complete interval with either
compute setting. Interleaved worker mode reaches 9.088 ms update / 45.786 ms
complete interval, about 51.5% and 16.9% reductions. Grouped-four is effectively
tied at 9.099 / 45.791 ms. These are schedule/projection gains, not DMA gains.
See the [kernel matrix](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/kernels-001/groups.csv).

CPU and DMA share internal memory bandwidth. Moving conversion into the DMA
window may add contention; splitting tiny row tasks may add notification/join
overhead. Record main/worker render time, join time, update time and complete
interval rather than inferring useful work from task-busy counters. Do not
nest row and compute jobs on the one worker.

The [tick-sampled observations](../../experiments/voxel-worlds-003/evidence/dma-prepare-physical-001/cpu-occupancy-001/README.md)
re-audit the completed DMA capture and pool each pair of cohorts by tick
counts. Core 1 is non-idle at 95.02–97.14%; core 0 at 10.04–32.82% across these
twelve mode/configuration groups. The sampler compares the running task with
the core's idle task at the FreeRTOS tick. Busy polling and driver waits count
as non-idle, so these percentages are not useful arithmetic occupancy, CPU
cycles, power or a promise of spare concurrent capacity. Preserve that limit
when using the result to choose worker experiments. Amber's historical DMA
reference update did not dispatch the compute worker; core 0 chiefly handled
its raster jobs. The newer Amber003 worker measurement is a different image and explicitly dispatches a joined projection job. Its [same-image follow-up](../../experiments/voxel-worlds-003/evidence/amber003-followup-001/README.md) changes only compute 0→1 on the same alias across three presets and N1/N4: complete P50 is 15.46–16.69% lower, with all matched repeats improving complete tails. That joined update still finishes before presentation; it does not overlap projection of the next image with SPI.

The current 101,376-byte scene arena contains 16,384 bytes of heights, 8,192
packed-material bytes and a 76,800-byte indexed image. Two 16-row strips add
20,480 bytes: **121,856 bytes** for that scene-plus-strip storage, before
objects, palettes, RTOS, telemetry, driver state and stacks. Baseline l/m/n
sample minima are 128,128 bytes free internal heap and an 86,004-byte largest
block. The later DMA image observes 127,552/86,004 B. Neither figure is
interchangeable with nominal 327,680-byte DRAM.

Generic exact dirty-tile comparison additionally needs a full RGB565 cache,
153,600 bytes. That cache alone exceeds the current measured free heap and
largest block, and is not implicitly admitted by the target. The current voxel
camera frames generate/transmit every pixel; partial updates need genuinely
unchanged screen regions or a different explicit storage plan. Controller
scrolling is not part of the qualified Foundation paths described here.

## Experimental producer/front split: overlap requires another ownership proof

The current joined worker accelerates one projection and returns before presentation. The [double-index002 specimen](../../experiments/voxel-worlds-003/prototype-voxel-double-index-002/README.md) instead prepares a future indexed image on a persistent core0 producer while core1 owns the displayed front. Its existing maps/front occupy 101,376 B; a separate native back image requests **76,800 B**, excluding task/control resources. Split storage avoids demanding one contiguous 178,176-byte block. It does not create free SRAM or guarantee allocation from the observed 86,004-byte largest block.

The producer receives copied contexts and palette, writes only back, publishes readiness, and never calls LCD APIs. Front image, palette and camera/horizon/frame metadata must remain one immutable snapshot. The explanatory serial `U+P` versus overlapped `max(U,P)` model excludes contention, startup, publication and drain; it is not a timing forecast. Re-presenting the same front is not a newly generated frame. Record displayed generation/sequence separately from producer simulation steps and control latency; diagnostic image/state hashes stay outside timed publication. Owner promotion is allowed only when the previous front lease and final DMA drain have ended. One prepared frame of latency, job acceptance/backpressure and input/control sampling must be explicit. The ordinary synchronous compute executor cannot be nested inside this dedicated producer. No published target FPS improvement is claimed.

The FreeRTOS adapter keeps control/synchronization storage alive through the producer's final release-store completion acknowledgement. Its subsequent `vTaskDelete(nullptr)` may defer RTOS stack/TCB reclamation to idle tasks. Owner-memory quiescence and allocator recovery are distinct. Stop/synchronization failure quarantines borrowed storage rather than freeing it. Host lifecycle/DMA models and real SDK compilation pass, but cannot establish physical contention or task cleanup.

The separately gated [admission probe](../../experiments/voxel-worlds-003/prototype-async-admission-001/README.md) tests the prerequisite before any display integration. It drains existing work, saves bounded scalar controls, releases only Scene, allocates back first, reuses the existing arena, completes one copied three-context job, stops/destroys control, frees back, then restores a **fresh frame 0** synchronous scene. Restoration explicitly reprojects with saved parameters/horizon; setting an unchanged App horizon alone can return early and leave default-parameter pixels. Camera/time continuity is not promised by this probe.

Its classic target accounting requests 76,800 B back + 2,272 B aligned control + 8,192 B stack + 344 B API TCB type = **87,608 nominal extra dynamic bytes**, before allocator overhead, fragmentation and deferred cleanup. The actual dynamic TCB request is not proved by the API type size. The copied backend is now installed on clean 3c. Its [physical campaign](../../experiments/voxel-worlds-003/evidence/async-admission-results001/report-003/REPORT.md) passes 14/14 gated allocation/job/cleanup cycles:14jobs/42contexts/126phase rows. Actor-active free/largest are 39,648/14,324 B; every restored/settled snapshot returns to 126,996/86,004 B. Observed released→active charges87,672 B include allocator costs; Scene release recovers324 B. A separate200 B gap before first entry remains unexplained. Producer/owner remaining-stack minima7,416/3,836 B. These observations qualify this image's finite admission and recovery, not displayed overlap, arbitrary future allocation or exact RTOS reclamation timing. The probe never displays its prepared image or reports a speedup. These contracts and failure paths are reusable even if the eventual pipeline proves slower.

The later [finite async-display core](../../experiments/voxel-worlds-003/prototype-async-display-001/README.md) implements the next ownership stage without changing App/Pipeline APIs. A fieldwise Sink bridge connects a private Pipeline/SerialRows to the live Sink contract; it adds no implicit swap or borrow. Core0 produces back while core1 expands and submits front, then promotes only after the last real wait. Distinct displayed/prepared sequences and control revisions expose the one-prepared-frame latency and final unshown result. Its bounded runner accepts 1…128 presents with one reusable packet, no per-frame UART or sample allocation.

That portable specimen passes 240 exact RGB565 frames/600 contexts and 8,400 held-strip lease assertions with a real host producer; boolean I/O failures drain before stop. Classic SDK O3 objects retain the methods and bind 253 dependencies plus the compiler executable. Session/packet/frame-result sizes are 152/640/184 B; the finite runner's static compiler frame is 912 B, not a call-chain peak or physical high-water mark. It uses the older Amber002/current-M projection, so a future A/B must name that difference from Amber003. Full target command integration, physical overlap, unique-frame cadence and input latency remain pending; this core is not an installed async renderer.

The physical `heap_min` reading is also scoped carefully: the SDK adds historical low-water marks from individual capability-matching regions, potentially reached at different times. The observed33,816 B sum is not an exact simultaneous global minimum or phase peak. The [SDK note and bound header identity](../../experiments/voxel-worlds-003/evidence/async-admission-results001/SDK-MINIMUM-SCOPE.md) preserve that distinction. Free heap and largest contiguous block remain separate observations;39,648 B total does not imply one39,648 B allocation is available when the largest block is 14,324 B.

## 8. Catch-up scheduling can obscure the result

The completed batch 002 experiment now demonstrates the catch-up cost on the
device. Ordinary cap-0 average FPS is 18.74→25.00 for Lantern, 8.55→18.22 for
Amber and 14.25→23.40 for interleaved Breakwater. In each 96-present Amber
control cohort, 192 simulation steps were dropped and 1,631,297 µs of elapsed
time was clamped; the corresponding batched cohorts record zero of both.
Breakwater's 20 dropped steps become zero. See the
[raw counters and comparisons](../../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/trace-abba-001/analysis.json).

A useful **explanatory model**, ignoring integer scheduling, clamps, caps and
route variation, is `T ≈ N×U + P` and `N ≈ T/Δ`, where `Δ=16.667 ms`, `U` is
the cost of one full update/projection, and `P` is non-update elapsed work.
This gives `T ≈ P/(1-U/Δ)` when `U<Δ`. It is not a fitted performance result.
Amber's roughly 21 ms update already exceeds one fixed-step period, so doing
another whole projection for each due step cannot catch up in that model.
The real firmware instead reaches its four-step limit, drops excess steps and
clamps long elapsed intervals. The measured controls show that saturation.

Batching changes the expensive term to one final projection plus the cheaper
state advances. It preserves every supplied context while reducing the work
that feeds back into the next accumulator pass. Fixed-N measurements hold the
contexts equal; normal traces deliberately allow the actual due-step count to
change with elapsed time. Their different final App frames are checked against
different exact native references. Never compare those endpoints as if they
were the same camera position or infer simulation rate from presented frames.

With batching off, interactive playback can perform up to four fixed
`App::step()` calls before one presentation, rebuilding the l/m/n indexed image
on each call. The historical benchmark used exactly one step per present;
the current `benchsteps` control supplies one through four. A good one-step
timing result therefore does not prove smooth normal playback when catch-up
repeatedly multiplies projection work.

The separate [exact update-batching candidate](../../experiments/voxel-worlds-003/prototype-voxel-update-batch-001/README.md)
retains every camera/time/state update but projects only the final image in a
batch for these static-map scenes. It passes 3,072 full-image/state native
comparisons, preserving 7,680 steps; update projection calls fall from 6,720
to 2,688 for its chosen 1/2/3/4-step mixture. Feedback scenes retain the
default sequential fallback. That first prototype is preserved independently;
the later batch 002 [complete physical report](../../experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/PHYSICAL-RESULTS-001.md)
records the shared-source integration, exact fixed-N and ordinary traces,
observed target stack/heap and remaining motion/endurance gates. Single-step
timing still cannot prove a repeated-projection saving.

## 9. Preserve negative compiler and evidence findings

The DMA compile probe's global O3 attempt hit a GCC 8.4 internal compiler error
in LovyanGFX's floating gradient code. Application O3 with framework/library
O2 compiles successfully. Keep these optimization scopes distinct in the
manifest; a global flag can affect dependencies as well as the scene.

An initial constructor-only probe linked successfully but O3 and section
garbage collection discarded all candidate rendering methods. The corrected
probe uses volatile function/member pointers and a false runtime gate to
retain both sinks' prepare/submit methods, `Pipeline::present()` and scalar
swap. The [symbol receipt](../../experiments/voxel-worlds-003/prototype-dma-overlap-002/evidence/target-symbols-002.json)
proves all six are present in the ELF. The probe was not executed on hardware;
its 22,012-byte RAM / 312,709-byte linked-flash figures are framework-inclusive
probe sizes, not full application budgets. A successful link alone is too weak
to claim that the intended code survived optimization.

The live-control telemetry bound initially omitted the OTA build marker's
colon plus 64-character source-tree suffix. The [corrected receipt 002](../../experiments/voxel-worlds-003/prototype-dma-overlap-002/evidence/runtime-capacity-002.json)
uses the full marker and longest experimental ID: status is bounded to 1,421
bytes below its 1,535-byte formatting limit; the finish batch is 2,819 bytes
within its 3,001-byte reservation, leaving 182 bytes. The older 001 receipt
and original embedded script output are retained as superseded evidence.
New fields must pass the actual format/ring bound, not just an average live row.

A later [signed-zero correction](../../experiments/voxel-worlds-003/evidence/amber003-physical-001/CAPACITY-CORRECTION-002.md) also preserves `-0.00000` in the current D37 main formatter bound: status 1,472 B and finish 3,292 B, leaving 109 B of its reservation. The admission event proof separately retains actual `%.6f` trailing zeros and signed zero, bounding begin/resource/end at 708/268/1,125 B including LF. Earlier undercounts remain archived as superseded calculations. These are host proof corrections; firmware and completed samples did not change.

## 10. Reproduce, integrate and compare without changing the experiment

The isolated probe checks below run from the repository root. The final
patch-application check belongs only in a matched pre-integration worktree;
current shared source already integrates that change:

```powershell
& experiments/voxel-worlds-003/prototype-dma-overlap-002/tools/build-runtime.ps1
python -m platformio run -d . -c experiments/voxel-worlds-003/prototype-dma-overlap-002/platformio.probe.ini -e dma-overlap-probe
python experiments/voxel-worlds-003/prototype-dma-overlap-002/tools/check_target_symbols.py
git apply --check experiments/voxel-worlds-003/prototype-dma-overlap-002/prepare-live-control.patch
```

The PowerShell tool discovers CMake on PATH or Visual Studio 2022 Build Tools.
The probe command compiles an isolated incomplete application; never upload
that probe. The generators write only their experiment directories. Apply the
reviewed combined patch to a matched experimental worktree, build the complete
`cyd-serial-ota-stormglass-lmn` resident-OTA lane, and package into a fresh
directory with the normal fingerprint/manifest gates. Keep the rollback hook,
receiver protocol, slot layout, first-frame self-test and final VALID check.
The [operator guide](../../experiments/voxel-worlds-003/serial-ota-prototype/QUALIFICATION.md)
and [current next experiments](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/NEXT-EXPERIMENTS.md)
give the installation and campaign boundaries. The live-control image passed
the complete build/installation/physical gates in the completed DMA report;
a newly changed image must repeat its own admission gates.

For the same-image DMA A/B, keep 240/40 MHz, seed, preset, palette, parameters,
horizon, strip height, raster/compute workers, HUD, cap and damage fixed. Select
the mode between cohorts, confirm both status and `bench_begin`, and use
repeated ABBA ordering to expose drift. Begin with the three primary scenes,
both transports, preset 0 and two repeats per mode: 24 cohorts / 2,304 timed
frames at 96 samples each. This matrix is complete in the DMA report; its
strict rig explicitly groups the prepare mode. Keep any repeat captures in
fresh directories and preserve invalid/missed runs rather than mixing modes.

Collect the complete correlated begin/sample/end sequence, full source/image
provenance, exactly one fixed step, all 76,800 pixels and submission counts,
state/frame hashes, interval P50/P95/P99/max, prepare/submit/wait/present times,
worker/join costs, service gaps, heap/largest block and stack high-water.
Do not send status or configuration traffic inside timed cohorts. Compare
the native final oracles and obtain LCD readback/owner motion review separately.

The [l/m/n rig guide](../../experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/README.md)
documents the offline plan, single-owner non-reset COM28 link, strict raw-UART
audit and parameter/palette mappings. It verifies mission MAC, clocks,
manifest/installation receipt, source-tree fingerprint and VALID slot before
configuration. Never identify a board from its COM number alone. Existing
owner authorization covers the mission's resident updates; subagents do not
open ports.

To regenerate the completed physical tables without opening UART:

```powershell
python experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/write_report.py
python experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/analyze_final_campaign.py
```

Accept a pipeline change from measured complete-frame tails, output parity,
memory/service stability and scene motion. Keep shorter draw distance, fewer
layers, alternate materials and other visual approximations explicit optional
variants so an exact scheduling experiment is not confounded by less work.
