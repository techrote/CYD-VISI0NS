# Independent WANDERER candidate-002 review

## Verdict

I found no offline package, protocol, or resident-update blocker for the
qualification-only new-board trial. Root's retained physical install receipt
now records the candidate's first-frame self-test PASS and App1 VALID on the
new MAC. The app remains a hold candidate: the route/cadence and serial-injected
steering smoke is a separate measurement, and this work does not establish
physical touch behavior, LCD output, production readiness, or cross-board
performance.

The current candidate is
`research/cyd-wanderer-intake-20261208-001/new-board-rift-candidate-002/`.
Candidate-001 is superseded and is not a run target.

## Package and provenance

- Candidate-002 manifest binds MAC `b4:a6:4a:7a:fd:a8`, source commit
  `8a5cab55e814993361ba0aa3724746eacaa110a4`, dirty source-tree hash
  `3b75333361c2826498520ef2a18dd76845cc1bfa3039df050f2c4a949ace259e`, and
  app SHA-256
  `b3d1c6150de5d8d716b009e31b24fcef4c80c5b12e6b45f55769395fc16fe4f2` at
  710,928 bytes.
- The built `.pio` firmware, full-system package app, app-only package app,
  and new-board candidate app all hash to that same app SHA. The build target is
  `cyd-serial-ota-wanderer-rift`, using `-O2`,
  `VISIONS_SERIAL_OTA_EXPERIMENT`, `VISIONS_WANDERER`, and
  `VISIONS_RIFT_SIDE_CHASMS`.
- The candidate manifest contains exactly one app image, the ordinary
  app-only protocol entry at logical `0x10000`. The physical receiver must
  supply inactive App1 `0x190000` and its `0x180000` capacity. No bootloader,
  partition table, OTA seed or filesystem image is included for writing.
- The package's `source-inputs.zip` has 129 distinct entries. I independently
  checked that its entry names equal the receipt inventory and that each
  archived byte sequence and hash equals both the receipt and the corresponding
  current file in the isolated source checkout. Archive SHA-256 is
  `33862bff396196d74326652381486c1c602581feafc036be3989f6498b4cc81c`.
- Candidate-002 retains the original old-board manifest and README beside the
  candidate, and its current README names the new MAC and candidate-002 helper.
  The old MAC in the historical files is explicitly marked historical. The
  current README has a small spacing typo (`manifest's0x10000`); it does not
  change the package or operator path.

## OTA and application health path

- The dual-OTA build profile inherits the existing experimental OTA partition
  layout. `main.cpp` defines the strong C-linkage `verifyRollbackLater()` hook
  and has a compile-time error unless
  `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` is enabled. This is source/build
  evidence; the full-system manifest itself is metadata, and it explicitly
  says installed bootloader readback has not been verified. This app-only
  candidate writes no bootloader or partition image.
- The receiver's END path verifies image size, SHA and source marker. It
  consumes/moves the END frame out of the RX buffer before returning `Verified`,
  so a following COMMIT cannot be confused with the previous frame. ACK payload
  is five bytes: sequence plus status. COMMIT only selects the verified app
  slot.
- The app leaves rollback pending through initialization and the first
  successful `pipeline.present()`. Only then does the health gate check
  application readiness, touch, scene allocation, arena and display buffers,
  drain telemetry, mark the image valid, and emit `ota_self_test pass=true`.
  Failures reject/roll back before PASS.
- The candidate install helper uses the isolated WANDERER checkout's
  `qualify.py` and uploader. Its preflight requires source244 VALID in App0,
  then guards the live receiver HELLO for the target MAC, source/tree, board,
  App1 offset and capacity before START. It retains the UART session through
  the first-frame health event and post-boot VALID check. The recorded
  `install-candidate-002/receipt.json` is PASS, DTR/RTS false, App1 `0x190000`,
  image state `2`, and first-frame self-test true.
- `restore_source244.py` is the separate app-only return path. Its plan-only
  check passes; it requires the candidate receipt and current WANDERER App1
  status, then guards HELLO for WANDERER source/tree and inactive App0 `0x10000`
  before transfer. Its retained qualification helper checks source244 identity
  and VALID after first frame. Root plans to run it after the route smoke; no
  physical return is claimed here.

## Offline runner and evidence limits

The route adapter is in [`smoke-capture-001/`](smoke-capture-001/).
Its offline plan validates the candidate package, retained install receipt,
full source ZIP and a real six-event new-board WANDERER status burst extracted
from the install UART record. Nine synthetic rejection checks pass. The
adapter sends raw unprefixed `fx`/`steer` commands, drains the pre-parser FX
status burst without relying on its inherited request ID, then sends a fresh
correlated `status` before checking scene identity. It checks full MAC/source/
tree/App1-VALID/hardware state, blocks host TX during every no-TX interval, and
replays the raw UART TX list after close.

`wander_perf` reports completion interval count, sum and maximum. The runner
calculates only average software completion cadence. Because the firmware
counters are bracketed by status-service calls, the result includes the
boundary service behavior; it is not a fixed-N benchmark or a per-frame
percentile distribution. Any `wander_transfer` is retained and ends
scene-specific cadence attribution. External touch/electrical input cannot be
excluded by the host; the root operator must keep the panel untouched. The
`wander_pose` event lacks its own request ID in this firmware revision, so its
association is limited to position in the single-owner sequential status
burst. The runner generates no native endpoint hash and makes no LCD or
optical claim.

The adapter leaves the candidate in the last selected volatile scene. It does
not retry, reboot, flash, or automatically restore the source244 app.
