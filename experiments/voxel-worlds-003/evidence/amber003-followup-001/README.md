# Same-image Amber follow-up: arithmetic and worker attribution

**PASS:48 physical ABBA cohorts /4,608 timed intervals,48 exact native final
image/state pairs.** The [completed report](report-001/REPORT.md) separates
12 study/preset/N comparisons and24 mode groups with both repeats and full tails.
Cache→math at compute0 lowers complete P50 by5.38–5.58%; the identical worker
implementation at compute0→1 lowers it by15.46–16.69%. All sampled intervals
pass12 FPS; none reaches24/28. Scope is fixed work at the stated controls;
ordinary all-preset cadence, optical scanout and endurance remain separate.

The [closed capture](fixed-abba-001/results.json) and
[strict/native analysis](fixed-abba-001/analysis.json) retain actual UART order
and source/image bindings. Source remains D37
`d37ada07f373afb637caaf85b8f28df4fee2aa23`, tree
`501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48`,
app SHA256 `1abe1bbb7624fb444f15a450f81ab1736612aa851fed24d5bbfb34816bdd735b`.
The same installed image remains selected/running0x190000 VALID.
The original64-file preparation checkpoint was published in `74ad1ef`;
`provenance-001.json` preserves that preparation inventory and is not rewritten
to claim it contained the later physical capture or report.

The same installed Amber003 image already contains all required implementations;
no firmware change, new flash or BOOT/RESET is required for this plan. Root alone
owns COM28 and decides when to begin after the preceding captures close.

| Study | Reference A | Candidate B | Compute A→B |
|---|---|---|---|
| `cache-to-math` | `amber003-cache` | `amber003-math` | 0→0 |
| `worker-compute` | `amber003-worker` | `amber003-worker` | 0→1 |

Each study covers presets0/1/2 × N1/N4 × A/B/B/A. Total: **48 cohorts /4,608
measured presents**, with30 warmup and96 measured presents per cohort. Every
study/preset/N/arm group contains two repeats (192 samples). Both arms request
raster parallel1; only the worker study changes compute. Capability remains
true for the worker alias even when compute0, and false for cache/math.

Hold batch1/prepare1, window16, native320×240, CPU240/LCD40 MHz, appO3/dependencyO2,
palette1, default seed0x414d4252, parameters(.5,.5), horizon auto, cap0 and HUD/
damage off. Fixed final App endpoints are126 and504. The controller explicitly
sends `scene`, `preset`, `compute` and `palette` for every case. Preset selection
truthfully resets parameters to(.5,.5), as actual App/select does. The analyzer
tracks these commands and requires the exact seven-command pre-bench sequence.

## Reuse, lineage and strict admission

The [lineage](source-lineage.json) pins seven source inputs from the preserved
[initial Amber rig](../amber003-physical-001/README.md) and its dependencies.
`followup_rig.py` checks those hashes before loading its unchanged package,
board/source/tree/VALID identity, raw UART, native artifact, summary and install
guards. Capture and analysis were derived into new files; prior controllers,
reports, scripts and receipts are unchanged. The one-shot derivation writes
exclusive outputs and must not be rerun over the finished files. The separate
native generator reuses the preserved numerical/image helpers.

Four aliases × three presets × two endpoints require **24 fresh native keys**,
each generated with compute0 and1. The preserved independent current-M
`stormglass-v2m` participates in all native comparisons even though it is not
physically benchmarked by this follow-up. At each preset/endpoint all four IDs
must agree on seed, state and full native RGB565 pixels. Native PNG/raw hashes,
full source marker, package tree/image, arena101376, controls, compute parity
and exact key coverage are checked. An old eight-key initial manifest is refused.

Raw parsing retains all-command temporal ABBA order, unique request correlation,
the full begin/96samples/end/post-status quartet, no TX during timing, native
pixels/submissions and zero external commands/telemetry loss. Analysis keeps
study/preset/N/arm/actual compute separate and includes explicit
`reference_compute`/`candidate_compute`. Its same-output key includes preset,
palette and seed, so distinct preset images are not falsely merged.

Failure closes the one link without retry or restoration. Success restores
worker preset0, compute1, palette1, batch1/prepare1, benchsteps1, cap30, window16
and HUD off. Identity, exact native endpoints, heap/block/task stack and error
counters remain required; a package manifest alone is not physical qualification.

## Execute after root admission

Use fresh output directories and the already-qualified Amber package/install:

```powershell
$followup = 'experiments/voxel-worlds-003/evidence/amber003-followup-001'
$amber = 'experiments/voxel-worlds-003/evidence/amber003-physical-001'
$package = "$amber/installed-image-001/ota-app-only"
$install = "$amber/install-candidate-001/receipt.json" # use actual Amber receipt path
$native = 'out/amber003-native-001/Release/visions.exe'
python "$followup/test_rig.py"
python "$followup/capture.py" plan --package $package --install-receipt $install
python "$followup/generate_oracles.py" --exe $native --package $package --output "$followup/native-oracles-NEW"
# ROOT ONLY; no reset and one COM28 owner:
python "$followup/capture.py" status --package $package --install-receipt $install --output "$followup/preflight-NEW"
python "$followup/capture.py" capture --package $package --install-receipt $install --oracle-manifest "$followup/native-oracles-NEW/manifest.json" --output "$followup/fixed-abba-NEW"
# Only after terminal capture/closed port:
python "$followup/analyze.py" --capture "$followup/fixed-abba-NEW" --package $package --install-receipt $install --oracle-manifest "$followup/native-oracles-NEW/manifest.json"
```

The native generator may run offline; it requires the current complete firmware
inputs and compiled full native marker to match the preserved target package.
It does not build or access a board. The capture's `plan` command is also offline;
`status` and `capture` are deliberate physical commands. No migration/install
wrapper is copied here, because the same installed image supplies both studies.

## Evidence status and interpretation

[Synthetic checkpoint002](synthetic-tests-002.log) passes7/7: complete48-case
raw/cohort replay, group/compute reporting, preset/compute/capability mutations,
explicit command omissions, reordered studies/presets, wrong native keys/
cross-alias results, no-retry failure closure, and the actual controller's full
48-case command/state flow through an in-memory fake Link. These fixtures adapt
old timings and intentionally synthetic endpoint hashes in temporary directories;
they are **not new CYD measurements**. No serial object is opened.

The [fresh native generation](native-generation-001.log) also passes on the
existing full-marker d37 evaluator: [24 keys /48 native render calls](native-oracles-001/manifest.json),
covering all four aliases, three presets, endpoints126/504, compute0/1 and
four-alias equality at every preset/endpoint. PNG/rawRGB565 artifacts and command
receipts are retained. This is actual native execution, not physical follow-up
timing. The [bound offline plan](offline-plan-002.json) admits that native
manifest and the exact existing target package/install receipt without UART.

Physical attribution is narrow: cache→math tests arithmetic changes inside
the common candidate path, and worker0→1 tests concurrency inside the same
implementation. Compare both repeats, complete interval tails, update/raster/
prepare/wait phases, sampled heap/block and stack. Keep neutral or negative
findings; overlapping phase medians cannot be added. All contexts and native
detail remain exact. This fixed campaign does not establish ordinary scheduling
cadence, panel/optical refresh, other control extremes, owner motion acceptance
or sustained endurance.
