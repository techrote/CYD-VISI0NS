# Voxel performance roadmap 002

**Evidence base:** candidate 002, source `8230fe14ee64f8f71447dedc64145faad7d25c5c`, physically installed on the mission CYD at 240 MHz CPU / 40 MHz LCD SPI. The original matched campaigns, strip sweep, two repeated raster-parallel sweeps, two complete transport sweeps, and one failed partial transport attempt are retained under `../evidence/camera-route-002/`. All physical comparisons use seed `1464816204`, X/Y `0.5`, cap 0, 30 warm-up frames, 96 measured frames per window, and the same three world presets. The strip sweep compares 4/8/16 rows; the parallel and transport comparisons use 16 rows. The transport comparisons use `compute=1, parallel=1`.

## Current measured envelope

The best measured full-screen configuration for each world is `rows=16, compute=1, parallel=1, transport=stream`. Two complete six-window cohorts now support a stream improvement in reported FPS and p95 interval in all three worlds. The Cloudsea p50 gain varies substantially between cohorts, and all paths still send the full pixel payload.

| World | Reported present FPS | Interval p50 / p95 | Sim p50 | Raster p50 | Submit p50 | Wait p50 | Present p50 | Transfer ownership p50 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Cloudsea Archipelago | 21.738 | 46.003 / 46.038 ms | 9.407 ms | 13.852 ms | 2.680 ms | 17.788 ms | 35.163 ms | 33.944 ms |
| The Amber Rift | 19.230 | 52.001 / 52.053 ms | 16.563 ms | 4.862 ms | 2.672 ms | 25.824 ms | 34.076 ms | 33.398 ms |
| Lumenopolis | 21.499 | 46.817 / 47.099 ms | 10.955 ms | 4.897 ms | 2.683 ms | 25.776 ms | 34.088 ms | 33.410 ms |

Each window rendered and transmitted all 76,800 pixels per frame: 7,372,800 transmitted pixels over 96 frames, or 153,600 RGB565 bytes per frame. Every full-screen configuration kept this same payload. At 40 MHz, the pixel bytes alone have a theoretical uninterrupted transfer time of 30.72 ms per frame. The measured transfer-ownership p50 is 33.4–33.9 ms in the stream cohort; completion-observed p50 is 34.0 ms for Rift/Lumenopolis and 35.1 ms for Cloudsea. `present_us`, `transfer_ownership_us`, `wait_us`, and the frame interval describe overlapping pipeline phases; do not add them as independent costs. The direct end-to-end interval remains the cadence metric.

The 24 FPS target is 41.667 ms per frame. Relative to the best measured p50, Cloudsea needs another 4.336 ms, Lumenopolis 5.150 ms, and the Rift 10.334 ms. A 30 FPS target is 33.333 ms, already below the observed completion and transfer-ownership times for the unchanged full-screen payload. Reaching 30 FPS therefore requires a measured reduction in transmitted work or another qualified display strategy; CPU-only acceleration cannot cross the present full-frame transfer floor.

The old 6-window serial/compute campaigns established the compute benefit. With `compute=1, parallel=0, rows=8, transport=window`, median intervals were 51.003 ms Cloudsea, 53.000 ms Rift, and 47.946 ms Lumenopolis. Computation reduced simulation p50 from 16.435 to 9.413 ms in Cloudsea, 30.394 to 16.562 ms in Rift, and 19.301 to 10.962 ms in Lumenopolis in the strip cohort. The scene Arena remains 101,376 bytes and is fully used by the height map, packed materials, and indexed projection.

## Completed physical comparisons

### Strip size: fewer submissions help setup time, not the full cadence consistently

The single 18-window strip sweep compared four, eight, and sixteen rows with `parallel=0`, `transport=window`, and serial/compute projection. The following rows compare compute-enabled eight-row and sixteen-row windows:

| World | Rows 8 → 16 interval p50 | Reported FPS | Present p50 | Submit p50 | Wait p50 | Submissions per frame |
|---|---:|---:|---:|---:|---:|---:|
| Cloudsea | 51.003 → 51.000 ms | 19.606 → 19.623 | 40.363 → 39.927 ms | 3.937 → 3.313 ms | 8.635 → 9.946 ms | 30 → 15 |
| Rift | 53.000 → 53.000 ms | 18.867 → 18.867 | 35.145 → 34.898 ms | 3.892 → 3.284 ms | 20.119 → 21.453 ms | 30 → 15 |
| Lumenopolis | 47.946 → 47.028 ms | 20.987 → 21.251 | 35.173 → 34.937 ms | 3.899 → 3.287 ms | 20.163 → 21.455 ms | 30 → 15 |

Sixteen rows consistently cut about 0.61 ms from submit p50 and 0.24–0.44 ms from present p50, while `wait_us` rose about 1.3 ms. The full interval was effectively unchanged in Cloudsea and Rift; the 0.918 ms Lumenopolis improvement is from one cohort and needs a repeat before claiming it is a durable cadence gain. Four-row strips were worse: 60 submissions per frame, with compute-enabled p50 intervals 52.998 ms Cloudsea, 53.000 ms Rift, and 48.091 ms Lumenopolis. The image hashes stayed exact. Strip selection changes transaction overhead, not pixel bytes.

### Parallel raster: repeatable interval gain only in Cloudsea

Two independent six-window cohorts compared `parallel=0` and `parallel=1`, holding `compute=1`, `rows=16`, and `transport=window` fixed. Each window measured 96 frames. Both runs matched the same state/frame oracle exactly, with no telemetry drops.

| World | Parallel off interval p50, runs 1 / 2 | Parallel on interval p50, runs 1 / 2 | Interval change | Raster p50 off → on | Present p50 off → on | Wait p50 off → on |
|---|---:|---:|---:|---:|---:|---:|
| Cloudsea | 50.996 / 50.996 ms | 46.988 / 46.989 ms | −4.008 / −4.007 ms | 25.727 / 25.729 → 14.082 / 14.080 ms | 39.929 → 35.704 ms | 9.946 → 17.383 / 17.384 ms |
| Rift | 53.001 / 53.001 ms | 52.993 / 52.994 ms | −0.008 / −0.007 ms | 9.349 / 9.350 → 4.975 ms | 34.899 → 34.509 / 34.512 ms | 21.456 → 25.471 / 25.476 ms |
| Lumenopolis | 47.016 / 47.009 ms | 47.001 / 47.008 ms | −0.015 / −0.001 ms | 9.325 / 9.326 → 4.960 / 4.987 ms | 34.936 / 34.937 → 34.559 / 34.594 ms | 21.460 / 21.461 → 25.493 / 25.439 ms |

Cloudsea's interval improvement repeats at about 4.0 ms (roughly 7.9%). Its raster p50 falls by 11.65 ms, but the end-to-end interval improves by only 4.0 ms because the rest of the render/present pipeline overlaps; wait p50 grows by about 7.44 ms. For Rift and Lumenopolis, parallel raster nearly halves raster time but changes median interval by only 1–15 µs. Lumenopolis p95 interval improved by about 0.69–0.75 ms, although its p50 did not. This is evidence to keep parallel raster enabled for Cloudsea specifically, not to enable it globally based on raster counters alone.

Parallel work reuses the existing synchronous row worker. Worker-render p50 was 12.185 ms for Cloudsea and about 4.38–4.40 ms for Rift/Lumenopolis; join p50 was 0.531 ms, 0.098 ms, and 0.038–0.041 ms respectively. Core tick attribution shifted from roughly 19.6% to 47.9% on core 0 in Cloudsea, with core 1 near 95.5%. Rift moved from about 30.8% to 39.4% on core 0; Lumenopolis from about 23.4% to 33.2–33.6%. This confirms additional useful overlap/work on core 0, but does not remove the display phase.

### Window versus stream: two complete comparisons confirm the improvement

Two complete six-window transport sweeps compared `window` and `stream` at `compute=1, parallel=1, rows=16`. In both, exact output matched, each mode sent the same 76,800 pixels per frame, and each mode used 1,440 submissions per 96-frame window. Stream avoids repeating address-window setup; it changes setup time, not the pixel payload.

| World | Complete run | Reported FPS, window → stream | Interval p50, window → stream | Interval p95, window → stream |
|---|---:|---:|---:|---:|
| Cloudsea | sweep 001 | 21.547 → 21.738 | 46.019 → 46.003 ms (−0.016 ms) | 47.023 → 46.038 ms (−0.985 ms) |
| Cloudsea | sweep 003 | 21.485 → 21.738 | 46.976 → 46.004 ms (−0.972 ms) | 47.031 → 46.038 ms (−0.993 ms) |
| Rift | sweep 001 | 18.967 → 19.230 | 52.994 → 52.001 ms (−0.993 ms) | 53.038 → 52.053 ms (−0.985 ms) |
| Rift | sweep 003 | 18.967 → 19.230 | 52.994 → 52.001 ms (−0.993 ms) | 53.038 → 52.053 ms (−0.985 ms) |
| Lumenopolis | sweep 001 | 21.275 → 21.499 | 47.007 → 46.817 ms (−0.190 ms) | 47.168 → 47.099 ms (−0.069 ms) |
| Lumenopolis | sweep 003 | 21.275 → 21.499 | 47.007 → 46.817 ms (−0.190 ms) | 47.168 → 47.099 ms (−0.069 ms) |

Both complete runs show higher reported FPS and lower p95 interval with stream in all three worlds. Stream lowered submit p50 by 0.529–0.580 ms and present p50 by 0.432–0.545 ms; wait p50 increased by 0.301–0.442 ms. The direct interval gain is not one-for-one with the submit/present reduction because phases overlap and more of the work is observed in wait. Rift's p50 gain repeats at 0.993 ms; Lumenopolis repeats at 0.190 ms. Cloudsea's p50 gain varies from 0.016 to 0.972 ms even though its p95 gain is consistent at about 0.99 ms. Keep stream as the best measured transport, while retaining the direct interval and per-world qualification caveat. The result still does not reduce pixel bytes or reach 24 FPS.

An intervening attempt, `physical-transport-sweep-002`, is **incomplete and excluded**: it captured only the first 96-frame window before serial parsing stopped on a malformed JSON record during the next window. The raw bytes are preserved in that directory. This is a capture failure, not a measured renderer regression. The subsequent `physical-transport-sweep-003` completed all six windows and independently confirmed the transport results above. Its reported FPS changes were Cloudsea 21.485→21.738, Rift 18.967→19.230, and Lumenopolis 21.275→21.499; frame/state hashes matched across transport modes.

## Memory and stability constraints

Across the strip, parallel, and transport sweeps, the lowest reported free heap was 129,748 bytes, the lowest largest contiguous block was 86,004 bytes, the loop stack high-water mark was 4,092 bytes, and the worker stack high-water mark was 3,500 bytes. These values were unchanged by parallel raster and transport mode. The implementation reserves two 16-row DMA buffers of 10,240 bytes each even when configured for eight rows; changing the logical strip size did not allocate another pair or increase heap use. Parallel raster reused the row worker and did not show an added worker stack or heap allocation.

Treat the 86,004-byte largest block as the limit for a single new allocation, not the total 129,748-byte free heap. A 320×240 RGB565 frame cache needs 153,600 contiguous bytes and cannot fit. Avoid full-frame RGB565 buffers and other large allocations. Any future tile/hash or lookup structure must report requested size, post-allocation free heap and largest block, plus repeat-run stack high-water marks. Do not overclock; all results are at the established 240/40 MHz settings.

## Prioritized next experiments

### 1. Prove whether any current world can safely avoid full-screen transfer

The present renderer has no safe `Scene::contentBounds`; setting damage mode currently remains a full-frame update. Camera rotation, parallax, animated sky, and projected geometry can change pixels across the view. A static rectangle or optimistic bounding box is not sufficient. This is the next untested high-value experiment: add a passive changed-region measurement to an experimental candidate, without skipping any pixels, and record changed 8×8 or 16×16 tile counts / row spans for the three fixed routes. Use `rows=16`, `compute=1`, `parallel=1`, `transport=stream` (the best measured full-screen settings), with seed `1464816204`, X/Y `0.5`, cap 0, the established per-world palettes, 30 warm-up and 96 measured frames. Keep the measurement storage bounded (for example, a prior-frame tile signature map); explicitly account its allocation and do not assume a signature is a proof of exact pixel equality.

**Predicted win:** none from passive measurement. It determines whether safe dirty rectangles could reduce the 76,800-pixel payload. If almost all tiles change each frame, stop the partial-update path for these worlds. If large stable areas exist, prototype conservative old/new changed bounds and coalesce them into row spans before trying small tiles, because per-tile address-window commands can erase saved transfer time.

**Risks:** a false unchanged classification leaves stale LCD GRAM pixels; a hash collision is not proof; too many rectangles can raise submit time and interrupt streaming. Camera motion could make the region dynamic even when the world geometry is static.

**Acceptance evidence:** first demonstrate stable-region coverage without skipping writes; then compare candidate pixel/tile output against an exact full-render oracle over at least 4,000 route frames and capture hardware LCD readback at motion, turn, collision, and scene-transition boundaries. Only then run paired 96-frame transfer windows. Require unchanged visual output, actual transmitted-pixel reduction, no tearing/stale pixels, zero telemetry loss, and a p50 interval improvement beyond repeat noise. A 30 FPS goal needs a measured path below 33.333 ms; the present full-frame completion evidence does not meet it.

### 2. Profile and reduce the compute-side critical path, starting with Lumenopolis

The best stream setting still reports simulation p50 of 10.955 ms in Lumenopolis and 9.407 ms in Cloudsea; Rift is 16.563 ms. Instrument candidate subphases (route/camera update, voxel projection/material lookup, and Cloudsea sky/cloud field) without adding a full-frame cache. Start with Lumenopolis because its 46.817 ms interval is nearest to 24 FPS and it needs about 5.15 ms less p50; then test Cloudsea, whose parallel raster mode already supplies a repeatable 4 ms interval gain. Profile the Rift separately because it needs over 10 ms to reach 24 FPS.

**Settings:** use `rows=16, compute=1, transport=stream`; `parallel=1` for Cloudsea and parallel off/on as an explicit Rift/Lumenopolis pair. Hold camera seed, X/Y, palette, clock, and 96-frame windows fixed. For each individual algorithmic change, compare both exact output and a matched prior image; retain a quality approximation only as a named opt-in mode.

**Predicted win:** recover up to several milliseconds if the measured critical path is inside projection/update or the Cloudsea dynamic overlay. Raster acceleration alone has already demonstrated that an 11.65 ms Cloudsea raster reduction yielded only about 4 ms interval improvement and that 4.35 ms raster reductions in Rift/city yielded no meaningful p50 interval gain.

**Risks:** overlapping work can absorb stage reductions into `wait_us` with no cadence gain; approximations can alter terrain edges, cloud movement, or camera coherence; instrumentation itself can perturb timings. Keep stage counters separate and judge success by repeated interval p50/p95, not a single internal counter.

**Acceptance evidence:** at least two matched 96-frame cohorts per candidate, oracle and physical visual review, no heap/largest-block regression, zero telemetry loss, and a repeatable interval improvement beyond measurement noise. Keep `parallel=1` for Cloudsea based on the repeated evidence; keep it optional for Rift and Lumenopolis unless a new end-to-end comparison shows a real cadence benefit.

### 3. Continue panel submission work only when it can change the interval

Sixteen rows already halves submissions relative to eight rows and reduces submit p50 by roughly 0.6 ms; the two stream sweeps show a further 0.53–0.58 ms submit reduction. The strip sweep showed little or no repeatable end-to-end benefit from row size alone. Avoid another broad strip-size sweep. If the panel remains the limit, a later display experiment should measure bus occupancy and DMA completion against the same unchanged pixel payload, rather than treating a lower `submit_us` as a throughput win.

## Reproduction and interpretation notes

- The original matched physical campaigns are `physical-campaign-001/` and `physical-campaign-002/`.
- Strip sweep: [`physical-strip-sweep-001/`](../evidence/camera-route-002/physical-strip-sweep-001/).
- Repeated parallel sweeps: [`physical-parallel-sweep-001/`](../evidence/camera-route-002/physical-parallel-sweep-001/) and [`physical-parallel-sweep-002/`](../evidence/camera-route-002/physical-parallel-sweep-002/).
- First complete transport sweep: [`physical-transport-sweep-001/`](../evidence/camera-route-002/physical-transport-sweep-001/).
- Failed partial transport capture (excluded): [`physical-transport-sweep-002/`](../evidence/camera-route-002/physical-transport-sweep-002/).
- Second complete transport sweep: [`physical-transport-sweep-003/`](../evidence/camera-route-002/physical-transport-sweep-003/).
- Candidate/source/board provenance and image hashes: [`camera-route-002 README`](../evidence/camera-route-002/README.md).
- Pipeline constraints: [`DISPLAY.md`](../../../docs/DISPLAY.md); world projection and camera source: `../../../src/population/worlds.cpp`.

Never sum `sim_us`, `raster_us`, `submit_us`, `wait_us`, `present_us`, and `transfer_ownership_us` as disjoint durations. Report the direct `interval_us` distribution alongside stage counters, transmitted pixel count, and resource minima. A throughput claim must state whether it is a repeated interval result, a single cohort, or only a stage-time reduction.
