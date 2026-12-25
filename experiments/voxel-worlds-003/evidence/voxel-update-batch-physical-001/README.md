# Exact voxel update batching: physical qualification rig

**Completed: 72 physical ABBA cohorts / 6,912 measured presents, raw and final
native audits PASS.** The [results report](PHYSICAL-RESULTS-001.md) records the
exact installed image, gains, misses, tails and remaining optical/endurance
gates. Root alone owns COM28. This folder retains separate fixed-work and ordinary-playback plans. Existing
DMA/l/m/n tools and captures remain frozen; shared helpers are imported
read-only. Do not overwrite root's `baseline-preflight-001`.

| Profile | Controlled comparison | Total |
|---|---|---|
| `fixed` | Three scenes × N=1/2/3/4 × batch off/on/on/off | 48 cohorts, 4,608 measured presents |
| `trace` | Three scenes × cap 0/30 × batch off/on/on/off | 24 cohorts, 2,304 ordinary measured presents |

Each cohort has 30 warmup and 96 measured presents. Scenes are Lantern,
Amber and interleaved Breakwater, preset 0, palettes 2/1/2. All use native
320×240, window transport, 16-row strips, preparation on, raster/update workers
on, parameters (.5,.5), automatic horizon and HUD/damage off. CPU 240 MHz,
LCD/flash 40 MHz, no PSRAM. Fixed mode has cap 0 and exactly N supplied steps
per present. Trace uses the actual interactive accumulator with 0..4 supplied
steps per present, cap/clamp/drop handling and no fixed-N assumption.

The suite requires live `batch 0|1`, `benchsteps 1..4`, full mode-bearing status,
`bench`/`trace` metadata, actual ending App step and a correlated four-record
post-end status response. An older image lacks this contract and must fail
preflight before configuration. Live trace mode ignores the saved `bench_steps`
setting; it is held at 1 to keep its qualification metadata unambiguous.

## Operator sequence

Build/package/install through the owner-approved resident updater first. Use
the new exact app-only package, retained PASS install receipt and fresh native
evaluator from that image's firmware inputs. Paths below are placeholders,
never an instruction to reuse the previous image's references:

```powershell
$batchRig = "experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001"
$batchPackage = "out/NEW-BATCH-PACKAGE/ota-app-only"
$batchInstall = "$batchRig/NEW-INSTALL/receipt.json"
$batchNative = "build-stormglass-lmn/Release/visions.exe"

# Offline help/plans/tests, no serial connection:
python "$batchRig/capture.py" --help
python "$batchRig/capture.py" plan --profile fixed --package $batchPackage --install-receipt $batchInstall
python "$batchRig/capture.py" plan --profile trace --package $batchPackage --install-receipt $batchInstall
python "$batchRig/test_rig.py"

# Exact fixed references before hardware timing (12 scene/N keys, compute0/1):
python "$batchRig/generate_oracles.py" --exe $batchNative --package $batchPackage --output "$batchRig/fixed-oracles-001"

# ROOT ONLY, one COM28 owner; no BOOT/reset is performed:
python "$batchRig/capture.py" status --package $batchPackage --install-receipt $batchInstall --output "$batchRig/new-image-preflight-001"
python "$batchRig/capture.py" capture --profile fixed --package $batchPackage --install-receipt $batchInstall --oracle-manifest "$batchRig/fixed-oracles-001/manifest.json" --output "$batchRig/fixed-abba-001"

# Only after capture is terminal and serial closed:
python "$batchRig/analyze.py" --capture "$batchRig/fixed-abba-001" --package $batchPackage --install-receipt $batchInstall --oracle-manifest "$batchRig/fixed-oracles-001/manifest.json"

# ROOT ONLY: ordinary interactive trace, native references generated afterward:
python "$batchRig/capture.py" capture --profile trace --package $batchPackage --install-receipt $batchInstall --output "$batchRig/trace-abba-001"
python "$batchRig/generate_oracles.py" --exe $batchNative --package $batchPackage --install-receipt $batchInstall --trace-capture "$batchRig/trace-abba-001" --output "$batchRig/trace-oracles-001"
python "$batchRig/analyze.py" --capture "$batchRig/trace-abba-001" --package $batchPackage --install-receipt $batchInstall --oracle-manifest "$batchRig/trace-oracles-001/manifest.json"
```

All output directories must be fresh. Analysis files use exclusive admission;
preserve completed/failed outputs. Reanalyze a closed capture with
`analyze.py --output NEW-FOLDER` to retain previous derived results without
rerunning hardware. Choose a fresh capture name for hardware retries.
Successful capture leaves interleaved Breakwater preset 0, palette 2, cap 30,
window/rows16, preparation and batching on, `benchsteps 1`, HUD/damage off.

## Evidence gates and native reference semantics

Package size/SHA and retained install self-test PASS bind the exact app image;
live queries bind mission MAC `b8:bb:11:82:b2:24`, chip/board, clocks, dimensions,
full source/tree/dirty state and normal selected/running VALID OTA slot. The
UART protocol has no whole-app SHA query. DTR/RTS stay false before opening
fixed COM28. Other specimen ports are unavailable as options.

Every configuration command has a unique request ID, four exact correlated
status records and identity/mode/config guards. No commands occur between a
timed request and its end plus post-end quartet. That quartet must retain
source/VALID/modes/configuration and report `step=app_step_end`. A timeout,
malformed/extra/partial response, telemetry loss, counter regression or native
mismatch closes serial with no restoration command. Atomic JSON publication
retries host I/O only; it never repeats a UART command. Persistent I/O failure
preserves the previous complete receipt and may retain a `.pending` snapshot.

Raw UART retains every transmitted and received byte. Analysis audits all TX
order, response correlation, actual temporal ABBA order, complete sample
counts/order, mode metadata, no extra commands/noise, phase fields and full
76,800 generated/transmitted pixels with 15 submissions and zero skips.

Fixed references finish at 126×N App steps: 126/252/378/504. Trace references
use each closed cohort's **actual `app_step_end`**, with measured sample steps
matching end minus collection-start App step. Warmup, clamp/drop and accumulator
boundary counters are retained separately. Trace references bind hashes of
the closed results/raw files. Compute0/1 native outputs must match, native
commit/full tree markers must match the app package, and PNG inversion must
reconstruct exact little-endian RGB565 and its FNV-1a64 hash. Unchanged native
sequential stepping is the independent oracle for batched target output.

Trace capture ends `CAPTURED_PENDING_NATIVE` until its dynamic references and
analysis pass; it cannot claim accepted timing from startup or partial files.
The analyzer reports interval P50/P95/P99/max, reciprocal median and total-time
average throughput, floor-12/stretch-28 sample counts, all phase tails,
heap/block minima, supplied step counts and per-trace clamp/drop deltas.
Status snapshots retain stack observations. Trace modes may supply different
amounts of simulation work: faster intervals alone do not prove an equal-work
speedup or smoother motion. No software result establishes LCD GRAM, optical
cadence, tearing, contact latency, visual appeal or sustained endurance.

Offline tests use explicitly synthetic in-memory mutations of retained older
captures and removed temporary files. They are guard tests, not new hardware
measurements. Ten offline groups, three CLI help checks and both profile plans
pass in [tool-validation-001.log](tool-validation-001.log). Independent protocol
review also passed. The completed physical timings are separate from these
synthetic guard checks; preserve both the captures and original tool evidence.
