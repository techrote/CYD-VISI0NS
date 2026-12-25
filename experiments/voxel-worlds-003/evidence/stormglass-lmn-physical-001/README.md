# Stormglass l/m/n physical comparison rig

The scripts in this folder prepare strict, repeatable native 320×240 UART
benchmark campaigns. This document describes tooling, not physical performance
of the new scenes. Root owns the CYD and stores separately named captures here.
Existing baseline-preflight/baseline-recheck directories must be preserved.

`campaign.py plan` is offline. `status` opens COM28 with DTR=RTS=false and sends
only a status query. `capture` changes scenes and renderer settings, then records
96 measured frames after the firmware's 30-frame warmup per cohort. No upload,
reset, BOOT or ROM command is included. Only the primary operator may run it;
agents must not open serial ports concurrently.

## Identity and evidence gates

The runner hashes the supplied `ota-app-only/firmware/firmware.bin` and checks
its exact byte count against the package manifest. For status and capture, a
retained-session install receipt must record PASS, the same full app hash,
source commit/tree and dirty state, captured first-frame self-test PASS, and
final normal VALID status. Live queries must match mission MAC
`b8:bb:11:82:b2:24`, chip/board, 4 MiB flash/no PSRAM, 240 MHz CPU, 40 MHz flash
and LCD, native dimensions/rotation, exact source commit/tree and dirty state,
and a running=selected VALID OTA slot. The live protocol does not expose a
binary SHA; full app binding comes from the verified package plus install
receipt, while current UART queries bind source and slot state.

The adapter reuses the established capture transport rather than weakening its
identity checks. It adds full package/receipt checks, per-sample metric/area
validation and a guard that refuses subsequent configuration traffic if a
benchmark times out without bench_end. Raw hexadecimal UART chunks, begin/end,
all ordered samples, settings, hashes, source identity and exact plan are kept.
Invalid attempts are retained and make final strict analysis reject the capture.

## Profiles

All runs disable HUD, FPS cap and partial updates, use 16-row strips, automatic
horizon, parameters `(0.5,0.5)`, and full 76,800-pixel generation/transmission.

| Profile | Matrix at two repeats | Timed frames | Purpose |
|---|---|---:|---|
| `smoke` | l/m/n × preset0 × stream × dual compute | 576 | Brief setup/timing check; set repeats1 for 288 frames |
| `qualification` | l/m/n × three presets × window/stream × dual compute | 3,456 | 36 matched scene/transport cohorts |
| `kernels` | l bounded/reference/visibility and n serial/interleaved/group4 × preset0 × window × compute0/1 | 2,304 | 24 matched exact-output kernel/schedule cohorts |
| `cores` | l/m/n × three presets × window/stream × raster parallel0/1 × compute0/1 | 13,824 | Optional full 144-cohort Cartesian worker matrix |

`parallel` controls the RGB565 raster row executor. `compute` controls the
scene-update worker; it is the relevant switch for v2n's schedule experiment.
The `kernels` profile keeps raster parallel=1 fixed and sweeps compute0/1.
v2n serial ignores the update worker; its interleaved/group4 variants can use
the worker. Compute availability and meaningful use still need physical checks.

Preview palettes are preserved: l `(2,2,1)`, m `(1,1,1)`, n `(2,1,7)`. The l
aliases use l's palettes/seed, and n aliases use n's palettes/seed. Every paired
mode, repeat and alias must retain seed, final frame hash and final state hash.
The alias scene IDs are explicit telemetry labels for the selected kernels.

## Operator commands

Run from the repository root. Set the two paths to the exact new package and
passing retained-session installation receipt produced by the operator:

```powershell
$lmnRig = "experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001"
$lmnPackage = "out/REPLACE-WITH-NEW-PACKAGE/ota-app-only"
$lmnInstall = "$lmnRig/REPLACE-WITH-INSTALL/receipt.json"

python "$lmnRig/campaign.py" plan --package $lmnPackage --install-receipt $lmnInstall --profile qualification --repeats 2
python "$lmnRig/campaign.py" status --package $lmnPackage --install-receipt $lmnInstall --output "$lmnRig/preflight-new-001"
python "$lmnRig/campaign.py" capture --package $lmnPackage --install-receipt $lmnInstall --profile qualification --repeats 2 --output "$lmnRig/qualification-001"
python "$lmnRig/analyze.py" --capture "$lmnRig/qualification-001" --package $lmnPackage --install-receipt $lmnInstall

python "$lmnRig/campaign.py" capture --package $lmnPackage --install-receipt $lmnInstall --profile kernels --repeats 2 --output "$lmnRig/kernels-001"
python "$lmnRig/analyze.py" --capture "$lmnRig/kernels-001" --package $lmnPackage --install-receipt $lmnInstall
```

For the preserved earlier O3 baseline status, use package
`experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/installed-image-001/ota-app-only`
and install receipt
`experiments/voxel-worlds-001/evidence/native-rendering-renaissance-001/ota-install-final-002/receipt.json`.
The l/m/n capture profiles require an image registering their scene IDs and
aliases; they cannot run on that earlier baseline image.

Output folders must be fresh. A successful capture returns to an animated,
HUD-free v2n audition at cap30. On uncertain benchmark completion, the runner
closes serial without sending restore commands; preserve its failed output,
wait for normal firmware completion, then perform a fresh non-reset status
query before deciding how to recover.

## Strict analysis

`analyze.py` rehashes package/receipt, checks initial/final live identity, proves
the retained plan equals the complete requested profile, validates exactly 96
ordered native samples per request, and matches every saved begin/sample/end
to raw UART dictionaries. Nested/extra/partial raw cohorts, timed RX noise,
intervening TX, mismatched requests, dropped telemetry, external commands,
missing matrix cases or divergent paired frame/state hashes reject the report.

It writes `analysis.json` and `groups.csv` with pooled and grouped sample count,
nearest-rank median/P95/P99, maximum interval, reciprocal median FPS, total-
time average FPS, peak instantaneous FPS, phase medians (simulation/raster/
compose/submit/wait/present), heap/largest-block minima and counts within the
12 FPS floor (83,333 µs) and 28 FPS stretch (35,714 µs). Timing failure remains
valid negative evidence; integrity failure is rejected rather than averaged.
Phase durations can overlap and must not be blindly summed.

## Offline validation

```powershell
python "$lmnRig/test_campaign.py"
python "$lmnRig/campaign.py" --help
python "$lmnRig/analyze.py" --help
```

Eight test groups passed on 2026-12-05 using a retained known-good physical
cohort and in-memory mutations. They reject wrong MAC/clocks/source/VALID slot,
missing/duplicate/wrong-request samples, incomplete native transfer, telemetry
loss, malformed raw lines, missing cohorts, changed saved timings and divergent
paired hashes. Raw packet splits are also checked. Temporary synthetic UART
files exist only inside the test's temporary directory and are removed; no
synthetic measurement is saved as evidence. CLI help and an offline baseline
package/receipt plan also passed. No serial port was opened for these checks.

The rig does not measure LCD GRAM, optical panel cadence, tearing, physical
touch, owner visual acceptance or longer endurance. No new-scene physical FPS
claim follows from these offline checks.
