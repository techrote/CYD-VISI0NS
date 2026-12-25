# PR28/30–36 scene qualification

Owner-requested review, fixes, application-only resident update and physical
benchmarks of PRs 28, 30, 31, 32, 33, 34, 35 and 36. The stack adds 24 families
and 72 presets. The clean image is installed with first-frame/VALID proof.
Both phases are complete: fixed N1 and ordinary accumulator playback pass
144 cohorts / 13,824 measured frames / all 144 final software image/state pairs.
The [canonical combined report](report-baseline001/report-002/REPORT.md) retains
per-preset tails, simulation drop/clamp counters, phase budgets and both native
atlases. This packet records the historical source-7d baseline; the installed
exact batch candidate has its own [integration packet](../pr-scenes-batch-integration001/README.md).

## Completed fixed-work phase

[Raw capture](fixed-072-001/results.json) and
[strict analysis](fixed-analysis001/analysis.json) pass **72 cohorts / 6,912
measured frames / 72 exact final native software image and state pairs**.
Every case uses 30 warmup frames, 96 measured frames and ends at App step 126.
Individual preset averages span 10.812–21.740 FPS; worst interval 93.121 ms.
The [fixed report](report-baseline001/fixed-report-002/FIXED-RESULTS.md) separates
the eight packs, full tails and nested phase budgets. The
[native atlas](report-baseline001/atlas-fixed-n126/all-72-native.png) includes
all 72 references at their original 320×240 cell dimensions.

The [independent peer replay](../../research/pr-scenes-028-036/rig-peer-review-001/REVIEW.md)
validates raw command order, typed samples, full-frame transfers,
status quartets and all native endpoints. It preserves an additive host
source-attribution note: original scripts loaded before a host-only edit
were recovered byte-exact; finally-recorded hashes describe later path bytes.
Original results, raw UART and old receipt fields remain intact.

The [retained install](install-candidate-001/receipt.json) binds clean source
`7d9446cfb691287efe4ccadb7727d6bf0a9dd15c`, input tree
`718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410`,
app 972,032 B SHA256
`0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4`,
selected/running `0x190000` VALID. [Ready-image audit](ready-image-audit-001.json)
binds all 209 firmware inputs, compiler and retained ELF/map archive.
[Native qualification](native-qualification-001.json) records 64 distinct
checks passing after a test-only legacy roster assertion correction.

Ordinary cap-30 / batch-0 playback is closed in
[trace-072-001](trace-072-001/results.json), with strict/native
[analysis](trace-analysis001/analysis.json), actual-endpoint
[oracles](trace-oracles001/manifest.json) and a passing eleven-file
[source freeze](trace-072-001-tools/receipt.json). Individual preset average FPS
spans 3.764–12.469; the largest observed interval is 268.073 ms. Measured windows
drop 12,262 simulation steps and clamp 344.8 seconds; warmup-inclusive counters
are kept separately. All ordinary samples miss 20/24/30 FPS. These are useful
misses: the original implementation reprojects after each supplied catch-up
context, motivating the separate exact final-projection candidate. Fixed and
ordinary workloads are not an equal-work optimisation comparison.

These are software timing/state measurements; panel readback, optical cadence
and owner visual acceptance remain separate evidence categories.

## Source and operating controls

The baseline adopts original renderer arithmetic from cumulative tip
`594f8a2c6170f828c1e77f1887ea476d6157981c`. Exact heads, import hashes and
independent native reviews are in
[`../../research/pr-scenes-028-036/`](../../research/pr-scenes-028-036/).
Source files receive a compile gate only. Existing roster indices are
preserved; the 24 families are appended under `VISIONS_PR_SCENES_028_036`.

Build environment: `cyd-serial-ota-pr-scenes-028-036`, application O3,
dependencies O2, CPU 240 MHz, LCD 40 MHz, native 320×240, 16-row strips,
resident dual-slot updater. No async display/admission probe is enabled.
Only the nested `ota-app-only` package is eligible for installation.

Source/native/target/package, retained COM28 identity/first-frame/VALID install,
fixed-work and ordinary playback phases pass. Raw/native/type replay and source
freeze checks pass. Longer endurance, physical touch and optical cadence remain
separate follow-up qualification.
Any subsequent batch optimisation is a separately identified source/image.
