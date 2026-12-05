# Exact Amber003 physical comparison

**Completed:48 physical ABBA cohorts/4,608 measured presents, full raw/native
audits PASS.** The [combined report](PHYSICAL-RESULTS-001.md) binds exactD37
source/tree/app, retained first-frame/VALID installation, gains, negative
cache result, budgets and remaining optical/endurance gates. The earlier
batching image remains separate; these results belong to the new Amber image.

The comparison preserves current Amber and adds three separately selectable
exact implementations from [Amber003](../../prototype-amber-kernel-003/README.md):

| ID | Work | Parallel-update capability |
|---|---|---|
| `stormglass-v2m` | Current reference projection | false |
| `amber003-cache` | Sky row/sun caches, existing span arithmetic | false |
| `amber003-math` | Caches, hoisted shades/offsets, exact signed recurrence | false |
| `amber003-worker` | Same math, joined independent column worker | true |

No quotient LUT, extra framebuffer, resolution reduction, map/detail change,
palette change or unapproved clock change is introduced. Every arena remains
101,376 B. Exact native equality and lineage are separate from hardware speed.

## Profiles and evidence contract

| Profile | Plan | Measured presents |
|---|---|---:|
| fixed | Three candidates × N1/4 × reference/candidate/candidate/reference | 24 cohorts ×96 =2,304 |
| trace | Three candidates × cap0/30 × the same ordering | 24 cohorts ×96 =2,304 |

Each cohort has30 warmup presents. Hold batch1, prepare1, native320×240,
CPU240/LCD40 MHz, window16, raster/compute requests1, preset0, palette1,
parameters(.5,.5), horizon auto, HUD/damage off. Only the worker alias actually
uses the requested update worker. Both configured and post-end resource rows
must report truthful capability. Cache-only and math-only remain serial.
All aliases use the preserved Amber default seed0x414d4252.

Fixed mode supplies equal contexts and ends at126 or504 App steps. The eight
fresh native keys cover all four scenes at those steps; compute0/1 and all
four aliases must match exact state and full RGB565 pixels. Trace mode retains
ordinary accumulator/cap/clamp/drop handling and actual sample step counts.
Generate its native keys only after the closed capture, at each actual final
App step. Different elapsed windows can reach different camera endpoints.

The strict analyzer retains all-command temporal order, ABBA order, correlated
begin/96samples/end/post-end quartet, complete native pixels/submissions,
quiet timed windows, source/tree/selected VALID identity and final native
state/image hashes. It rejects incomplete, modified or noisy evidence.
Never send status/configuration commands during a cohort. Status opens fixed
COM28 with DTR=RTS=false before opening and closes it without a reset.
Subagents never own serial; root is the sole mission-board operator.

The new package must be normal app-only for the mission MAC and environment
`cyd-serial-ota-amber003`, with LMN/Amber/boot-smoke flags and appO3/dependencyO2.
Require the complete firmware input fingerprint, retained first-frame self-test
PASS and selected/running VALID. The old batching package is rejected before
UART by this rig. A package manifest alone is not physical qualification.

## Reproduce

From the repository root, after a fresh complete build/package/install:

```powershell
$amberRig = 'experiments/voxel-worlds-003/evidence/amber003-physical-001'
$amberPackage = 'out/NEW-AMBER-PACKAGE/ota-app-only'
$amberInstall = "$amberRig/NEW-INSTALL/receipt.json"
$amberNative = 'out/NEW-AMBER-NATIVE/Release/visions.exe'
python "$amberRig/test_rig.py"
& "$amberRig/build-native.ps1" -Tag NEW
# ROOT ONLY; clean source, reviewed complete target image and one COM28 owner:
python "$amberRig/install.py" --physical --commit --package $amberPackage --baseline-package 'experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/installed-image-001/ota-app-only' --baseline-install-receipt 'experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/install-candidate-001/receipt.json' --output "$amberRig/install-NEW"
# Set $amberInstall to that new retained receipt before capture:
$amberInstall = "$amberRig/install-NEW/receipt.json"
python "$amberRig/capture.py" plan --profile fixed --package $amberPackage --install-receipt $amberInstall
python "$amberRig/generate_oracles.py" --exe $amberNative --package $amberPackage --output "$amberRig/fixed-oracles-NEW"
# ROOT ONLY; one COM28 owner:
python "$amberRig/capture.py" status --package $amberPackage --install-receipt $amberInstall --output "$amberRig/preflight-NEW"
python "$amberRig/capture.py" capture --profile fixed --package $amberPackage --install-receipt $amberInstall --oracle-manifest "$amberRig/fixed-oracles-NEW/manifest.json" --output "$amberRig/fixed-NEW"
# Only after terminal capture/closed port:
python "$amberRig/analyze.py" --capture "$amberRig/fixed-NEW" --package $amberPackage --install-receipt $amberInstall --oracle-manifest "$amberRig/fixed-oracles-NEW/manifest.json"
# ROOT ONLY; ordinary trace:
python "$amberRig/capture.py" capture --profile trace --package $amberPackage --install-receipt $amberInstall --output "$amberRig/trace-NEW"
python "$amberRig/generate_oracles.py" --exe $amberNative --package $amberPackage --install-receipt $amberInstall --trace-capture "$amberRig/trace-NEW" --output "$amberRig/trace-oracles-NEW"
python "$amberRig/analyze.py" --capture "$amberRig/trace-NEW" --package $amberPackage --install-receipt $amberInstall --oracle-manifest "$amberRig/trace-oracles-NEW/manifest.json"
```

All output directories must be fresh. Use `analyze.py --output NEW-FOLDER` to
retain an independent replay without overwriting a completed capture. Any
UART/identity/counter/host-write failure closes the sole link without sending
restoration or retrying a UART command. Success leaves the worker alias p0,
palette1, batch1/prepare1, cap30, window16, benchsteps1 and HUD off.

## Interpretation and implementation lineage

The [initial derivation](source-lineage.json) records frozen batching-tool
inputs. `make_initial_rig.py` is a one-shot derivation, not an updater; later
manual changes add package-environment admission and explicit reference/
candidate metric names. Existing batch/DMA captures and helpers stay unchanged.
Twelve [synthetic mutation/failure tests](tool-tests-003.log) exercise grouping,
alias capability, exact native keys, sample work, trace accounting, source/
raw/plan/order rejection, old-package rejection and no-retry failure closure.
Synthetic fixtures adapt old samples in temporary files; they are never new
measurements. Earlier nine/ten-test logs remain preserved. The additional
installer tests cover deliberate update flags and the retained updater's
two-record identity snapshot; full capability admission follows in the
four-record capture preflight. The existing retained updater keeps the UART
open across software COMMIT, preserving the first-frame self-test event.

Record update and complete interval P50/P95/P99/max, median/average/peak FPS,
drops/clamps, heap/block/stack observations and worker metadata. A faster
projection with unchanged complete cadence may create fidelity headroom but
does not establish an FPS gain. Existing measured dual-core projection cannot
be substituted for a future single-core asynchronous producer budget.
Other presets/control extremes, worker0/1, sustained transitions/endurance,
LCD GRAM and owner motion/optical review follow the initial comparison.
