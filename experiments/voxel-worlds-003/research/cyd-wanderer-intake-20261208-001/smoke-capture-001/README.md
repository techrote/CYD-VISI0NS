# WANDERER new-board route and cadence smoke

## Scope

This packet is an offline-reviewed, root-run follow-on to the candidate-002
resident install. The install receipt records the new board MAC
`b4:a6:4a:7a:fd:a8`, source `8a5cab55e814993361ba0aa3724746eacaa110a4`, dirty
tree `3b75333361c2826498520ef2a18dd76845cc1bfa3039df050f2c4a949ace259e`,
app SHA-256 `b3d1c6150de5d8d716b009e31b24fcef4c80c5b12e6b45f55769395fc16fe4f2`,
running App1 at `0x190000`, and image state VALID (`2`). Its retained first-frame
self-test passed. The helper receipt SHA is pinned in `offline-plan-001.json`.

The runner makes one read-only `status` request before changing runtime state.
It stops before any scene command if MAC, source/tree, board profile, App1 slot,
slot size or VALID state differs. It then keeps HUD off, sets `cap_fps=0` and
unpaused state, and captures three 4-second no-host-TX windows:

| FX | Scene | Preset | Palette | Default seed |
| ---: | --- | ---: | ---: | ---: |
| 55 | `voxelworld` | 1 | 1 | 1464816204 (`0x574f524c`) |
| 64 | `canopy` | 1 | 0 | 1369948382 (`0x51a7c0de`) |
| 89 | `stormglass-v2b` | 2 | 0 | 1397839410 (`0x53515632`) |

Seeds and FX mappings were checked against this isolated checkout's
`kWanderFx` and scene registry. Each interval starts with an explicit correlated
status that clears the firmware's interval counters. The post-window status
records `wander_perf.interval_count`, `interval_sum_us` and `max_interval_us`,
then computes an average completion cadence from the firmware counters. This is
software display-completion timing; it does not measure LCD scanout or panel
pixels. It is a four-second status-bracketed aggregate: serial servicing and
the start/end status boundaries are part of the observation, so it is not an
isolated frame benchmark and it has no per-frame percentile distribution. The
adapter does not compare a native endpoint hash because no exact
whole-application native endpoint was generated for this dirty WANDERER build.

The control smoke resets `fx 55` before each left/right injection, observes the
heading during the firmware's 900 ms hold, and checks that it stops changing
after the timed release. Two centered reverse injections must toggle the
reported reverse state on and off. These are serial-injected calls to the App
input path. They do not test the physical touchscreen or physical-contact
latency.

## Command parsing and response correlation

In this source, `fx NN` and `steer ...` are handled before the ordinary
request-ID command parser. The adapter sends those strings raw and unprefixed.
The FX handler emits a status burst using the previously held request ID, so the
adapter records that burst as uncorrelated diagnostic data, drains all six
events, and then sends a fresh tagged `status` request. Scene and identity checks
use only the fresh response. Steering has no immediate status response; the
adapter waits without host TX and follows with a fresh tagged status.

The six-event burst order is `status`, `wander_perf`, `wander_pose`,
`touch_status`, `resource_status`, `ota_status`. Five events carry the request
ID. Current `wander_pose` omits it, so the adapter binds that row only by its
position inside the sequential burst. There is one serial owner and no
overlapping requests. Any extra event other than the known `wander_transfer`
stops the run. A route transfer is saved and stops scene-specific cadence
attribution before the next cohort.

The UART audit reconstructs the complete TX list from the raw log, requires it
to match the saved command sequence, and rejects every TX timestamp that falls
inside any no-TX interval. The command guard independently blocks adapter
transmission during those intervals. This cannot detect electrical injection
or physical screen input; the operator must keep the panel untouched. The
firmware's status counters and `touch_status.scope` are preserved as diagnostic
context, not treated as proof that no external touch occurred.

## Offline plan and tests

From the source244 worktree root:

```powershell
$rig = "experiments/voxel-worlds-003/research/cyd-wanderer-intake-20261208-001/smoke-capture-001"
python -B "$rig/smoke_capture.py" plan
Push-Location $rig
python -B -m unittest -v test_smoke_capture.py
Pop-Location
```

The plan validates the candidate package manifest/image, checks all 129 archived
source entries against their receipt and the isolated source checkout, verifies
the retained candidate-002 install receipt, and validates the actual six-event
new-board startup fixture extracted from the retained UART log. It does not
import pyserial, instantiate the generic link, or access COM. Nine synthetic
checks cover MAC/tree/slot/VALID correlation, status ordering and schema,
two-strip heap telemetry shape, and raw versus tagged command TX. Results are in
`offline-plan-001.json` and `synthetic-tests-001.log`.

## Root-run command

Only root owns COM28. After reviewing the frozen script and confirming the
panel is untouched, the bounded one-pass capture command is:

```powershell
$rig = "experiments/voxel-worlds-003/research/cyd-wanderer-intake-20261208-001/smoke-capture-001"
python -B "$rig/smoke_capture.py" capture `
  --physical `
  --owner-confirmation SOLE_COM28_OWNER_B4A64A7AFDA8_NO_TX_DURING_QUIET_WINDOWS `
  --output "$rig/capture-001"
```

`capture-001` must be a fresh directory. The only emitted commands are the
read-only status/configuration commands listed in the plan, raw FX selections,
and raw steering stimuli. The runner has no flash, OTA, reboot, BOOT or ROM-loader
path. It does not retry or restore settings. It leaves the last selected scene
active; root can use the separately reviewed `restore_source244.py` after
reviewing the closed capture. On any identity, slot, profile, event, no-TX,
source-freeze or raw-log mismatch, the runner closes COM and preserves partial
artifacts for review.

## Limits

- A completion-rate aggregate from `wander_perf` is not physical FPS, panel
  refresh, optical output, or a comparison against another board/build.
- `wander_pose` has no request ID in the firmware schema; its association is
  sequential, not individually correlated.
- Injected steering is distinct from physical touch.
- No native whole-app endpoint or display hash is claimed.
- On a route transfer the event is retained and the adapter stops before
  assigning the following interval to the original scene.
- The running image has no runtime app-binary SHA field. The capture binds its
  install receipt and runtime full source/tree, MAC and App1 VALID status.
