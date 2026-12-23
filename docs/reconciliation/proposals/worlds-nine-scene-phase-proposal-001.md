# Nine-scene compact vs phase-table trial

**UNBUILT / NOT-RUN proposal.** Imported for review only. The nine-scene trial was not built or executed. Relative donor paths below identify material retained on Main; the available [three-scene report](../../../experiments/voxel-worlds-003/evidence/worlds-compact-phase-target-physical-001/README.md) is a different, completed comparison.

**Status:** proposal only. This review read saved evidence and source files; it did not access a serial port or change firmware.

## Decision to resolve

Run a catalog-wide, matched comparison of compact B and phase C before changing the default. The completed B/C/C/B trial is exact and clears its thresholds on the three tested routes. It reports about 1 ms lower frame p50 on Spectral Dunes, lower simulation p50 on both table routes, and a 0.575 ms fixed4 p50 regression on Lumenopolis, which uses neither table. The independent reviewer recommends measuring all nine routes before unconditional promotion; the Lumenopolis result is consistent with layout sensitivity, but does not prove its cause. (physical results (`../../evidence/worlds-compact-phase-target-physical-001/README.md#L19-L32`, retained on Main; not included), independent review (`../../evidence/worlds-compact-phase-target-physical-001/independent-review.md#L27-L31`, retained on Main; not included))

## Matched route matrix

Reuse the exact O3 compact and phase packages already admitted to the physical run. Keep the phase-table patch as the only source treatment; both arms retain compact final projection and scalar material lookup. Freeze the prior settings: 320×240 RGB565, 240 MHz CPU, 40 MHz LCD, 16-row window, AUTO horizon, X/Y 0.5, HUD/cap/damage off, workers and parallel raster on, prepare-before-wait on, and the same batch schedule. Each family uses its recorded seed.

| Family / preset | Route | Palette | Role |
|---|---|---:|---|
| `voxelworld / 0` | Cloudsea Archipelago | 2 | unchanged control |
| `voxelworld / 1` | The Amber Rift | 1 | unchanged control |
| `voxelworld / 2` | Lumenopolis | 0 | unchanged, explicit layout control |
| `renaissance / 0` | Crystal Floodlands | 2 | River-table target |
| `renaissance / 1` | Basalt Cathedral | 6 | unchanged control |
| `renaissance / 2` | Mycelial Expanse | 7 | unchanged control |
| `expedition / 0` | Cloudfall Gorge | 4 | unchanged control; focal 100 |
| `expedition / 1` | Obsidian Metropolis | 0 | unchanged control |
| `expedition / 2` | Spectral Dunes | 5 | Sand-table target |

Family seeds are voxelworld 1,464,816,204; renaissance 1,380,273,729; expedition 1,163,415,621. The phase substitution covers Sand in Spectral Dunes and the enhanced focal-64 River path used by Crystal Floodlands. The seven other presets exercise shared-image effects; Cloudfall's focal-100 and Amber Rift's focal-40 paths remain scalar. (route/palette/seed roster (`../../evidence/worlds-material-lut-target-capture-001/README.md#L9-L15`, retained on Main; not included), phase route coverage (`../worlds-phase-cross-review-001/README.md#L15-L19`, retained on Main; not included))

## Workloads, endpoints, and sample count

Use the existing four-install B/C/C/B order with a verified clean A6 return between installs. On each install, run fixed4 and ordinary playback over all nine routes. For each route/workload, keep 30 warmup presents and 96 timed presents.

- **Fixed4:** four logical updates per present; freeze each route at its own step-504 endpoint. Generate arm-specific state hash, frame hash, and full RGB565 SHA-256 records for all nine family/preset pairs before the physical run. Keep seed and palette in each endpoint record.
- **Ordinary trace:** record each arm's observed final logical step and update/drop/clamp counts. Verify that arm's state, frame, and full RGB565 output against that arm's native oracle at that exact step; do not force the other arm's endpoint onto it.

Each capture should contain 9 scene cohorts and 864 intervals. The complete B/C/C/B run is **72 cohorts and 6,912 timed intervals** (36 cohorts per arm). Report both installs separately, then arm summaries: per-cohort p50/p95/p99/max, simulation/raster/present components, heap, largest block, and task stack high-water marks.

The saved runner is presently a three-route contract: it expects 288 samples and three cohorts per capture, checks a three-entry roster, and the plan has three fixed4 anchors. Expand the plan and runner to the nine-entry order above, 864 samples and nine cohorts per capture, and nine route-specific step-504 anchors before any run. Keep its raw replay and A6-return audit. (current plan (`../../evidence/worlds-compact-phase-target-001/physical-plan.json#L11-L48`, retained on Main; not included), runner roster/count checks (`../../evidence/worlds-compact-phase-target-001/campaign.py#L100-L118`, retained on Main; not included), endpoint replay contract (`../../evidence/worlds-compact-phase-target-001/endpoint.py#L10-L28`, retained on Main; not included), operator procedure (`../../evidence/worlds-compact-phase-target-001/OPERATOR.md#L25-L39`, retained on Main; not included))

## Layout controls

Use all seven unchanged routes as within-image controls, with Lumenopolis kept visible in every result table. Before timing, compare the B/C linker maps and disassembly for the changed Worlds functions, their addresses, the read-only tables, and the shared render/present code. The current phase build adds 192 bytes of read-only data and 160 bytes to the linked image; its text is 32 bytes smaller, with static RAM unchanged. This means a 192-byte data-only pad would not fully model the text/layout change.

If an unchanged route repeats a fixed4 regression of at least 0.5 ms, add a focused placebo follow-up before promotion: a scalar-hot-path build with retained phase-table data and matched section/text placement, verified by map and disassembly. Compare Lumenopolis plus Dunes and Crystal under the same fixed4/trace settings. A stronger control pins common code addresses/order across the compact and phase links. Treat either as causal evidence only when the map confirms the intended placement; otherwise report layout as unresolved. (target resource delta (`../../evidence/worlds-compact-phase-target-001/README.md#L26-L38`, retained on Main; not included), observed control movement (`../../evidence/worlds-compact-phase-target-physical-001/README.md#L25-L32`, retained on Main; not included), prior warning on layout attribution (`../worlds-route-depth-review-001/README.md#L44-L49`, retained on Main; not included))

## Stop and promotion rules

- **Stop promotion** on any output/state mismatch or any phase-arm present interval over **100,000 µs**. Preserve the offending raw record and return through the guarded runner. Report B and C hard-floor miss counts separately.
- **Report the 12 FPS aim per cohort:** p50 at or below **83,333 µs**. Show fixed4 and ordinary-trace counts out of 18 cohorts per arm (two installs × nine routes); do not combine them into one median. A full catalog aim pass is 18/18 in each workload.
- **Promote C only** if all nine routes remain pixel/state exact, C has zero samples above 100,000 µs, C's cohort-median pass counts do not fall below B, and all 18 C ordinary-trace medians meet 83,333 µs. Also require repeatable simulation-p50 improvement on both table routes and no unexplained repeated slowdown of at least 0.5 ms on an unchanged route. If the 12 FPS aim or layout condition remains open while the 10 FPS floor passes, keep C as a qualified option and hold the default decision.
- Fixed4 is the paired stress workload; ordinary trace is the catalog promotion gate. Keep the software-present label in reports: these timings do not measure optical LCD scanout. (threshold definitions (`../../evidence/worlds-compact-phase-target-001/OPERATOR.md#L25-L39`, retained on Main; not included), measurement limitation (`../../evidence/worlds-compact-phase-target-physical-001/README.md#L11-L17`, retained on Main; not included))

## Evidence references

- Completed physical comparison and reproduction links (`../../evidence/worlds-compact-phase-target-physical-001/README.md#L19-L77`, retained on Main; not included)
- Candidate source, exact output parity, and target resources (`../../evidence/worlds-compact-phase-target-001/README.md#L10-L38`, retained on Main; not included)
- Phase route review and recommended nine-scene follow-up (`../worlds-phase-cross-review-001/README.md#L15-L19`, retained on Main; not included)
- Nine-preset capture settings and endpoint checks (`../../evidence/worlds-material-lut-target-capture-001/README.md#L5-L15`, retained on Main; not included)
- Nine-scene physical comparison recommendation (`../worlds-route-depth-review-001/README.md#L85-L87`, retained on Main; not included)
