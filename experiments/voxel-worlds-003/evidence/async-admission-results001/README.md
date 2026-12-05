# Offline admission phase/resource reporting

**Physical 1→3→10 progression is closed and strictly replayed: 14/14 passes,
42 accepted contexts and 126 phase observations.** The final reviewed output is
[report-003/REPORT.md](report-003/REPORT.md), with [phase chart](report-003/phase-memory.png)
and exact [manifest](report-003/manifest.json). All active snapshots have free
39,648 B/largest 14,324 B; all restored and one-second settled observations
have free 126,996 B/largest 86,004 B. Observed net back+engine consumption after
Scene release is 87,672 B. That is distinct from nominal request arithmetic.
Producer remaining-stack HWM is 7,416–7,432 B; owner minimum is 3,836 B.
Sync/input/telemetry losses are zero in the accepted records.

The initial configured baseline is 127,196 B, 200 B above the first
before-release observation; its cause remains unproven. Subsequent configured
and restored observations are 126,996 B. The 33,816 B minimum-free API result
is a sum of regional historical low-watermarks, **not** a directly observed
simultaneous global peak. These finite admission results are no FPS/display
overlap/pixel/endurance qualification.

This helper reads only **closed** captures and their completed strict analyses.
It never opens a port, runs a probe, changes the source or mutates raw evidence.
Preparation tests use temporary, explicitly labelled synthetic fixtures.
Root separately supplied all three terminal physical capture/analysis paths;
no live-writing output was read.

`report.py` accepts the first one, two or all three consecutive stages of the
reviewed 1→3→10 progression. Each is bound to the same new admission package and
successful retained install/first-frame receipt. It reruns the frozen strict
analyzer, compares the complete saved analysis, validates raw summaries, and
reconstructs each prior-run link from audited raw and the preceding capture's
actual results hash. A negative last stage can be reported; it cannot authorize
the next stage. Running, uncertain, reordered, mutated and unbound inputs reject.

Run from the repository root after root supplies actual completed paths:

```powershell
$admissionResults = 'experiments/voxel-worlds-003/evidence/async-admission-results001'
$admissionPackage = 'experiments/voxel-worlds-003/evidence/async-admission-integration-001/candidate-image-001/ota-app-only'
python "$admissionResults/report.py" --package $admissionPackage --install-receipt NEW-INSTALL-RECEIPT.json --capture CLOSED-ONE-DIR --analysis CLOSED-ONE-ANALYSIS/analysis.json --capture CLOSED-THREE-DIR --analysis CLOSED-THREE-ANALYSIS/analysis.json --capture CLOSED-TEN-DIR --analysis CLOSED-TEN-ANALYSIS/analysis.json --output FRESH-REPORT-DIR
```

Repeat `--capture` and `--analysis` in corresponding stage order. Omit both later
pairs to report only the first stage. `--output` must not exist. The reporter
records package/install/helper/raw/results/analysis/output hashes and rechecks
input bytes after writing. Its own manifest is a new checkpoint, independent
of the frozen rig and preceding source/prototype receipts.

Outputs include:

- `REPORT.md`: per-probe nine-phase heap/largest/lifetime-minimum/owner remaining
  stack tables, actual allocation/retirement/restore deltas, job counts and
  producer remaining-stack HWM, and one-second settled repeat observations.
- `phase-resources.csv`, `probe-jobs-deltas.csv`, `settled-resources.csv`: all
  individual observations with stage/probe/request IDs. Delta sign is after
  minus before; negative free-heap values mean observed net consumption.
- `phase-memory.png`: stage median and observed range at each phase, with no
  pooling of raw probe tables or invented reclamation timing.
- `manifest.json`: exact binding and generated-output hashes.

Requests (76,800-byte back, 2,272-byte aligned control and 8,192-byte stack) are
separate from observed heap deltas. StaticTask_t's 344-byte API size is not the
dynamic allocator's actual TCB charge. Owner completion and joined stop protect
owner memory; they do not prove when the RTOS idle task reclaimed its distinct
stack/TCB. The 20 ms phase and one-second snapshots remain sparse observations.
Resource trend stops cover free-heap loss **or** largest-block decline.
The report also preserves any gap between configured pre-probe status and the
first before-release phase. Recovery to that first phase does not establish
pre-boot or pre-probe recovery. Lifetime minimum is cumulative history since
boot, rather than an inferred simultaneous phase-specific peak. More precisely,
the API sums regional low-watermarks potentially reached at different times;
that sum can be below the actual global simultaneous minimum. The bound
[SDK semantics note](SDK-MINIMUM-SCOPE.md) records the checked local source.

Frame 0 and public scalar restoration do not establish restored physical
pixels, an LCD GRAM image or continued camera time. A later reselecting bench
cannot prove the restore result. This tool reports no FPS, displayed overlap,
optical cadence, touch-during-loan qualification or long endurance.

Reproduce the temporary synthetic checks:

```powershell
python "$admissionResults/test_report.py"
```

Tests exercise the actual capture/controller/analyzer with a fake Link and
clock; all generated captures, analyses, reports and chart fixtures stay under
temporary directories and are labelled synthetic. No serial object is created.

[offline-tests-004.log](offline-tests-004.log) records five passing groups after
the final scope/plot changes. All fourteen-probe reporting and rejection cases
remain temporary synthetic fixtures. [Validation receipt](validation-001.json)
binds the final helper, test log, report outputs and checked local SDK header.

`report-001` is the first complete real-data generation; `report-002` adds the
precise per-region minimum-free explanation; final `report-003` also moves the
legend outside the plotted values. Earlier outputs/manifests are retained
unchanged. `preparation-receipt-001.json` remains the original offline checkpoint,
and therefore intentionally records the earlier helper rather than pretending
it covered subsequent real reports.
