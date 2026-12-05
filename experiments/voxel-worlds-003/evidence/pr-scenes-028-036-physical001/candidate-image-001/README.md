# candidate-image-001 — HOLD first-migration candidate

This package is build evidence for a one-time resident-serial-updater migration.
It has **not** been installed or physically qualified. Do not use the resident
serial uploader with this package; it contains a full-system image.

## Identity

- Status: `HOLD_BUILD_EVIDENCE_ONLY`
- Mission MAC: `b8:bb:11:82:b2:24`
- Qualification fault image: `False`
- Build environment/optimization: `cyd-serial-ota-pr-scenes-028-036` / `O3`
- Source commit: `7d9446cfb691287efe4ccadb7727d6bf0a9dd15c` (`clean`)
- Source tree SHA-256: `718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410`
- App SHA-256: `0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4`
- App fits 1.5 MiB OTA slot: 972032 / 1572864 bytes
- Physical migration/rollback qualification: **not performed**
- Installed bootloader readback: **not verified**

## Images

| File | Offset | Bytes | SHA-256 |
|---|---:|---:|---|
| `firmware/bootloader.bin` | `0x1000` | 17,536 | `3d234a7471f67b013686dabd4dee7c1fa915c9928463616a94bc9297acf1abf8` |
| `firmware/partitions.bin` | `0x8000` | 3,072 | `ab7a19ebb0ea19e684687802f2d8f199225a270c6b7dd72d73e8a8876f382e73` |
| `firmware/boot_app0.bin` | `0xe000` | 8,192 | `f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0` |
| `firmware/firmware.bin` | `0x10000` | 972,032 | `0e0c5e7d3d7263d8d329994496f3971fbfe13d6c3ccb7a8b5b1c5d111390fde4` |

Partition CSV SHA-256: `79b5ddf11d975662d8a7a3ceb4297bcd7d3afeca04caed09cce293d781929f73`. The guarded
installer checks that CSV, the binary entries and its embedded MD5 agree, and
that NVS, OTA data and SPIFFS retain the declared 4 MiB layout.

The companion one-image package at `ota-app-only/` uses its own app-only
manifest and carries the exact same source-tree SHA-256 and app SHA-256. The
resident uploader rejects this full-system manifest and accepts only the
companion package.

## Reviewed command shape (do not run until separately authorized)

This is the ordinary migration image, still on HOLD pending physical review.

```powershell
python tools/evaluate.py flash-full `
  --port COM28 --expected-mac b8:bb:11:82:b2:24 `
  --board ESP32-2432S028R `
  --package experiments/voxel-worlds-003/serial-ota-prototype/candidate-image-001 `
  --backup C:/Users/_/Documents/CYD-private/mission-cyd-before-serial-ota `
  --allow-system-images --allow-hold-dirty --execute-hold-migration
```

Before opening the port, this command checks the exact package files, offsets,
app marker and matching current source commit/tree. On the board it checks the
MAC and 4 MiB flash, reads a full 4 MiB backup and hashes it, then stops for a
typed confirmation line that includes the MAC, full app SHA-256, backup
SHA-256 and resolved backup path. No flash write happens without that exact
confirmation; the board MAC is read again after confirmation and immediately
before the write. It stages hash-checked image copies under the external
session folder and rehashes them immediately before flashing. Backup paths
inside the repository are rejected after symlink resolution. This command is
documented for review only and has not been run.

The source is dirty, so the package is accepted only by the explicit full
migration flags and only while this worktree's source fingerprint still
matches. This does not establish rollback qualification. Keep the full flash
backup private; it may contain prior firmware or user data.
