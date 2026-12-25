# PR28 / PR30–36: baseline and exact batch recipe

This note joins the physical baseline for the eight reviewed packs with the
quality-preserving way to avoid redundant catch-up projections. PR29 is not in
this stack. The campaign covers 24 added families, 72 presets, and three
presets for each PR.

## Measured ordinary baseline

The table reports the `batch 0`, 30 FPS capped accumulator trace. Each PR has
864 measured intervals (nine presets × 96 samples); preset range is the minimum
and maximum of its nine average rates. Fixed N1 results are a separate
one-step-per-present workload and are not compared as equal-work timings.

| PR | Pack | Pooled FPS | Preset-average range | Worst interval / minimum FPS | P95 / P99 interval |
|---:|---|---:|---:|---:|---:|
| 28 | Atlas | 11.00 | 9.04–12.47 | 117.41 ms / 8.52 | 109.96 / 114.41 ms |
| 30 | Strata | 11.18 | 9.91–11.91 | 106.54 ms / 9.39 | 102.20 / 104.11 ms |
| 31 | Volume | 5.62 | 4.30–7.09 | 237.60 ms / 4.21 | 232.10 / 236.36 ms |
| 32 | Kinetic | 6.98 | 5.95–8.17 | 172.06 ms / 5.81 | 168.03 / 170.23 ms |
| 33 | Aether | 10.91 | 9.87–11.49 | 104.40 ms / 9.58 | 101.10 / 103.22 ms |
| 34 | Hydrosphere | 6.23 | 5.04–6.92 | 200.10 ms / 5.00 | 198.90 / 199.36 ms |
| 35 | Nimbus | 6.12 | 5.52–6.64 | 189.06 ms / 5.29 | 181.28 / 188.04 ms |
| 36 | Radiance | 3.97 | 3.76–4.50 | 268.07 ms / 3.73 | 265.86 / 267.88 ms |

None of the 6,912 ordinary samples meets 20 FPS (interval ≤50.000 ms), 24 FPS
(≤41.667 ms), or 30 FPS (≤33.333 ms). Across the 96-frame measured windows,
the accumulator dropped 12,262 simulation steps and clamped 344.8 seconds of
simulation time. See the [full report](../../experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/report-baseline001/report-002/REPORT.md)
for per-preset results, phase budgets, heap/arena/stack observations, native
atlases, hashes, and limitations.

## Why final-only projection is exact

Interactive playback may deliver up to four due `FrameContext`s before one
present. The original scene `update` advances one context and rebuilds its full
320×240 indexed projection each time. Intermediate projections are overwritten
before the present; their cost lengthens the next accumulator interval and can
cause more catch-up work, dropped steps, and clamping. An N1 fixed-work run has
only one projection per present, so it cannot measure this repeated-projection
saving.

For a nonempty batch, keep every context in order and perform every simulation
operation for each one, then project once with the final context. In particular:

- Kinetic rebuilds dynamic occupancy before each camera-clearance check.
- Aether advances all particles before each camera update.
- Hydrosphere rebuilds the wave surface before each clearance check.
- Nimbus and Radiance advance their frame and camera state for every context.
- Atlas, Strata, and Volume retain their per-context route, camera, and scene
  state changes.

A zero-count batch is a no-op. `batch 0` retains sequential update-and-project;
`batch 1` keeps the same resolution, materials, palette, precision, controls,
camera trajectory, simulation contexts, and final native image/state while
omitting only intermediate projections. Do not skip contexts, freeze dynamics,
or infer equivalence from a lower operation count.

## Current image and next comparison

The baseline was captured on clean source
`7d9446cfb691287efe4ccadb7727d6bf0a9dd15c`, firmware-input tree
`718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410`, app SHA-256
`0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4`.

As of 2026-12-05, the integrated exact-batch image is installed and selected
VALID at `0x10000`: source `244194ff7912dbb7edfe845def887e81677a584f`, tree
`ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b`, app SHA-256
`a6bd72c408222be7c4d364dd8159d93f910c26ed30641d43df4e076104d380da` (986,112 B).
The resident install and first-frame receipt is retained with the
[integration record](../../experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/README.md).
Its matched physical `batch 0/1` comparison is pending, so there is no speedup
claim for this image. Prior results on three other scenes do not predict these
packs; that earlier physical test also found no meaningful N1 gain. Compare
fixed N1 and multi-step N4 with equal supplied contexts, then compare ordinary
accumulator traces separately. Keep inputs and image identical between modes;
report interval tails, accumulator drops/clamp, resources, and native endpoints.

## Proof limits and retained failures

The source candidate's host tests compare full RGB565 frames, scene/cache state,
guards, and poisoned projection caches while varying contexts. The independent
Atlas/Strata/Volume proof records 5,718 frame and 8,742 state comparisons over
22,494 contexts; the Kinetic/Aether/Hydrosphere/Nimbus/Radiance proof records
1,955 frame and 3,710 state/cache comparisons over 9,960 contexts. The
integrated native suite passes 64/64 checks, and the candidate was target-built
and installed. These prove software endpoint equivalence and install
qualification, not comparative physical timing, intermediate LCD GRAM, optical
cadence, motion acceptance, or long endurance.

The initial native suite exposed an Amber roster fixture hard-coded to 42 while
the gated roster contained 66 selections. Only the two test fixtures changed;
64 distinct integrated checks now pass and firmware inputs are unchanged. The
first staging smoke also rejected a stale source/tree marker. Keep these
fail-closed results in the audit trail. The [baseline qualification record](../../experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/native-qualification-001.json),
[source adoption receipt](../../experiments/voxel-worlds-003/research/pr-scenes-028-036/batch-integration-001.json),
[eight-pack install/build record](../../experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/README.md),
[Atlas/Strata/Volume host proof](../../experiments/voxel-worlds-003/research/pr-scenes-028-036/agent-a/optional-batch-001/README.md),
[dynamic-pack host proof](../../experiments/voxel-worlds-003/research/pr-scenes-028-036/dynamic-batch-001/README.md),
and [comparison readiness review](../../experiments/voxel-worlds-003/research/pr-scenes-028-036/batch-readiness-review001/REVIEW.md)
keep the detailed evidence. Host counts and target object sizes are not FPS
estimates; require the matched physical result before deciding the gain.

## Subsequent physical comparison — closed before reboot

The installed source 244 image passes **32 ABBA cohorts / 3,072 measured frames** across eight baseline-selected representatives. Equal N4 complete-interval P50 falls **47.87–65.30%**. All modes retain the same 504-step native final image/state endpoint. This is a same-image fixed-work comparison; the new all 72 ordinary playback is deferred.

[Same-image report](../../experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/PHYSICAL-RESULTS-001.md) supersedes only the earlier unmeasured-timing status above; baseline and host proofs remain unchanged.
