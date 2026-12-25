# Same-image DMA preparation ABBA rig

The completed [physical results](PERFORMANCE-RESULTS-001.md) record 24 audited
cohorts / 2,304 frames, all 24 final native hashes matching, and 3.60–7.27% lower
complete interval medians with preparation enabled. This guide documents the
reproducible rig; its offline tests are separate from those measurements.

This folder contains capture/analysis tooling. Root owns COM28 and stores any
physical results in fresh named directories; the scripts' offline tests are
not new measurements. No firmware upload or reset is performed by this rig.

The fixed comparison is **24 cohorts / 2,304 timed frames**: Lantern, Amber and
interleaved Breakwater, preset 0, window/stream, and `prepare 0/1` twice each.
For each of the six scene/transport configurations, order is **ABBA**:
off repeat 0 → on repeat 0 → on repeat 1 → off repeat 1. Output is native 320×240,
16-row strips, raster/update workers enabled, parameters (.5,.5), horizon auto,
HUD/cap/damage off, 30 warmups + 96 timed fixed steps. Palettes are Tidal/Ember/
Tidal respectively. The exact order is saved and audited; mode is part of each
group key, so off/on samples cannot be pooled accidentally.

## Identity and execution gates

The adapter reuses the [l/m/n strict capture core](../stormglass-lmn-physical-001/campaign.py)
and established UART Link/cohort checks. It adds mode assertions to both the
configured status and `bench_begin`, unsigned `prepare_us` and phase counters,
and verifies zero reported preparation cost when disabled. Each command gets a
new correlated request ID. No command is sent between a bench request and its
matching end. On failure, capture closes serial and preserves the failed output;
it sends no recovery/configuration traffic into an uncertain benchmark.

Before any configuration, the package image byte count/SHA must match the
app-only manifest. A matching retained-session install receipt must record
first-frame self-test PASS, exact image/source/tree/dirty state and a normal
selected/running VALID slot. Live status must match mission MAC
`b8:bb:11:82:b2:24`, board/chip, CPU 240 MHz, flash/LCD 40 MHz, 4 MiB/no PSRAM,
native dimensions/rotation, full source commit/tree/dirty state and OTA slots.
Live status must expose an explicit boolean `prepare_before_wait`.

Capture also requires a fresh native oracle manifest bound to the same package
source/tree/image. The old l/m/n oracle metadata must not be relabelled for a new
firmware. `generate_oracles.py` runs the established native evaluator generator
in a **new** output folder; it verifies the current firmware fingerprint, native
source marker, all 126-step output hashes, exact RGB565 reconstruction and
compute-mode/alias parity before creating references. Original artifacts remain
untouched. Both capture and analysis rehash PNG/raw references and require
native final frame/state equality for every cohort.

The live protocol has no app-binary SHA query. Full binary binding uses the
verified package plus retained installation receipt; current UART queries bind
the source marker and selected VALID slot. This is the same evidence boundary
as the existing qualified resident capture workflow.

## Operator commands

Run from the repository root after building the complete intended resident-OTA
image and matching native evaluator. Use the exact package/receipt produced by
root; replace the example paths with those actual fresh directories:

```powershell
$dmaRig = "experiments/voxel-worlds-003/evidence/dma-prepare-physical-001"
$dmaPackage = "out/NEW-DMA-PACKAGE/ota-app-only"
$dmaInstall = "$dmaRig/NEW-INSTALL/receipt.json"
$dmaNative = "build-stormglass-lmn/Release/visions.exe"
$dmaOracles = "$dmaRig/host-oracles-001"

python "$dmaRig/generate_oracles.py" --exe $dmaNative --package $dmaPackage --output $dmaOracles
python "$dmaRig/capture.py" plan --package $dmaPackage --install-receipt $dmaInstall --oracle-manifest "$dmaOracles/manifest.json"
python "$dmaRig/capture.py" status --package $dmaPackage --install-receipt $dmaInstall --output "$dmaRig/preflight-001"
python "$dmaRig/capture.py" capture --package $dmaPackage --install-receipt $dmaInstall --oracle-manifest "$dmaOracles/manifest.json" --output "$dmaRig/abba-001"
python "$dmaRig/analyze_dma.py" --capture "$dmaRig/abba-001" --package $dmaPackage --install-receipt $dmaInstall --oracle-manifest "$dmaOracles/manifest.json"
```

`plan` opens no serial connection. `status` sends only a status query. Successful
capture leaves an animated interleaved Breakwater audition at cap 30 with HUD off
and preparation off. Capture/analysis accept no alternate port. Maintain one
COM28 owner; subagents must not execute status/capture.

## Analysis and limits

`analyze_dma.py` revalidates package/receipt/native identities, all 24 ordered
cases, and every configured/begin mode. It matches saved initial/final/configured
source/slot status to raw RX. Every saved begin/sample/end must equal the raw
parsed UART dictionary. Missing/duplicate/out-of-order samples, nested/extra or
unterminated cohorts, timed RX noise/reset/error, intervening TX, telemetry
loss, non-native pixel counts or divergent final software/native hashes reject
the report. Performance misses remain valid negative evidence.

It writes `analysis.json`, `groups.csv` and `comparisons.csv`. Mode-specific
groups pool exactly two 96-frame cohorts and report nearest-rank interval
P50/P95/P99/max, reciprocal median FPS, total-time average FPS, peak sample FPS,
12/28 FPS sample counts, simulation/raster/compose/submit/wait/present phases,
prepare timing, worker/join/service/ownership counters and heap/block minima.
Comparisons report on-minus-off interval deltas and percentage changes for each
scene/transport. Configuration snapshots retain stack high-water observations.
Do not add overlapping CPU/DMA phases to infer elapsed occupancy or claim an
optical refresh rate. Longer endurance, panel readback, owner motion and touch
checks remain separate work.

## Offline validation

```powershell
python "$dmaRig/test_rig.py"
python "$dmaRig/capture.py" --help
python "$dmaRig/analyze_dma.py" --help
```

Eight offline test groups pass. They use retained l/m/n captures and explicit
in-memory synthetic mode/phase mutations to check ABBA ordering, complete
matrix/mode grouping, mode/metric rejection, raw-data mutation, native-state
divergence, source/VALID-slot rejection, native-image binding and timed TX
guards, including rejection of raw cohort reordering with unchanged request
IDs and bodies. Synthetic raw bytes exist only in removed temporary files; no synthetic
measurement is saved as a capture or performance report. The test log is
`tool-validation-002.log`; `tool-validation-001.log` is retained as the earlier
seven-test receipt. Help and an offline plan against the preserved l/m/n
package/receipt/oracle also pass; that plan is not a claim the old image supports
the new live preparation command. No port is opened for these checks.
