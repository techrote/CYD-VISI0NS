# Offline Amber result reports

`report.py` converts a **closed, strictly analyzed** Amber capture into a fresh
Markdown report, complete CSVs and two PNG figures. It opens no serial port and
does not modify captures, package files, native artifacts or existing reports.
No new Amber hardware findings are claimed by preparing this tool.

From the repository root, after the normal analyzer has accepted a capture:

```powershell
$amberLab = 'experiments/voxel-worlds-003/evidence/amber003-physical-001'
$amberPackage = 'out/NEW-AMBER-PACKAGE/ota-app-only'
python "$amberLab/report-tools/report.py" --capture "$amberLab/fixed-NEW" --analysis "$amberLab/fixed-NEW/analysis.json" --package $amberPackage --output "$amberLab/fixed-report-NEW"
python "$amberLab/report-tools/report.py" --capture "$amberLab/trace-NEW" --analysis "$amberLab/trace-NEW/analysis.json" --package $amberPackage --output "$amberLab/trace-report-NEW"
```

Replace `NEW` paths with the actual preserved artifacts. `--analysis` may point
to an independently replayed analysis folder. All bound package, installation
and native files must remain available at the receipt paths. Output must be a
new directory; existing files are never overwritten. Python needs Matplotlib,
NumPy and Pillow in addition to the parent rig's dependencies.

## Validation and outputs

The tool requires `TIMING_AND_NATIVE_EVIDENCE_VALID`, verifies the current
package image/manifest and installation receipt, revalidates native PNG/raw
artifacts, and binds analysis to exact results/UART bytes. It replays the actual
strict raw parser and cohort/native audit and compares every calculated group,
comparison and counter back to the saved analysis. Modified summaries cannot
be presented merely because an analysis says PASS. Input bytes and validator
sources are checked again after rendering; a changed input prevents completion
of `report-manifest.json` and leaves the partial fresh folder for inspection.

- `REPORT.md`: pooled and individual-repeat direction, P50/P95/P99/max cadence,
  average FPS, phases, sampled memory, work/counter accounting, negative results,
  provenance and explicit acceptance limits.
- `cadence.png`: fixed N1/N4 complete P50 or ordinary cap0/cap30 average FPS.
  Each of three candidate trials keeps its own reference; every bar has192
  samples from two96-present repeats. Ordinary bars also show supplied steps.
- `phase-medians.png`: update/raster/prepare/wait and independently measured
  complete interval, kept separate because overlapping medians are not additive.
- `groups.csv`, `comparisons.csv`: strict analyzer fields with each
  `trial_variant` retained, including all phase percentiles and FPS fields.
- `repeats.csv`, `repeat-comparisons.csv`: each cohort's tails/FPS, work count,
  final App frame/hash, sampled heap/block, ending loop/worker stack watermark,
  telemetry/external-command counts and paired repeat direction.
- `trace-counters.csv`: ordinary-only begin/collect/end accounting. The Markdown
  separates measured96-present drops/clamps from whole-trace warmup counters.
- `report-manifest.json`: exact input, package, install/native, tool and output
  hashes. This file is written last to mark a completed offline report.

Figures programmatically reject footer/axis-label and title/legend overlap.
The equal-work and ordinary meanings remain separate: fixed cohorts have
identical supplied contexts and native endpoints126/504; ordinary modes may
execute different work and reach different camera states. Native final hashes
validate those actual endpoints. Neither implies LCD GRAM, optical refresh,
owner motion approval, sustained endurance or coverage of other presets.

Reference→cache includes common column-range refactoring, and worker→reference
combines arithmetic and concurrency. The report does not attribute their
entire difference to one mechanism. Zero/negative improvements and conflicting
repeat directions remain visible; faster updates without better complete
cadence are described as available fidelity headroom.

## Executed synthetic tests

```powershell
python experiments/voxel-worlds-003/evidence/amber003-physical-001/report-tools/test_report.py
```

[Checkpoint002](synthetic-tests-002.log) passes five test groups. They generate
both report types in explicitly labelled temporary directories, validate all
CSV groups/repeats and PNGs, check negative direction accounting, reject reused
output directories, wrong analysis/results/UART/package/native/install binding,
modified summaries and trace endpoint provenance, and refuse a completed
manifest after input mutation. Complete raw/cohort replay is real. Package,
installation and native validator functions are replaced inside these unit
fixtures; their production admission remains the parent rig's responsibility.
Fixture intervals intentionally adapt older retained samples and are **never
new CYD evidence**. Temporary reports are removed at the end of each test.
