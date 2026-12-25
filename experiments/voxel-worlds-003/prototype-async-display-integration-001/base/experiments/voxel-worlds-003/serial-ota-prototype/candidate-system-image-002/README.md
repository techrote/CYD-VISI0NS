> **HISTORICAL / DO NOT INSTALL.** This checkpoint predates the physically qualified deferred-confirmation fix. Use candidate-system-image-006 (normal) or the explicitly gated candidate-rollback-reject-003 (negative test). See QUALIFICATION.md in the parent directory.

# Candidate system image 002 — HOLD

**Superseded; do not use for installation.** Candidate 002 predates the
installer-compatible `firmware/` path and the full-migration typed-confirmation
gate. Candidate 003 is the reviewed package format; this directory is retained
only as historical build evidence.

This is the reproducible **protocol v2** OTA/migration build from
`pio run -e cyd-serial-ota-experimental`. It has not been installed or tested
on hardware. No COM port was opened. It was built from a dirty shared tree, so
the package is development-only and the normal uploader rejects it unless
both `--allow-dirty` and `--commit` are supplied.

The partition migration overwrites the current app at `0x10000`, replaces the
single 3 MiB slot with two 1.5 MiB OTA slots, and seeds `otadata`. **Do not
flash this package as an app-only update.** A pre-migration 4 MiB backup and
separate owner authorization are required. The board's installed bootloader
has not been read back; rollback support is confirmed only for these build
inputs.

## Exact package files

| Image | Address | Bytes | SHA-256 |
|---|---:|---:|---|
| `bootloader/bootloader.bin` | `0x1000` | 17,536 | `3d234a7471f67b013686dabd4dee7c1fa915c9928463616a94bc9297acf1abf8` |
| `partition-table/partitions.bin` | `0x8000` | 3,072 | `ab7a19ebb0ea19e684687802f2d8f199225a270c6b7dd72d73e8a8876f382e73` |
| `ota-seed/boot_app0.bin` | `0xe000` | 8,192 | `f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0` |
| `firmware/firmware.bin` | `0x10000` | 562,672 | `b79218dd4e199281402598f8748445787a336b1e5fb97c72cced7b5fdbca63e4` |

The dual-slot CSV is 208 bytes, SHA-256
`79b5ddf11d975662d8a7a3ceb4297bcd7d3afeca04caed09cce293d781929f73`.
The machine-readable [`manifest.json`](manifest.json) records every file,
offset, source commit and build tool version.

## Source identity and build evidence

- Git commit: `1671aa12eabf3c48362a38bd02579a01575ad5e7`
- Dirty source input fingerprint: `3ff0afc2449ce45ec400cb84943ae5a6924a285fdec615d6b1275598562caab8`
- Embedded app marker: `VISIONS_BUILD:1671aa12eabf:dirty:3ff0afc2449ce45ec400cb84943ae5a6924a285fdec615d6b1275598562caab8`
- Target build: 42,228 bytes RAM, 562,313 bytes reported app code in a
  1,572,864-byte slot; produced app image 562,672 bytes.
- The package sdkconfig has `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=1` (SHA-256
  `0c59411564977afd6dd8f0175d018309608c95c0d1a3ad34d02bd93ab67bde3d`).
- Pinned prebuilt `bootloader_dio_40m.elf` SHA-256:
  `a22955bf4c3bed6e0ad99e6832694e999cf1e744bfdf969140ba7825cc77a5a3`.
  Running the pinned PlatformIO `esptool.py --chip esp32 elf2image
  --flash_mode dio --flash_freq 40m --flash_size 4MB` conversion produced a
  byte-identical `bootloader.bin`. Its ELF has OTA rollback-selection symbols.
- Mission board bootloader readback: **not performed**.
- Physical serial transfer, first-frame health check, and rollback: **not
  qualified**.

The source fingerprint includes the firmware source directories, build and
partition settings, the OTA host protocol/uploader/tests and loader research
note. It excludes generated `.pio`, `out`, `build*`, `__pycache__`, and candidate
package outputs. `test_source_tree_fingerprint.py` verifies output creation
does not change it. The packager also recomputes the fingerprint after copying
all files and fails if it changed.

## After a separately authorized migration

Once a reviewed v2 loader is installed on the mission CYD and running, the
dirty development image in this package would require all of these gates:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package experiments/voxel-worlds-003/serial-ota-prototype/candidate-system-image-002 `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 --allow-dirty --commit
```

The uploader rechecks this checkout's source-tree fingerprint, the embedded
marker, exact app SHA and slot size, expected MAC, then requests typed
`COMMIT`. This command was **not run**. Until owner authorization, full-flash
backup/readback, migration and physical rollback qualification are complete,
keep the package on HOLD. See the [research note](../../../research/serial-ota-loader.md)
for backup and restoration steps.
