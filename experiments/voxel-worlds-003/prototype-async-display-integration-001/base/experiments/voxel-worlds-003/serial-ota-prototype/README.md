# CYD resident serial OTA prototype

This directory contains the host protocol, resident receiver integration, and
staged dual-slot migration artifacts for a no-BOOT/RESET firmware iteration
path. The default PlatformIO target remains unchanged. The explicit
`cyd-serial-ota-experimental` build pairs the receiver with the dual-slot table;
it has **not** been installed or physically qualified.

## Build, package and verify

From the repository root:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/test_protocol.py
python experiments/voxel-worlds-003/serial-ota-prototype/test_uploader.py
python experiments/voxel-worlds-003/serial-ota-prototype/test_partition_layout.py
python tools/test_source_tree_fingerprint.py
python -m unittest tests.tools.test_installation -v
pio run -e cyd-serial-ota-experimental
python experiments/voxel-worlds-003/serial-ota-prototype/package_candidate.py `
  --output experiments/voxel-worlds-003/serial-ota-prototype/candidate-system-image-003
```

The packager refuses existing output folders and checks that the built app
contains the current Git commit, clean/dirty state, and a SHA-256 fingerprint
of the firmware source inputs. It copies the exact app, bootloader, partition
table and OTA selection seed, and writes a manifest with every file hash. The
fingerprint includes `src/`, `include/`, `tools/`, PlatformIO and partition
configuration, plus the loader source/protocol/tests and loader research doc.
It excludes `.git`, `.pio`, generated `out`, `build*`, `__pycache__` and
candidate evidence directories, so writing the package does not recursively
change the fingerprint. The fingerprint test exercises this boundary.

The package can be used by the resident serial uploader only after its image
and app package are reviewed. Candidate 003 is a full-system HOLD migration
bundle, not a resident OTA package. Its file paths match `tools/evaluate.py`
`flash-full`; that command remains gated by the pinned mission MAC, current
source fingerprint, 4 MiB backup/hash and an exact typed confirmation shown
after the backup is complete; it rechecks the board MAC after confirmation
and immediately before writing. `uploader.py` rejects this full-system
manifest. The packager creates a separate `ota-app-only/` companion with its
own manifest, exactly one app image, and the same source/app hashes. The
reviewed full-migration command shape is in
[`candidate-system-image-003/README.md`](candidate-system-image-003/README.md)
and [`the research note`](../research/serial-ota-loader.md). Do not run it
until a separate physical migration review is complete.

## Host uploader

With the experimental receiver already installed and running, use a clean
package like this:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package experiments/voxel-worlds-003/serial-ota-prototype/candidate-system-image-003/ota-app-only `
  --port COM28 --expected-mac b8:bb:11:82:b2:24
```

The default action verifies and stages the image, then sends `ABORT`, leaving
the old app selected. To activate a clean candidate, add `--commit`; the tool
prints the exact mission MAC, full app SHA-256 and source-tree SHA-256, then
requires the operator to type `COMMIT` after receiving the final verification
ACK.

Uncommitted shader/source iteration has a separate developer-only override:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package experiments/voxel-worlds-003/serial-ota-prototype/candidate-system-image-003/ota-app-only `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 --allow-dirty --commit
```

Dirty packages are rejected by default. `--allow-dirty` requires a matching
embedded source-tree marker, exact manifest app size/SHA, the expected mission
MAC, explicit `--commit`, and the same typed `COMMIT` confirmation. The source
tree fingerprint is printed and recorded in each package receipt. `--allow-dirty`
does not turn a dirty package into a release-quality image; it is intended only
for a trusted physical UART development session. The protocol has no image
signature, so keep the USB-UART path private.

The uploader accepts only package type `resident-serial-ota-app-only`, with
one `firmware/firmware.bin` entry at `0x10000` and one matching file record. It
rejects candidate-system-image-003 itself because that manifest contains the
bootloader, partition table and OTA seed as well as the app. The full-system
bundle is only for the separately reviewed first migration; after that, use
the companion `ota-app-only/` package for serial iteration.

The receiver permits 10 seconds of inactivity while starting or transferring,
and 120 seconds after image verification for the human COMMIT decision. There
is no chunk retry mechanism: any timeout or framing error abandons the
inactive-slot session, and the uploader must restart from `upload 1`. The old
slot remains selected until a validated COMMIT. Firmware flushes the COMMIT
ACK before its software restart.

## Tests and limits

`test_protocol.py` is a host mock; it never touches a port or flash. It checks
frame CRCs, MAC, capacity, source/tree marker, offsets/sequences, image
integrity, abort, commit gating and timeout behavior. `test_uploader.py` uses
an in-memory serial endpoint and verifies both clean and explicit dirty flows,
package hash gates, DTR/RTS reset avoidance and typed-commit behavior. These
tests do not substitute for testing an actual ESP32 OTA partition, bootloader
rollback, physical UART transfer or LCD startup health check.
