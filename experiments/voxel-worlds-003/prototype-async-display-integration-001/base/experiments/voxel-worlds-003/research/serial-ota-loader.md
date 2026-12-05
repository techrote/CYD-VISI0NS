# Resident serial updater — candidate 003 migration path

## Status

The repository now contains a compile-gated ESP32 receiver, the `upload 1`
console hook, a checked Python uploader, an offline receiver oracle, a dual-slot
partition candidate, and a target-buildable migration image. This is a **review
candidate only**. It has not been installed on COM28 or qualified on a physical
CYD. The currently installed bootloader and partition table have not been read
back for this work.

The ordinary `cyd` PlatformIO environment still uses the original
[`partitions.csv`](../../../partitions.csv) and contains no serial OTA command.
Only the explicit `cyd-serial-ota-experimental` environment opts into the
candidate partition table and receiver. No default build or hardware has been
changed.

## What the resident path does

On the candidate firmware, a host sends the existing serial console command
`upload 1`. The firmware checks that the application is ready and no benchmark
is running, drains text telemetry, pauses scene rendering, and starts the
binary receiver. Its `HELLO` includes the mission MAC, board ID, running source
identity, inactive-slot offset and capacity, and a new session ID.

The Python uploader validates the package against the current source tree
before opening serial, sets DTR and RTS low before opening the port, sends
`upload 1`, then checks the MAC, board, slot capacity and running identity
before transferring any image bytes. It sends ordered 1,024-byte chunks with a
sequence number, offset, frame CRC-32 and ACK. The receiver writes only the
inactive OTA partition and checks the target MAC, declared length, contiguous
offsets, sequence, session, SHA-256, embedded source/tree marker and ESP image
structure before it emits the verified ACK.

Wire protocol v2 adds a dirty/clean build-state byte and a full source-tree
SHA-256 to `START`; `HELLO` reports the running app's source-tree fingerprint.
The app marker has the form
`VISIONS_BUILD:<commit12>:<clean|dirty>:<tree-sha256>`. The host checks the
marker against the manifest and recomputes the current checkout fingerprint
before opening the port. A stale package is rejected if firmware inputs
changed after it was built.

The old app remains selected after `END`. By default, the uploader sends
`ABORT` after verification (`stage-only`) so the previous app remains selected.
With explicit `--commit`, it asks the operator to type `COMMIT`. The receiver
holds its `Verified` state for up to 120 seconds for that human decision; the
10-second inactivity limit still applies to transfer/start states. If the
window expires, the session fails and the old app remains selected. There is
no automatic retransmission: a malformed frame, missing ACK, disconnect or
timeout requires a new complete upload attempt.

Dirty builds remain rejected by default. For trusted local iteration only,
`--allow-dirty --commit` opts into a dirty package. It still checks the
manifest's exact app size/hash, the full embedded tree marker, current
checkout fingerprint and expected mission MAC, then requires the typed
`COMMIT` prompt. `--allow-dirty` alone is rejected before the serial port is
opened. This path is not release signing or sender authentication.

On accepted `COMMIT`, the receiver calls `esp_ota_set_boot_partition()` and
returns a binary ACK. The main loop executes `Serial.flush()` and a short delay
before software restart, giving the ACK time to leave the UART. If any session
fails before selection, the receiver aborts the open OTA handle and resumes
the previous scene state without changing boot selection.

## First-boot check and rollback

The candidate build has a compile-time error if
`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` is not enabled. It checks for a new
app's `ESP_OTA_IMG_PENDING_VERIFY` state at startup. After the first successful
`pipeline.present()` call, it requires a ready scene, allocated scene arena and
both internal DMA strips, initialized touch, and a drained serial status
queue. Only then does it call `esp_ota_mark_app_valid_cancel_rollback()`.
Initialization/display/serial failure while pending calls
`esp_ota_mark_app_invalid_rollback_and_reboot()`; if the new app resets or
fails before confirmation, the rollback-enabled bootloader is expected to
reject it on the next boot and select the previous valid OTA app.

That behavior applies to **later serial OTA upgrades**, after both slots and
the rollback-enabled candidate bootloader are installed. The one-time
partition migration is different: it replaces the old single-slot layout and
installs the candidate app as the initial selected app. It has no preserved
old app slot to roll back to, so recovery from a failed migration requires a
known-good full-flash backup and ROM downloader access. The new board's actual
bootloader has not been read back, and this candidate has not undergone a
fault-injected rollback test. Automatic rollback is therefore a build-level
finding, not a physical qualification claim.

## Partition plan

The current 4 MiB table has only one 3 MiB `ota_0` application partition at
`0x10000`; it cannot provide a separate inactive app slot. The candidate CSV
is [`partitions-dual-ota.csv`](../serial-ota-prototype/partitions-dual-ota.csv):

| Name | Type/subtype | Offset | Size | Candidate effect |
|---|---|---:|---:|---|
| `nvs` | data/nvs | `0x9000` | `0x5000` | preserved |
| `otadata` | data/ota | `0xe000` | `0x2000` | preserved range; migration image seeds selection |
| `app0` | app/ota_0 | `0x10000` | `0x180000` | replaces current application during migration |
| `app1` | app/ota_1 | `0x190000` | `0x180000` | new inactive slot |
| `spiffs` | data/spiffs | `0x310000` | `0x0f0000` | exactly preserves current range through `0x400000` |

`gen_esp32part.py --flash-size 4MB` accepts the candidate. Both app slots are
1,572,864 bytes and do not overlap. The generated partition table binary is
3,072 bytes with SHA-256
`AB7A19EBB0EA19E684687802F2D8F199225A270C6B7DD72D73E8A8876F382E73`.

## Build and rollback provenance

The PlatformIO package is pinned in `platformio.ini` to Arduino-ESP32
`4.20017.260907+sha.dcc1105b`, IDF `v4.4.7`, and Xtensa GCC
`8.4.0+2021r2-patch5`. The selected package sdkconfig is
`C:/Users/_/.platformio/packages/framework-arduinoespressif32/tools/sdk/esp32/dio_qspi/include/sdkconfig.h`
(SHA-256
`0C59411564977AFD6DD8F0175D018309608C95C0D1A3AD34D02BD93AB67BDE3D`); it
defines `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE 1`. The pinned
`bootloader_dio_40m.elf` is SHA-256
`A22955BF4C3BED6E0AD99E6832694E999CF1E744BFDF969140BA7825CC77A5A3`.
The candidate generated `bootloader.bin` is SHA-256
`3D234A7471F67B013686DABD4DEE7C1FA915C9928463616A94BC9297ACF1ABF8`.
Its build includes OTA selection valid/invalid symbols, and the application
ELF includes the rollback confirmation/rejection APIs. The candidate
bootloader binary is produced from the pinned prebuilt ESP32 DIO 40 MHz
bootloader. Re-running the platform's exact image conversion command
(`esptool.py --chip esp32 elf2image --flash_mode dio --flash_freq 40m
--flash_size 4MB`) produced a byte-identical 17,536-byte binary with the same
SHA-256. `xtensa-esp32-elf-nm` lists
`bootloader_common_ota_select_valid`,
`bootloader_common_ota_select_invalid`, and
`bootloader_common_ota_select_crc` in that prebuilt ELF. The currently
installed hardware bootloader is still unverified.

## Reproduction and evidence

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

Observed in this workspace on 2026-12-04:

- Protocol tests: 12 passed, including clean/dirty source marker validation,
  incomplete/invalid image rejection, explicit COMMIT gating and the bounded
  verified-state timeout model, plus a target integration guard that checks
  the full 40-character Git commit reaches `begin()`/HELLO.
- Uploader tests: 13 passed with an in-memory serial endpoint. They check
  manifest/hash/source-tree/MAC validation, stale-package rejection,
  stage-only default, dirty-package opt-in plus mandatory COMMIT, typed
  confirmation and modem-line reset avoidance. They also reject candidate
  003's full-system HOLD manifest and multi-image packages, and confirm the
  nested app-only package carries the same app/source hashes. They open no
  physical port.
- Fingerprint tests: 1 passed. Creating candidate output and `.pio` artifacts
  leaves the input fingerprint unchanged; changing a firmware source changes
  it.
- Guarded installer tests: 18 passed with fake esptool responses only. They
  verify the candidate package layout, typed file schema, dirty-tree and target
  MAC gates, repository-external backup policy, 4 MiB flash/backup requirements,
  no write for stale tree/MAC/oversized app/incomplete backup/bad confirmation,
  backup deletion/mutation and staged-image mutation, exact confirmation
  contents, final post-confirmation MAC check, and CSV↔binary
  partition-entry/MD5 agreement. No serial device is opened.
- Partition layout test: 1 passed. Both candidate app slots are adjacent and
  non-overlapping; NVS, OTA data and SPIFFS ranges match the original CSV.
- Candidate target build and final image hashes are recorded in the
  [`candidate-system-image-003` manifest](../serial-ota-prototype/candidate-system-image-003/manifest.json).
- No COM port, board, physical LCD, actual UART transfer or rollback was
  exercised.

[`candidate-system-image-001`](../serial-ota-prototype/candidate-system-image-001/README.md)
is an early v1 build and is obsolete. Candidate 002 is a v2 image with the
prototype's original artifact paths; it is superseded by candidate 003 and is
not the installer package. Candidate 003 uses the guarded installer layout,
records the mission MAC, pins the dirty source tree, and remains HOLD and
unqualified physically.

## Distinct migration and OTA packages

Candidate 003's root manifest is explicitly `full-system-hold` and contains
the bootloader, partition table, OTA seed and app. `uploader.py` rejects that
package type and any manifest with more than one installation image. The
packager creates `candidate-system-image-003/ota-app-only/` as a separate
package with type `resident-serial-ota-app-only`, a one-entry manifest, and
the same source-tree and application SHA-256 values as the full-system
candidate. Use only this companion package for later resident updates, after
the first migration is separately reviewed and physically qualified:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package experiments/voxel-worlds-003/serial-ota-prototype/candidate-system-image-003/ota-app-only `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 --allow-dirty --commit
```

The uploader defaults to stage-only and requires the final typed `COMMIT`
because this development image is dirty. Never pass the parent full-system
directory to the resident uploader.

## One-time migration gate and recovery

Do not migrate a board until all of these steps are separately reviewed and
authorized:

1. Identify the mission CYD and read back its exact 4 MiB flash while the
   original app is still intact. Save the MAC, image size and SHA-256 outside
   the candidate directory; verify the file is exactly `0x400000` bytes.
2. Confirm the candidate's current source commit/tree fingerprint and every
   image/CSV/binary-table hash before connecting. The guarded installer
   independently checks the dirty HOLD marker, the `app0` capacity
   (`0x180000` bytes), exact installation offsets, dual-OTA CSV entries and
   partition-binary MD5/entry identity.
3. Use the reviewed `tools/evaluate.py flash-full` command shown in the
   [candidate 003 README](../serial-ota-prototype/candidate-system-image-003/README.md).
   It requires `--allow-system-images`, `--allow-hold-dirty` and
   `--execute-hold-migration`, verifies the expected mission MAC and 4 MiB
   flash, reads/hashes the complete 4 MiB backup, then displays a typed token
   containing MAC, full app SHA-256, backup SHA-256 and resolved backup path.
   It stages private, hash-checked copies of the four flash images and
   rehashes them immediately before writing. It reads the board MAC again
   after confirmation. There is no write unless the exact line is typed, the
   backup and staged images still hash correctly, and this final MAC matches.
   The command has not been run, and the board has not been touched in this
   task.
4. If any migration or first startup fails, restore the exact pre-migration
   full-flash image at offset `0x000000` through the ROM loader, then read back
   and verify its SHA-256. No original full-flash backup is included here.
5. After installation, read back the bootloader/partition table and qualify a
   successful serial update, a deliberately interrupted upload, first-boot
   self-test rejection and rollback to the prior slot before relying on this
   updater.

The following are recovery commands for a separately authorized migration;
they have not been run. Replace the backup path with a protected location and
record the MAC/hash with the operator's migration record. Keep the backup in a
user-private directory outside the repository. The installer resolves
symlinks and rejects backup destinations inside the worktree; the backup may
contain data from prior firmware:

```powershell
python C:/Users/_/.platformio/packages/tool-esptoolpy/esptool.py --chip esp32 --port COM28 read_mac
python C:/Users/_/.platformio/packages/tool-esptoolpy/esptool.py --chip esp32 --port COM28 read_flash 0x000000 0x400000 C:/Users/_/Documents/CYD-private/mission-cyd-before-ota.bin
Get-Item C:/Users/_/Documents/CYD-private/mission-cyd-before-ota.bin | Select-Object Length
Get-FileHash C:/Users/_/Documents/CYD-private/mission-cyd-before-ota.bin -Algorithm SHA256

# Recovery only after confirming mission MAC and backup hash; this restores the
# exact complete pre-migration flash image, not just the application:
python C:/Users/_/.platformio/packages/tool-esptoolpy/esptool.py --chip esp32 --port COM28 --flash_mode dio --flash_freq 40m --flash_size 4MB write_flash --verify 0x000000 C:/Users/_/Documents/CYD-private/mission-cyd-before-ota.bin
python C:/Users/_/.platformio/packages/tool-esptoolpy/esptool.py --chip esp32 --port COM28 read_flash 0x000000 0x400000 C:/Users/_/Documents/CYD-private/mission-cyd-restored-readback.bin
Get-FileHash C:/Users/_/Documents/CYD-private/mission-cyd-restored-readback.bin -Algorithm SHA256
```

The protocol has no signature or authentication. SHA-256 protects transfer
consistency, not sender identity. Use only on the trusted USB-UART connection;
do not expose it to an untrusted interface.
