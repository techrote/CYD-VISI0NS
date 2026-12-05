# Voxel projection optimizer review

**Scope.** Read-only review of [`tidelock.cpp`](../../../src/population/tidelock.cpp) and [`worlds.cpp`](../../../src/population/worlds.cpp) for the classic CYD ESP32 at the qualified 240 MHz CPU / 40 MHz LCD SPI clocks. This report proposes experiments and contains no implementation. Candidate 004's Tidelock presets have since been physically measured on a 16-row, parallel-span, window-transport path; the measured benefit and limits are recorded in [`physical-qualification-004.md`](../../voxel-worlds-001/research/physical-qualification-004.md). A matched Tidelock stream-transport cohort is still outstanding.

## What the measurements allow

The best measured Worlds path is 16-row strips, compute enabled, parallel raster enabled, stream transport. In the repeated stream cohort, Cloudsea / Rift / Lumenopolis present at **21.738 / 19.230 / 21.499 FPS** with interval p50 **46.004 / 52.001 / 46.817 ms**. Simulation p50 is **9.407 / 16.563 / 10.955 ms**; raster p50 is **13.803 / 4.862 / 4.897 ms**. Full-frame transfer ownership is **33.398–33.944 ms** and all 76,800 RGB565 pixels are still sent. The 40 MHz wire-time lower bound for those 153,600 bytes is 30.72 ms.

That leaves **4.34 ms (Cloudsea), 10.33 ms (Rift), and 5.15 ms (Lumenopolis)** of direct interval reduction to reach 24 FPS. A 30 FPS cadence is 12.67–18.67 ms below these measured intervals and also below the observed full-frame completion time. Projection-only work can help 24 FPS if it lands on the critical path, but cannot credibly promise 30 FPS while sending every pixel. More CPU speed is not a substitute for reducing display work. Do not add a partial-update path until exact unchanged output regions are proven; a signature or hash alone cannot prove pixels are unchanged.

Stage durations overlap. Use `interval_us` as the cadence result; do not add simulation, raster, present, wait, and transfer counters together. The roadmap's two transport cohorts and parallel-raster comparisons, including their interpretation, are in [`performance-roadmap-002.md`](../../voxel-worlds-001/research/performance-roadmap-002.md).

## Ranked candidates

| Rank | Candidate | Likely end-to-end value | SRAM / image risk | Why it merits a trial |
|---:|---|---|---|---|
| 1 | Exact vertical-elevation recurrence in the per-pixel voxel fill loops | Medium for computation-heavy scenes; must be measured | None; exact if signed truncation is preserved | Avoids a variable multiply plus constant-divide sequence for every filled pixel in `Worlds::projectColumns`; Tidelock computes the same type of elevation for every pixel in its inner fill loop. |
| 2 | Skip Tidelock elevation work for materials that never read it | Low-to-medium, scene-dependent | None; exact | Tidelock computes `elevation` before the material branches, although Water, Mud, and Crystal do not use it. Only Sand, Strata, and Basalt need it for current shading. |
| 3 | Simplify exact reciprocal division correction | Low, broad and safe | None; exact | `divideByDepth` uses `floor(65536/z)`. With its bounded numerator below 65,536, the estimate cannot be high and can be at most one low; the downward-correction loop is unreachable and upward correction needs at most one step. |
| 4 | Compare contiguous and current interleaved worker column assignment | Unknown; potentially useful under imbalance/contention | None; exact | `ComputeExecutor` splits work in half; both voxel projectors map those halves to alternating physical columns. A contiguous split may improve memory locality, while interleaving may balance terrain-dependent ray cost. The camera and projected pixels need not change. |
| 5 | Profile Cloudsea sky shading before changing it | Medium raster opportunity in Cloudsea only | Current exact route needs no new storage; LUT expansion has material SRAM/flash risk | The unoccluded sky path evaluates two sine fields and per-pixel sun/star math. Cloudsea's measured raster cost is much higher than the other worlds, but parallel raster already recovers only about 4 ms of end-to-end interval despite an 11.65 ms raster-p50 reduction. |
| 6 | Conservative exact dirty-region transfer | Highest possible gain, lowest confidence, highest correctness risk | High; an RGB565 previous-frame cache needs 153,600 contiguous bytes and does not fit the recorded 86,004-byte largest block | The only identified route toward a substantial display-bandwidth reduction. First passively measure exact changed pixels/tiles without skipping writes; moving cameras, animation, sun/cloud fields, and palette composition may invalidate most of the screen. |

### 1. Exact elevation recurrence

For one rendered vertical span, let `D` be 40 in Worlds or 220 in Tidelock, `z` the fixed outer-loop depth, and `y0 = ceiling - 1`. The existing value is `eye - trunc(((y - horizon) * z) / D)`. Initialize `n = (y0 - horizon) * z`, `q = trunc(n / D)`, and `r = n - D*q`. For each next pixel row, update `q -= z / D`, `r -= z % D`; if `r <= -D`, decrement `q` once and add `D` to `r`. Then `eye - q` is exactly the existing signed-truncation result. This recurrence replaces per-pixel multiplication/division with small integer updates. Implement it in a scratch branch first and compare the complete native rendered-frame hashes across negative, zero, and positive `(y-horizon)` ranges; state hashes alone do not include the composed RGB565 frame.

Worlds already avoids elevation on its `!needs_elevation` path. Apply the recurrence only to the branch that needs it. In Tidelock, first branch by span material and avoid generating elevation for Water, Mud, and Crystal; use the recurrence only for Sand, Strata, and Basalt. Require exact frame hashes for every preset and parameter endpoint before physical timing.

### 2. Exact reciprocal correction simplification

For `r = floor(65536/z)`, `floor(m*r/65536)` is never greater than `floor(m/z)`. Since `m < 65536`, the estimate is less than one quotient below the exact result, so a single `if ((q + 1)*z <= m) ++q` suffices. The preceding `while (q*z > m)` cannot run. Preserve absolute-value handling and sign restoration. Confirm the maximum numerator and depth bounds from each caller before relying on the proof, then compare exact frame hashes and inspect O2/O3 target code. This is an inexpensive clean-up candidate, not a likely standalone FPS breakthrough.

### 3. Worker layout

The current `interleave` mapping assigns even columns to one worker and odd columns to the other. This distributes adjacent rays across cores, which may balance geometry, but it also makes each worker's writes alternate across every image row. Compare it against contiguous column ranges, with the same serial/dual-core execution and synchronous join. Do not change ray math, output ordering, or display settings in this experiment. Judge by simulation p50/p95, worker time and join time, then by the direct interval; a faster projection counter alone is not a win.

### 4. Cloudsea sky path

The current cloud veil evaluates `sine` twice for each eligible sky pixel, then applies exact integer thresholding and palette blending. First count eligible pixels and instrument sky time separately from terrain projection. Keep the baseline two-sine result as the oracle. Do not assume a recurrence over phase is exact: the table-based `sine` function's quantization may make a mathematically equivalent oscillator produce different pixels. A precomputed field is acceptable only if its storage, lookup time, quantization, and complete frame equality are measured; adding another full native-resolution map would exceed the fixed 101,376-byte scene Arena.

## Reproducible experiment matrix

Use candidate 004 as the source baseline after physical installation and qualification. Keep seed `1464816204`, X/Y `0.5`, cap 0, 240/40 MHz clocks, palette, 16-row strips, stream transport, and 30 warm-up / 96 measured frames fixed. Capture two matched 96-frame cohorts per arm, with the existing six-window plan and no concurrent port traffic. Run all three Worlds presets; include all three Tidelock presets once its baseline is physically available.

| Experiment | Arms | Exactness gate | Primary comparison |
|---|---|---|---|
| Baseline repeat | `compute=0/1`; `parallel=0/1` with `compute=1` | Frame/state hashes repeat; no telemetry loss | Establish per-scene noise and verify the accepted full-frame cadence. |
| Elevation recurrence | baseline vs recurrence, one source change at a time | Native composed RGB565 hashes equal over at least 4,000 updates; include low/high camera and route turns | `sim_us`, `raster_us`, `interval_us` p50/p95; reject if only internal stages improve. |
| Tidelock elevation elision | baseline vs skip for Water/Mud/Crystal, then recurrence for remaining materials | Same per-preset exact hash gate, including fixed frame sequence | Scene simulation and complete interval; record all material spans encountered. |
| Reciprocal correction | baseline vs one-step correction | Exact frame hashes and target O2/O3 outputs | Projection simulation and direct interval; expect a small gain at most. |
| Worker assignment | interleaved vs contiguous, serial and dual-core | Exact output and frame order | Per-core render, join, simulation and interval; separate Cloudsea from Rift/city. |
| Sky decomposition | full baseline vs counters-only; then any exact optimization | Counters-only image hash unchanged; candidate frame hash must match unless clearly labelled approximate | Cloudsea raster and direct interval; no broad display changes in the same arm. |
| Dirty-region feasibility | passive exact changed-pixel/tile census; full writes remain enabled | No skipped pixels; compare each candidate region to exact RGB565 output, never trust hash alone | Changed fraction, rectangle count, transmit bytes and setup cost. Only then prototype updates. |

For every arm record source hash, firmware hash, `sim/raster/compose/submit/wait/interval` p50/p95/p99, per-core and join time where available, transmitted pixels and submissions, minimum free heap/largest block, stack high-water, and telemetry drops. Require unchanged image hashes for “exact” claims and repeated direct-interval gains above the matched baseline spread. Any approximation must be separately named and reviewed on the physical LCD.

## Recommendation

Start with the elevation recurrence and Tidelock material-specific elision: both target actual inner loops without consuming SRAM or accepting a visual approximation. Follow with the one-step reciprocal proof and worker-layout comparison. These are plausible 24-FPS contributions, not guaranteed threshold crossings; the Rift needs more than 10 ms of interval reduction. Profile Cloudsea sky independently because it owns the high raster cost. Treat exact dirty-region transfer as a separate, high-risk project: it is the only credible way to reduce the display floor enough for a 30-FPS attempt, but the moving scenes may have too little stable output area and the required previous-frame cache is constrained by contiguous internal SRAM.
