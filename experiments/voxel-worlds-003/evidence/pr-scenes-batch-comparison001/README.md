# PR scene batch optimization comparison

**CLOSED:** [physical results](PHYSICAL-RESULTS-001.md) pass34 cohorts/3264 samples including smoke. All final software/native pairs match. All 72 ordinary-enabled and optional ordinary ABBA are deferred until after the owner resumes.

This folder prepares optional exact batch-projection attribution runs across PRs 28, 30, 31, 32, 33, 34, 35 and 36. It adds host-side tools only. It does not modify firmware, the existing PR-scene rig or its receipts.

The comparison profiles are:

| Profile | Workload | Native reference timing |
| --- | --- | --- |
| `smoke` | One PR36 representative, batch off then on, fixed N4; both must finish at App step 504 | Fresh exact-image fixed reference before capture |
| `ordinary-enabled` | All 72 presets, cap 30, batch on | Fresh actual-endpoint references after capture |
| `fixed-attribution` | Eight slowest-p50 representatives, one per PR, fixed N4, off/on/on/off | Fresh exact-image fixed references before capture |
| `optional-ordinary-attribution` | Same eight representatives, cap 30, off/on/on/off | Fresh actual-endpoint references after capture; step endpoints may differ |

Every cohort uses 30 warmup frames and 96 indexed samples, native 320x240 window transport, 16-row strips, prepare-before-wait, parallel render and compute enabled, HUD/damage off, x/y 0.5, automatic horizon, CPU 240 MHz, LCD 40 MHz and no PSRAM. The app build must be O3 with dependency O2 in the existing `cyd-serial-ota-pr-scenes-028-036` environment. Repeats are bounded to 1..3.

`representatives.json` records the exact source analysis and the maximum fixed-N1 interval p50 selected for each PR. It is an attribution workload, not a claim that these eight scenes represent each PR's full performance distribution.

## Offline plan

From the repository root:

```powershell
python experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/capture.py plan --profile smoke
python experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/capture.py plan --profile ordinary-enabled
python experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/capture.py plan --profile fixed-attribution
python experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/capture.py plan --profile optional-ordinary-attribution
```

Plans are offline and do not instantiate a serial link. A supplied baseline package is allowed for offline inspection. Physical `capture` requires the exact clean candidate package and a PASS retained-install receipt, rejects the 7d9446 baseline commit/tree, and writes to a new output directory beneath this folder. `run_frozen_capture.py` snapshots all imported host Python and catalog/lineage files before each capture, then checks file bytes, mtimes and firmware source fingerprint after the child exits.

## Candidate preparation and run ordering

1. Root supplies the new clean app-only candidate package and retained install receipt after the shared baseline/endpoint work is complete. Physical admission requires the exact root-approved candidate commit/tree in `SOURCE-LINEAGE.json`, a matching clean current firmware worktree and the standard PR-scene environment. The target image hash comes from the completed build/package. Physical identity, full build marker, board MAC, selected/running VALID image, retained-install and first-frame checks are inherited from the read-only lineage there.
2. Build native code from the exact candidate source/tree and generate `smoke` fixed oracles (or the full fixed-attribution set) before fixed capture.
3. Run the selected capture through the frozen launcher. The launcher delegates to the guarded COM28 capture child; this preparation did not open a port.
4. For either ordinary profile, close and hash the capture first, then generate the `trace` native manifest from each actual final App step. The manifest binds both `results.json` and raw `uart.jsonl` hashes.
5. Run `analyze.py` with the candidate package, retained install receipt and matching native manifest. Raw TX/RX order is audited from the saved UART file, including all four post-end status records per cohort and zero TX during a timed window.

The command shape for the smoke run is:

```powershell
$rig = "experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001"
$nativeExe = "C:\path\to\candidate-native.exe"
$candidatePackage = "C:\path\to\candidate-package"
$installReceipt = "C:\path\to\retained-install.json"
python "$rig/generate_oracles.py" --profile smoke --exe $nativeExe --package $candidatePackage --install-receipt $installReceipt --output "$rig/smoke-oracles-001"
python "$rig/run_frozen_capture.py" --tool-freeze "$rig/smoke-tools-001" capture --profile smoke --package $candidatePackage --install-receipt $installReceipt --oracle-manifest "$rig/smoke-oracles-001/manifest.json" --output "$rig/smoke-run-001"
python "$rig/analyze.py" --capture "$rig/smoke-run-001" --package $candidatePackage --install-receipt $installReceipt --oracle-manifest "$rig/smoke-oracles-001/manifest.json" --tool-freeze "$rig/smoke-tools-001" --output "$rig/smoke-analysis-001"
```

For an ordinary run, substitute either profile name below. Generate its actual-endpoint oracle only after the capture has closed:

```powershell
$ordinaryProfile = "optional-ordinary-attribution"
python "$rig/run_frozen_capture.py" --tool-freeze "$rig/ordinary-tools-001" capture --profile $ordinaryProfile --package $candidatePackage --install-receipt $installReceipt --output "$rig/ordinary-run-001"
python "$rig/generate_oracles.py" --profile $ordinaryProfile --exe $nativeExe --package $candidatePackage --install-receipt $installReceipt --capture "$rig/ordinary-run-001" --output "$rig/ordinary-oracles-001"
python "$rig/analyze.py" --capture "$rig/ordinary-run-001" --package $candidatePackage --install-receipt $installReceipt --oracle-manifest "$rig/ordinary-oracles-001/manifest.json" --tool-freeze "$rig/ordinary-tools-001" --output "$rig/ordinary-analysis-001"
```

All capture, freeze, oracle and analysis output directories must be new and stay inside this folder.

Fixed N4 compares each batch mode at the same 504-step endpoint and checks final native frame/state hashes against the candidate executable. Ordinary attribution deliberately does not demand equal endpoints: batch modes can accrue different simulation steps at cap 30, so the report preserves each actual endpoint, step/drop/clamp counters and its own exact native reference. No LCD GRAM or optical timing result is claimed.

The controller and analyzer use synthetic-only mocked fixtures in `test_batch_compare.py`; no test constructs a real serial class instance. No physical capture is part of this preparation.
