"""Package a just-built serial OTA candidate with its exact input fingerprint."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import shlex
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools"))
from source_tree_fingerprint import source_tree_dirty, source_tree_sha256

BOARD = "ESP32-2432S028R"
SLOT_BYTES = 0x180000
BUILD_FILES = {
    "firmware/bootloader.bin": ("bootloader.bin", 0x1000),
    "firmware/partitions.bin": ("partitions.bin", 0x8000),
    "firmware/boot_app0.bin": ("boot_app0.bin", 0xE000),
    "firmware/firmware.bin": ("firmware.bin", 0x10000),
}


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def configured_build_metadata(environment: str) -> dict:
    """Resolve inherited PlatformIO flags from the fingerprinted configuration.

    The image marker below binds this configuration to the package. Store the
    resolved source flags as evidence; they are not a compiler disassembly.
    """
    from platformio.project.config import ProjectConfig

    config = ProjectConfig.get_instance(str(ROOT / "platformio.ini"))
    flags = config.get("env:" + environment, "build_flags")
    source_flags = config.get("env:" + environment, "build_src_flags", default=[])
    def optimization(values):
        tokens = [token for item in values for token in shlex.split(item)]
        opts = [token for token in tokens
                if token in ("-O0", "-O1", "-O2", "-O3", "-Os", "-Og", "-Ofast", "-Oz")]
        if not opts:
            raise ValueError("environment has no explicit optimization flag")
        return opts[-1][1:]
    return {"environment": environment,
            "optimization": optimization(flags + source_flags),
            "dependency_optimization": optimization(flags),
            "resolved_build_flags": flags,
            "resolved_build_src_flags": source_flags}


def package(build_dir: Path, output_dir: Path) -> dict:
    build_dir = build_dir.resolve()
    output_dir = output_dir.resolve()
    if output_dir.exists():
        raise FileExistsError(f"refusing to overwrite existing package: {output_dir}")
    build_environment = build_dir.name
    build_metadata = configured_build_metadata(build_environment)
    qualification_fault = build_environment.endswith("-reject")
    tree = source_tree_sha256(ROOT)
    dirty = source_tree_dirty(ROOT)
    commit = subprocess.check_output(
        ["git", "-C", str(ROOT), "rev-parse", "HEAD"], text=True
    ).strip().lower()
    short = commit[:12]
    source_state = "dirty" if dirty else "clean"
    marker = f"VISIONS_BUILD:{short}:{source_state}:{tree}".encode("ascii")
    image_path = build_dir / "firmware.bin"
    image = image_path.read_bytes()
    if len(image) < 4 or image[0] != 0xE9:
        raise ValueError("candidate app does not have ESP image magic")
    if len(image) > SLOT_BYTES:
        raise ValueError(f"candidate app {len(image)} exceeds OTA slot {SLOT_BYTES}")
    if marker not in image:
        raise ValueError("app build marker does not match the current commit/state/tree fingerprint")

    output_dir.mkdir(parents=True)
    files: dict[str, dict] = {}
    installation_images = []
    for relative, (source_name, offset) in BUILD_FILES.items():
        source = build_dir / source_name
        destination = output_dir / relative
        if not source.is_file():
            raise FileNotFoundError(source)
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, destination)
        record = {"bytes": destination.stat().st_size, "sha256": sha256_file(destination)}
        files[relative] = record
        installation_images.append({"offset": offset, "file": relative})

    partition_csv = ROOT / "experiments/voxel-worlds-003/serial-ota-prototype/partitions-dual-ota.csv"
    csv_destination = output_dir / "partitions-dual-ota.csv"
    shutil.copyfile(partition_csv, csv_destination)
    files["partitions-dual-ota.csv"] = {
        "bytes": csv_destination.stat().st_size,
        "sha256": sha256_file(csv_destination),
    }

    # Package artifacts are deliberately outside the source fingerprint
    # allowlist, so creating a new output directory must not change its value.
    if source_tree_sha256(ROOT) != tree or source_tree_dirty(ROOT) != dirty:
        raise RuntimeError("source fingerprint changed while packaging candidate")

    manifest = {
        "schema": 1,
        "package_type": "full-system-hold",
        "status": "HOLD_BUILD_EVIDENCE_ONLY",
        "qualification_fault": qualification_fault,
        "source_commit": commit,
        "source_dirty": dirty,
        "source_tree_sha256": tree,
        "target_mac": "b8:bb:11:82:b2:24",
        "hardware": {"board": BOARD, "chip": "ESP32", "flash_bytes": 0x400000,
                     "requires_psram": False},
        "build": {
            **build_metadata,
            "platform": "espressif32 7.1.3",
            "framework": "Arduino-ESP32 4.20017.260907+sha.dcc1105b",
            "idf": "v4.4.7",
            "toolchain": "xtensa-esp32 8.4.0+2021r2-patch5",
            "rollback_enabled_in_package_sdkconfig": True,
            "installed_bootloader_readback_verified": False,
            "physical_qualification": False,
        },
        "partition_table": {
            "csv": "partitions-dual-ota.csv",
            "binary": "firmware/partitions.bin",
            "flash_bytes": 0x400000,
            "ota_slot_bytes": SLOT_BYTES,
        },
        "installation_images": installation_images,
        "files": files,
    }
    (output_dir / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    ota_dir = output_dir / "ota-app-only"
    ota_firmware = ota_dir / "firmware" / "firmware.bin"
    ota_firmware.parent.mkdir(parents=True)
    shutil.copyfile(output_dir / "firmware/firmware.bin", ota_firmware)
    ota_manifest = {
        "schema": 1,
        "package_type": "resident-serial-ota-app-only",
        "status": "HOLD_BUILD_EVIDENCE_ONLY",
        "source_commit": commit,
        "source_dirty": dirty,
        "source_tree_sha256": tree,
        "target_mac": manifest["target_mac"],
        "qualification_fault": qualification_fault,
        "hardware": manifest["hardware"],
        "build": manifest["build"],
        "ota_slot_bytes": SLOT_BYTES,
        "installation_images": [{"offset": 0x10000, "file": "firmware/firmware.bin"}],
        "files": {"firmware/firmware.bin": files["firmware/firmware.bin"]},
    }
    (ota_dir / "manifest.json").write_text(json.dumps(ota_manifest, indent=2) + "\n", encoding="utf-8")
    ota_readme = f"""# Resident serial OTA app-only package — HOLD

This package contains exactly one application image for the already-installed
resident OTA receiver. It is not a first-migration system image. The full
system image is the parent `{output_dir.name}` directory and is
intentionally rejected by the serial uploader.

- Package type: `{ota_manifest['package_type']}`
- Qualification fault image: `{qualification_fault}`
- Source commit: `{commit}` (`{source_state}`)
- Source tree SHA-256: `{tree}`
- App SHA-256: `{files['firmware/firmware.bin']['sha256']}`
- App bytes: {len(image)} of {SLOT_BYTES}
- Application/dependency optimization: `{build_metadata['optimization']}` / `{build_metadata['dependency_optimization']}`
- Installation entries: exactly one app image at `0x10000`

After the separately reviewed full migration is physically qualified, the
explicit dirty development upload command is:

```powershell
python experiments/voxel-worlds-003/serial-ota-prototype/uploader.py `
  --package "{ota_dir.as_posix()}" `
  --port COM28 --expected-mac {manifest['target_mac']}{(" --allow-dirty" if dirty else "")}{(" --allow-qualification-fault" if qualification_fault else "")} --commit
```

The uploader checks this app-only manifest and current source fingerprint,
stages the inactive slot by default, and asks for typed `COMMIT` only after
image verification. This command has not been run. The source state is
`{source_state}` and this newly generated package awaits physical qualification.
"""
    (ota_dir / "README.md").write_text(ota_readme, encoding="utf-8")
    image_rows = []
    for item in installation_images:
        record = files[item["file"]]
        image_rows.append(
            f"| `{item['file']}` | `0x{item['offset']:x}` | {record['bytes']:,} | `{record['sha256']}` |"
        )
    readme = f"""# {output_dir.name} — HOLD first-migration candidate

This package is build evidence for a one-time resident-serial-updater migration.
It has **not** been installed or physically qualified. Do not use the resident
serial uploader with this package; it contains a full-system image.

## Identity

- Status: `{manifest['status']}`
- Mission MAC: `{manifest['target_mac']}`
- Qualification fault image: `{qualification_fault}`
- Build environment/optimization: `{build_environment}` / `{build_metadata['optimization']}`
- Source commit: `{commit}` (`{source_state}`)
- Source tree SHA-256: `{tree}`
- App SHA-256: `{files['firmware/firmware.bin']['sha256']}`
- App fits 1.5 MiB OTA slot: {len(image)} / {SLOT_BYTES} bytes
- Physical migration/rollback qualification: **not performed**
- Installed bootloader readback: **not verified**

## Images

| File | Offset | Bytes | SHA-256 |
|---|---:|---:|---|
{chr(10).join(image_rows)}

Partition CSV SHA-256: `{files['partitions-dual-ota.csv']['sha256']}`. The guarded
installer checks that CSV, the binary entries and its embedded MD5 agree, and
that NVS, OTA data and SPIFFS retain the declared 4 MiB layout.

The companion one-image package at `ota-app-only/` uses its own app-only
manifest and carries the exact same source-tree SHA-256 and app SHA-256. The
resident uploader rejects this full-system manifest and accepts only the
companion package.

## Reviewed command shape (do not run until separately authorized)

{("This is the rollback-reject negative-test image. Do not use it for first migration; the guarded flash-full installer rejects qualification-fault images. Use only its nested app-only package with --allow-qualification-fault during the separately controlled rollback test." if qualification_fault else "This is the ordinary migration image, still on HOLD pending physical review.")}

```powershell
python tools/evaluate.py flash-full `
  --port COM28 --expected-mac {manifest['target_mac']} `
  --board ESP32-2432S028R `
  --package experiments/voxel-worlds-003/serial-ota-prototype/{output_dir.name} `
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
"""
    (output_dir / "README.md").write_text(readme, encoding="utf-8")
    return manifest


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path,
                        default=ROOT / ".pio/build/cyd-serial-ota-experimental")
    parser.add_argument("--output", type=Path, required=True,
                        help="new output folder; existing folders are never overwritten")
    args = parser.parse_args()
    try:
        result = package(args.build_dir, args.output)
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 2
    print(f"Package: {args.output}")
    print(f"Source: {result['source_commit']} dirty={result['source_dirty']}")
    print(f"Tree: {result['source_tree_sha256']}")
    print(f"App SHA-256: {result['files']['firmware/firmware.bin']['sha256']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
