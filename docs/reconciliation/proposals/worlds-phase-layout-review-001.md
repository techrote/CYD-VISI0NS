# Compact versus phase-table Lumenopolis regression review

**UNBUILT / NOT-RUN proposal.** Imported for review only. The nine-scene trial was not built or executed. Relative donor paths below identify material retained on Main; the available [three-scene report](../../../experiments/voxel-worlds-003/evidence/worlds-compact-phase-target-physical-001/README.md) is a different, completed comparison.

**Finding:** the Lumenopolis shift is a real, repeatable cross-scene change in the recorded B/C comparison, but the evidence does not establish its cause. The phase calls are confined to Spectral Dunes sand and Crystal Floodlands river shading. Lumenopolis is preset 2 and does not execute either lookup. The phase build nevertheless changes code and read-only-data layout in the shared Worlds translation unit. This makes compiler/code-layout effects a credible explanation; timing quantization or other run-level effects remain possible.

This is a review of the archived candidate and its recorded evidence. The candidate snapshots are based on source commit `3e421b287d07fcf4fbac6575c4233b4d7c53262a`, not the current checkout's later source state. I did not access COM28, serial or hardware, flash firmware, run a build/test, or modify production source. The only file written for this review is this report.

## Production diff and affected paths

The candidate packet's `phase-on-compact.patch` changes two computations in `src/population/worlds.cpp` and adds `src/population/phase_tables.h`:

- Preset 8 Sand replaces `sine(phase) / 2048` with an exact 64-entry phase lookup.
- The enhanced focal-64 River path replaces `sine(phase) / 5000` with an exact 32-entry lookup. Other focal variants keep scalar sine.
- The sidecar stores 128 B of sand descriptors and 64 B of river descriptors.

The scene bindings are recorded in the independent phase cross-review: Spectral Dunes is the preset-8 sand case; Crystal Floodlands is the focal-64 river case; Lumenopolis is preset 2. Both changes are in the shared Worlds implementation, so their conditional code is compiled into the same Worlds object used by Lumenopolis even though the lookup branches are not taken there. No phase-table load is expected on Lumenopolis' route.

## Recorded timings

The raw-audited physical campaign used compact B → phase C → phase C → compact B. Each scene/workload had 96 intervals per install; all 2,304 intervals stayed under 100 ms, and all 24 cohort medians stayed at or below 83.333 ms. C reproduced the native frame and state results.

The paired timing deltas below are C minus B. Negative is faster. Values are mean p50s from the paired report; component timings are independently measured and should not be summed as if they were serial.

| Workload / scene | Frame p50 | Simulation p50 | Raster p50 | Read |
| --- | ---: | ---: | ---: | --- |
| Fixed4 / Spectral Dunes | −0.997 ms (−1.95%) | −0.275 ms (−1.69%) | +0.011 ms | Clear targeted gain; nearly all component gain is simulation |
| Trace / Spectral Dunes | −0.998 ms (−1.96%) | −0.306 ms (−1.88%) | +0.017 ms | Same targeted result |
| Fixed4 / Crystal Floodlands | −0.002 ms | −0.150 ms (−0.95%) | +0.036 ms | Simulation gain is hidden by the roughly 50 ms frame timing quantum |
| Trace / Crystal Floodlands | −0.007 ms | −0.150 ms (−0.93%) | +0.008 ms | Same modest simulation gain |
| Fixed4 / Lumenopolis | **+0.575 ms (+1.43%)** | **+0.228 ms (+3.19%)** | −0.013 ms | Non-target regression, repeated in both C installs |
| Trace / Lumenopolis | +0.035 ms (+0.084%) | **+0.238 ms (+3.12%)** | −0.027 ms | Simulation shift repeats; frame p50 mostly masks it |

For fixed4 Lumenopolis, both B installs measured 40.1925 ms frame p50 and both C installs measured 40.767 ms. The trace frame shift is much smaller than the simulation shift. Lumenopolis p95 moved only about +0.072 ms in fixed4, p99 was about 0.006 ms lower, and the worst interval was 0.008 ms lower. Thus the observed issue is chiefly a typical simulation/p50 shift, not a worsening tail or floor failure.

## Target object and layout evidence

The pinned Xtensa GCC 8.4.0 O3 comparison verifies that the physical compact object is reproduced and that allocated sections/relocations match the independent object review.

- In the Worlds object, allocated bytes grow from 32,507 to 32,674 (+167): `.text` 31,059→31,018 (−41), `.literal` 732→748 (+16), `.rodata` 580→772 (+192); sections 44→46 and relocations 1,956→1,959.
- Linked `.flash.text` falls 32 B while `.flash.rodata` grows 192 B. The application grows 160 B; static RAM remains 42,876 B and the Worlds arena remains 101,376 B.
- The linker map keeps `kSine` at 0x3f40ca28 in both images. The new tables occupy 0x3f40f71c–0x3f40f79b and 0x3f40f79c–0x3f40f7db, after the existing Worlds read-only tables. This makes a shifted sine-table address an unlikely explanation.
- Linked Worlds symbols do move/change size: `renderSpan` starts at 0x4014b6e4→0x4014b6ec with the same 0x5c5 size; the projection lambda moves 0x4014bcac→0x4014bcb4 and shrinks 0x1ef2→0x1ee9; the `project` wrapper stays at 0x4014dba0 but shrinks 0x1fba→0x1f86. Other shared functions also move: `advanceCamera` by −0x20, `init` by −0x1c and `updateBatch` by −0x20.
- The compiler's only reported source-level stack-frame delta is `riftTangent`, 64→80 B. Runtime readings did not show lower loop-stack remaining: B was 4,028 B and C was 4,028–4,060 B; worker readings stayed 3,452 B.

These changes support codegen/layout sensitivity in the shared object. They do **not** prove that instruction-cache alignment caused the Lumenopolis result: the packet has no cache counters or controlled layout-only timing, and p50 timing can also move with scheduling/presentation quantization.

## Low-risk separating experiment

Use an **experiment-only, single switchable diagnostic image** based on the exact compact snapshot. Retain both scalar and lookup implementations and place a runtime mode choice inside the existing target-only Sand/River conditions. Toggle scalar/table mode between benchmark cohorts without reinstalling a different binary. Keep the selection outside all non-target Lumenopolis work so Lumenopolis executes no additional mode check. This holds linked function addresses, tables and overall image layout constant for the direct scalar-versus-table contrast.

Before any future device run:

1. Build and inspect this diagnostic offline. Verify scalar mode against compact B and table mode against C for exact state and full RGB565 output, all nine presets, worker modes and endpoints. Check that memory/arena use stays unchanged and inspect the mode branch in the target object.
2. If separately authorized later, capture fixed4 and ordinary trace for Dunes, Crystal and Lumenopolis in scalar/table/table/scalar mode order, with 30 warmups and 96 timed intervals per cohort as in the recorded procedure. Use the same board clocks, controls, seeds and capture instrumentation. Record simulation, raster, frame p50/p95/p99/max and heap/stack data. The previously recorded B/C campaign means provide the comparison baseline.

**Quantitative hypotheses:**

- If the tables provide the measured kernel savings, same-image table-on versus scalar-off should reduce simulation p50 by roughly 0.27–0.31 ms on Dunes and 0.15 ms on Crystal, while raster stays within about 0.05 ms. Dunes may cross a frame quantization threshold and show roughly a 0.5–1.0 ms frame-p50 drop; Crystal should remain near-flat end to end.
- Lumenopolis should show essentially no on/off difference: target a bound of ±0.05 ms simulation and ±0.10 ms frame p50. A same-image effect outside that bound would mean the mode control or shared-path instrumentation is contaminating the comparison.
- If the original Lumenopolis shift is layout-related, both modes of the switchable image should share it versus compact B: a candidate signal is +0.15–0.30 ms simulation, and possibly +0.3–0.6 ms fixed4 frame p50. If scalar-off is within 0.05 ms simulation and 0.10 ms frame p50 of compact B, the earlier Lumenopolis shift is more consistent with run/layout interaction specific to the direct C build or timing variation than with the table arithmetic.

The switchable image adds a mode branch on targeted material cells, so use the same-image on/off delta for the lookup effect and the off-versus-compact comparison as a layout/dispatch diagnostic, not as a perfectly identical substitute for the direct C object. If the residual is important, the next offline follow-up should vary only cold-section ordering/alignment with the scalar workload fixed.

## Stop criteria

No device action is part of this review. Before a future device trial, stop at offline review if either mode fails exact pixel/state parity or changes the arena, static RAM, or heap allocation profile. If a later authorized trial proceeds, halt candidate sampling on any sample above 100 ms, any cohort median above 83.333 ms, an output mismatch, reset/watchdog, unexpected memory change, or reproducible non-target p50 regression above 0.5 ms frame / 1% simulation in both repeats. A confirmed Lumenopolis regression above those bounds is enough to keep phase tables optional rather than make them the global default.

## Exact evidence paths

- Candidate diff and package overview: `experiments/voxel-worlds-003/evidence/worlds-compact-phase-target-001/phase-on-compact.patch`, `README.md`
- Frozen source archives: `experiments/voxel-worlds-003/evidence/worlds-compact-phase-target-001/sources/compact-firmware-inputs.zip`, `phase-firmware-inputs.zip`
- Target resource summary and linked diagnostics: `experiments/voxel-worlds-003/evidence/worlds-compact-phase-target-001/target-resources.json`, `target/compact/worlds-symbols.txt`, `target/phase/worlds-symbols.txt`, and each arm's `xtensa-debug.zip`
- Cross-review of scene coverage and compiled object: `experiments/voxel-worlds-003/research/worlds-phase-cross-review-001/README.md`, `objects.json`
- Raw-audited physical results: `experiments/voxel-worlds-003/evidence/worlds-compact-phase-target-physical-001/README.md`, `paired-summary.csv`, `cohort-summary.csv`, `independent-review.md`
