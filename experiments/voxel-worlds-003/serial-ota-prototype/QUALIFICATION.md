# Resident serial updater — current review packet

**8 December2026 operational notice:** the board has changed. Use the
[new-board operator guide](NEW-BOARD-OPERATOR-20261208.md) and
[canonical live state](../../../docs/CURRENT-STATE.md). The historical006/MAC
b8:bb:11:82:b2:24 commands/results below describe the original loader
qualification; they are not the current specimen, selected image or upload
command. Its fault-suite evidence remains authoritative for that checkpoint.

The implementation review and current physical results are in
[serial-loader-review-001](../research/serial-loader-review-001.md). The original
README and older packages record the development checkpoints; this page is the
entry point for the current candidate and qualification evidence.

Current normal image: [candidate 006](candidate-system-image-006/README.md).
Current negative-test image: [fault 003](candidate-rollback-reject-003/README.md).
The latter deliberately rejects itself and must never be used for first install.

The initial ROM migration on COM28 completed with a private full-flash backup,
verified images and matching bootloader/table SHA-256 readbacks. The corrected
first-frame confirmation image has passed all seven physical cases, including
automatic rejection/rollback and a final normal update in the opposite slot.
Both OTA slots now hold the normal image, with the running app selected and
VALID.
The complete current campaign receipt is
[physical-full-003](../evidence/serial-loader-review-001/physical-full-003/receipt.json).
Its `outcome` and individual cases are authoritative; an in-progress campaign
is not a qualification PASS.

## Normal iteration after the resident updater is installed

Build the application with `pio run -e cyd-serial-ota-experimental`, then create
a new package folder. The packager refuses to overwrite existing evidence:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/package_candidate.py --output out/my-cyd-update
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py --package out/my-cyd-update/ota-app-only --port COM28 --expected-mac b8:bb:11:82:b2:24 --allow-dirty --commit
```

The host checks the current source fingerprint, package hashes and board MAC.
After the device verifies the complete image, type `COMMIT` to select it. This
reboots in software. The new image remains pending until the scene allocation,
touch readiness, first displayed frame and serial drain checks pass.

Uncommitted iteration requires the explicit `--allow-dirty --commit` path.
For clean packages, omit `--allow-dirty`. Omitting `--commit` on a clean package
performs complete verification followed by ABORT, preserving boot selection.
The app-only manifest must contain exactly one application image. The full
migration bundle is rejected by the resident uploader.

This updates the compiled **whole application**, allowing new native scenes
and kernel changes without BOOT/RESET. It is not a runtime shader interpreter.
Each OTA slot is 1,572,864 bytes; the current normal app is 563,568 bytes.
Uploads use 115,200 baud and pause scene rendering while receiving. ABORT and
the bounded inactivity timeout restore rendering; COMMIT restarts the app.

## Reproduce physical checks

With COM28 already running the resident image:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/qualify.py --physical --suite full --commit-full --allow-qualification-fault --port COM28 --expected-mac b8:bb:11:82:b2:24 --package experiments/voxel-worlds-003/serial-ota-prototype/candidate-system-image-006/ota-app-only --fault-package experiments/voxel-worlds-003/serial-ota-prototype/candidate-rollback-reject-003/ota-app-only --out-dir out/new-serial-qualification
python experiments/voxel-worlds-003/serial-ota-prototype/analyze_qualification.py out/new-serial-qualification --out out/new-serial-qualification-summary.json
```

The suite covers bad CRC, transfer timeout, complete verification plus ABORT,
normal commit and first-frame confirmation, deliberate rejection and rollback,
then another normal commit in the opposite slot direction. It records raw
timestamped RX/TX and machine receipts. Its serial wrapper retains the same
connection across COMMIT and preserves telemetry coalesced with binary ACKs.

The fault image is compile-gated and additionally requires the host's explicit
qualification-fault override. Normal scene updates must use the normal image.

## Preserved evidence

- `physical-full-001`: deliberately stopped during inactive-slot staging after
  measuring the host ACK read-timeout penalty. No COMMIT occurred in that run.
- `physical-full-002`: caught premature Arduino startup confirmation. The app
  updated successfully, but the required first-frame self-test did not run.
- `physical-full-003`: current corrected confirmation and rollback campaign.
- The complete original 4 MiB dump remains in the private local backup folder,
  outside Git. The public migration receipt records its size/hash/path only.

Power interruption, cable removal during flash erase and restoration of the
private ROM backup have not been exercised by this qualification suite.
