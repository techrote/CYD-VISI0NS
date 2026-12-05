# Offline follow-up reporter

The new `report.py` derives verification/repeat helpers from the initial frozen
reporter with [exact lineage](source-lineage.json), then adds study/preset/N/
actual-compute grouping, two figures and comparison context. It does not edit
the initial reporter or any capture. Inputs and initial report proofs are
revalidated; only a fresh output directory is accepted.

From the repository root:

```powershell
$f = 'experiments/voxel-worlds-003/evidence/amber003-followup-001'
$a = 'experiments/voxel-worlds-003/evidence/amber003-physical-001'
python "$f/report-tools/test_report.py"
python "$f/report-tools/report.py" --capture "$f/fixed-abba-001" --analysis "$f/fixed-abba-001/analysis.json" --package "$a/installed-image-001/ota-app-only" --initial-fixed-report "$a/fixed-report-001" --initial-trace-report "$a/trace-report-001" --output "$f/report-NEW"
```

The strict current audit reruns raw temporal order, mode/configuration/steps and
all48 final native pairs. Report inputs include package/image/manifest,
installation/native/artifact/validator hashes; initial report manifests bind
their own original files. Hashes are checked again after rendering. All current
comparisons retain reference/candidate compute,24 groups,48 individual cohorts
and24 paired repeat comparisons. Fixed and ordinary historical endpoints are
explained separately; data are never pooled or percentages multiplied.

Outputs: REPORT.md, cadence.png, phase-medians-N1.png, full groups/comparisons/
repeats/repeat-comparisons CSVs, and final report-manifest.json. Complete phase
P50/P95/P99/max and FPS/resource fields remain in CSV for both N1/N4; the phase
figure explicitly shows N1 only. Figures check footer, title/legend and
annotation collisions.

[Synthetic checkpoint002](synthetic-tests-002.log) passes four test groups:
full temporary reporting/grouping/modes/outputs, bound-input and preset/compute
summary mutations, changed initial proof rejection, and input mutation before
completion. Native validation alone is replaced in these unit fixtures; actual
raw/cohort/package/install/initial-context verification runs. Timings and hashes
in those fixtures are explicitly synthetic and never retained as new evidence.

The first real figure inspection caught two-line bar-label collisions. Its
outputs/source are preserved under [superseded](superseded/README.md).
The corrected, inspected real report is [report-001](../report-001/REPORT.md).
Its regenerated manifest binds the corrected source and figures; capture data
and frozen preparation provenance001 remain unchanged.
