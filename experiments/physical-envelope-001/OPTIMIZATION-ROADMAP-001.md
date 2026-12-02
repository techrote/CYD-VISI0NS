# CYD material-kernel optimization roadmap 001

This is a read-only review of the 24-scene source and one physically measured
O3 baseline. These are hypotheses for future isolated builds, not changes
already made to the installed image. Keep the 240 MHz classic ESP32 target,
40 MHz LCD writes, and image/hash checks fixed while changing one variable at
a time.

## Physical baseline

The measurement is from the owner-designated COM28 CYD, `ESP32-D0WD-V3`
revision 3, 240 MHz, 4 MB flash, no PSRAM, ILI9341, O3 image SHA-256
`0e43e973b37d1da66ac36906924fbd5f25f7b01a20b2d227033655604b6c481b`.
`MATERIALFRAMES` ran mode 0, 16-row ping-pong DMA tiles, worker disabled,
three repetitions of 40 samples per scene after three warmups. Raw data,
source provenance, and the generated per-scene report are in
[`evidence/material-frames-o3-001`](evidence/material-frames-o3-001) and
[`evidence/material-report-o3-001`](evidence/material-report-o3-001).

Raster medians span 61.8 ms (`charged-metal`) to 228.0 ms (`rust`); prepare
cost spans 0.5 ms (`charged-metal`) to 115.2 ms (`steam`). The combined
`submit_wait` field is approximately 28.4–29.1 ms for all scenes. It includes
DMA submission, waits, and final drain, so it is not a pure wire-time or
overlap measurement. Full-frame medians span 107.3 ms (`wires`) to 331.6 ms
(`steam`). The reciprocal completion interval includes a 1 ms yield and is
not optical panel FPS. Heap integrity passed; after the run, free heap was
148,472 bytes and the largest block was 110,580 bytes. The minimum-free value
includes earlier deliberate allocation probes and is not the steady-state
frame heap.

Current completion-interval medians are 156.000 ms for ice, 148.002 ms for
mercury, and 174.047 ms for lava (about 6.4, 6.8, and 5.7 completed frames per
second in this command path). The next visual-performance gate for these three
scenes is **p95 complete-frame interval ≤41,667 µs** at the same 240 MHz CPU
and 40 MHz LCD write setting, while preserving the current visual quality and
passing repeated image/heap checks. A full 320×240 RGB565 frame is 153,600
bytes; 40 MHz gives a 30.72 ms ideal wire-time calculation, not a measured
transfer duration. That leaves little compute margin before overlap, so
measure phases first. Any spatially coarser field generation, palette
expansion, frame decimation, or other visible tradeoff must remain a separate,
explicitly opt-in variant; it must not replace the full-quality defaults.
After the exact-output kernel/dispatch work, the row/DMA sweep, and at most one
opt-in lower-cost prototype, record the best measured result and move on if
24 FPS still requires unacceptable quality loss.

The evidence supports prioritizing computation for the slow scenes. The
`submit_wait` bucket sums `pushImageDMA()` call time, `waitDMA()` time between
tiles, and final drain; it is not pure wire time and does not show how much DMA
overlapped raster work. Split those phases before redesigning the pipeline.
Prepare, raster, submit/wait, and total are already separate report fields; do
not estimate submit cost by subtracting only raster from total.

## Candidate experiments

| Test order | Experiment | Expected benefit | Main guardrail |
| --- | --- | --- | --- |
| 1 | Add optional single-scene measurement and split DMA phase counters | Make A/B runs shorter and separate API calls, inter-tile waits, and final drain | Keep whole-frame timing, fixed clocks, and exact hashes |
| 2 | Hoist row/frame-invariant math and move per-pixel effect selection outward | Remove repeated trigonometry, envelope setup, and scene branches from hot pixel loops | Require exact RGB565 output and native sanitizer checks |
| 3 | Sweep supported DMA tile rows 4, 8, and 16 | Measure transfer scheduling without changing kernels | Buffers remain two 16-row allocations; rows changes transfer count/size, not buffer memory |
| 4 | Hoist shared field-sampling geometry and remove proven padded-grid edge branches | Reduce repeated address arithmetic and branch work for paired fields | Keep bounds proof and exact crop/tile-edge behavior |
| 5 | Compare O3+LTO as a reversible compiler probe | Check whether inter-file specialization removes remaining effect dispatch | Verify actual baseline flags first; compare map/flash/RAM and exact output |
| 6 | Pin the 9,882-byte shared extended field allocation to internal 8-bit heap | Make the classic ESP32 memory intent explicit | Robustness experiment, not an expected speedup |
| 7 | Test dirty rectangles only for effects with proven static regions | Potentially reduce work/transfer for a specific sparse effect | No general material currently has a guaranteed unchanged region |

## Second-pass peer review

All three reviewers independently checked the physical report and the other
reviewers' proposals. They agreed on the sequence above and corrected three
interpretations before any future experiment:

- The complete 24-effect timing capture took about **9.7 minutes**. Add a
  selected-effect filter before iterating on a candidate; use `steam`,
  `smoke`, `plant`, `rust`, and `wires` as preparation-heavy, raster-heavy,
  and faster-control samples.
- `submit_wait` is the sum of timed `pushImageDMA()` and `waitDMA()` calls,
  including the final drain. Its 28.4–29.1 ms range does not establish SPI
  occupancy or actual overlap. `total - raster` also includes preparation;
  use isolated counters and full-frame total/interval instead.
- `ROWS 4|8|16` changes tile size and number of transfers, but the firmware
  continues to allocate two fixed 16-row DMA buffers. It does not save buffer
  memory. A 32-row variant requires code/allocation changes and a fresh largest
  internal-DMA-block check.

For compute wins, the strongest low-risk candidates are row-state hoists in
`material_vapour.cpp` (smoke and steam) and row/frame-state hoists in
`material_nature.cpp` (plant, fungus, mite), followed by moving constant
per-scene selection outside the per-pixel loops. The padded nature sample-grid
edge branches are provably redundant for the validated 320×240 render bounds,
but likely have a smaller payoff. LTO remains an optional probe only after
checking the actual baseline compile and link flags; explicit heap capability,
IRAM placement, alignment, and generic partial redraw/scroll are not near-term
speed candidates.

### 1. Invariant pixel math

In `src/material_vapour.cpp`, `packSmokePixel()` repeats the row-dependent
rise, sine, center, width, and foot-fade calculations for every x. The steam
path similarly recomputes two sine-derived envelope values per pixel. Prepare
one row-state record in `renderVapourFx()` and pass it into the pixel routine.
The current physical O3 raster medians are 174,783 µs for smoke and 188,058 µs
for steam.

In `src/material_nature.cpp`, plant stem and sway values depend on y/tick, not
x. Compute the three per-row vine records once per row. Fungus and mite also
repeat frame-dependent center/sway setup in their pixel packers; hoist it once
per frame. Current raster medians: plant 205,294 µs, fungus 159,011 µs, and
mite 183,443 µs. Keep interpolation and rounding unchanged for bit-identical
frames.

### 2. Scene specialization and LTO

`src/material_signal.cpp` and `src/material_nature.cpp` dispatch on effect
inside the pixel loop; vapour also tests scene type in its pixel path. O3 may
already inline or simplify some same-file helpers, so confirm the generated
build measurement before retaining manual specialization. Moving effect choice
to an outer scene-specific loop or fixed wrapper is more direct than relying on
LTO. A separate O3+LTO environment is a cheap, reversible probe, but its benefit
is unproven and it may increase code size. Prioritize `rust`, `plant`, `steam`,
`mite`, `smoke`, and `spark` by baseline raster cost.

### 3. Tile and DMA accounting

`src/main.cpp` currently allocates two DMA-capable 16-row buffers and uses a
16-row ping-pong pipeline by default; the runtime accepts 4, 8, or 16 rows.
Changing `ROWS` does not change buffer allocation: 4 rows submits 60 tiles,
8 submits 30, and 16 submits 15 per frame. The existing `submit_wait` metric
adds `pushImageDMA()` call duration and `waitDMA()` duration; it does not
measure pure SPI occupancy or identify overlap. Add an effect filter or a
single-effect frame command first, so tile sweeps do not require the full
24-effect grid. Accumulate `submit_call_us`, `wait_previous_us`,
`final_drain_us`, and wait counts in RAM and print after a sample window to
limit logging distortion. Compare 4/8/16 rows on the same O3 image with slow
`steam`/`plant` and a faster control such as `wires`, preserving whole-frame
total and completion interval. Four rows is useful as a small-transfer cost
point; keep 32 rows as a later experiment because the current allocation and
command do not support it.

A later 32-row version would increase the two-buffer allocation by 20,480
bytes over the current 16-row pair; check the largest internal DMA block after
the workspace has been allocated before keeping it. The 640-byte row stride is
already 32-byte aligned, so stronger alignment is lower-priority.

### 4. Field sampling

Nature `sampleGrid()` is called twice per pixel. For in-bounds 320×240 output,
the padded 81×61 grid makes the right/down neighbor valid at the maximum
logical coordinates. A proven interior fast path can remove repeated clamp
branches while preserving a guarded general path if arbitrary crops need it.
Likewise factor coordinate/stencil setup shared by the A/B `sampleField()`
calls in `src/material_signal.cpp`. O3 may already common-subexpression
eliminate part of this work; measure before keeping the change.

### 5. Memory and code placement

The shared signal/nature field workspace is 9,882 bytes and is retained after
first allocation. It currently uses `malloc`; an explicit
`heap_caps_malloc(..., MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)` is a small
placement-robustness experiment, not a likely speed gain. The materials
kernels have no obvious alignment win and the DMA buffers already request
internal DMA-capable memory.
IRAM placement should wait until profiling shows instruction/cache stalls:
these paths call helper math and read constants, so moving only outer functions
may use scarce IRAM without removing flash calls.

Generic partial redraw or controller scrolling is not currently a good
gallery-wide candidate. The scenes recompute procedural full frames, and the
firmware retains only tile buffers rather than a prior full-frame canvas.
Consider it only for a named effect with a proven unchanged area and a
full-versus-partial pixel oracle.

## Qualification for each future change

1. Preserve the current binary and native gallery as the baseline.
2. Run the independent O2/O3 host checks with ASan/UBSan and require exact
   equality for all 576 native reference frames when the optimization should
   preserve output.
3. Build O2/O3 and the candidate configuration; record firmware size, linker
   RAM, and map/IRAM deltas.
4. On the same CYD, capture `ID`, `MATERIALCHECK`, then a fixed-mode/row
   `MATERIALFRAMES` cohort. Generate the summary with
   `python tools/material_report.py <capture> --output <report>`.
5. Compare raster, prepare, each DMA phase, total frame, heap, and hashes. Keep
   clock, LCD write frequency, warmups, sample counts, and scene ticks fixed.
   Reject correctness failures and regressions outside run-to-run noise.
6. Use `MATERIALSTRESS` only after the short benchmark passes; preserve the
   exact candidate image hash in the capture receipt.

Do not change CPU frequency or claim optical FPS from the completion interval.
