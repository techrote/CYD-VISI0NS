"""Create a source-bound, new-board app-only package without opening a port."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import shlex
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "tools"))
from source_tree_fingerprint import source_tree_dirty, source_tree_sha256

OTA_ROOT = ROOT / "experiments/voxel-worlds-003/serial-ota-prototype"
sys.path.insert(0, str(OTA_ROOT))
from uploader import checked_package, normalize_mac

SLOT_BYTES = 0x180000
BOARD = "ESP32-2432S028R"


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def optimization(values) -> str:
    tokens = [token for value in values for token in shlex.split(value)]
    flags = [token for token in tokens if token in ("-O0", "-O1", "-O2", "-O3", "-Os", "-Og", "-Ofast", "-Oz")]
    if not flags:
        raise ValueError("PlatformIO environment has no explicit optimization flag")
    return flags[-1][1:]


def build_metadata(environment: str) -> dict:
    from platformio.project.config import ProjectConfig

    config = ProjectConfig.get_instance(str(ROOT / "platformio.ini"))
    flags = config.get("env:" + environment, "build_flags")
    src_flags = config.get("env:" + environment, "build_src_flags", default=[])
    return {
        "environment": environment,
        "optimization": optimization(flags + src_flags),
        "dependency_optimization": optimization(flags),
        "resolved_build_flags": flags,
        "resolved_build_src_flags": src_flags,
        "platform": "espressif32 7.1.3",
        "framework": "Arduino-ESP32 4.20017.260907+sha.dcc1105b",
        "idf": "v4.4.7",
        "toolchain": "xtensa-esp32 8.4.0+2021r2-patch5",
        "physical_qualification": False,
    }


def package(environment: str, target_mac: str, output: Path) -> dict:
    output = output.resolve()
    allowed_parent = (ROOT / "out/radiance-exact-hotpath-001").resolve()
    if allowed_parent not in output.parents:
        raise ValueError("package output must stay under out/radiance-exact-hotpath-001")
    if output.exists():
        raise FileExistsError(f"refusing to overwrite {output}")

    target_mac = normalize_mac(target_mac)
    build_dir = ROOT / ".pio/build" / environment
    image_source = build_dir / "firmware.bin"
    image = image_source.read_bytes()
    if not image or image[0] != 0xE9:
        raise ValueError("build output is not an ESP application image")
    if len(image) > SLOT_BYTES:
        raise ValueError(f"application {len(image)} B exceeds OTA slot {SLOT_BYTES} B")

    tree = source_tree_sha256(ROOT)
    dirty = source_tree_dirty(ROOT)
    commit = subprocess.check_output(["git", "-C", str(ROOT), "rev-parse", "HEAD"], text=True).strip().lower()
    state = "dirty" if dirty else "clean"
    marker = f"VISIONS_BUILD:{commit[:12]}:{state}:{tree}".encode("ascii")
    if marker not in image:
        raise ValueError("application source/tree marker does not match current firmware inputs")

    app = output / "firmware/firmware.bin"
    app.parent.mkdir(parents=True)
    shutil.copyfile(image_source, app)
    metadata = build_metadata(environment)
    files = {"firmware/firmware.bin": {"bytes": app.stat().st_size, "sha256": digest(app)}}
    manifest = {
        "schema": 1,
        "package_type": "resident-serial-ota-app-only",
        "status": "HOLD_BUILD_EVIDENCE_ONLY",
        "source_commit": commit,
        "source_dirty": dirty,
        "source_tree_sha256": tree,
        "target_mac": target_mac,
        "qualification_fault": False,
        "hardware": {"board": BOARD, "chip": "ESP32", "flash_bytes": 0x400000, "requires_psram": False},
        "build": metadata,
        "ota_slot_bytes": SLOT_BYTES,
        "installation_images": [{"offset": 0x10000, "file": "firmware/firmware.bin"}],
        "files": files,
    }
    (output / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    (output / "README.md").write_text(
        "# App-only build package — HOLD\n\n"
        "This package is bound to the exact source commit/tree, application SHA-256, and new board MAC in `manifest.json`. "
        "It has not been uploaded or physically qualified. Only `firmware/firmware.bin` is included for the already-installed resident updater.\n",
        encoding="utf-8",
    )

    # Offline-only check of the exact manifest/image contract consumed by uploader.py.
    checked, checked_image, checked_commit, checked_tree, checked_dirty = checked_package(
        output, allow_dirty=dirty, current_tree_sha256=tree
    )
    if checked_image != image or checked_commit != commit or checked_tree != tree or checked_dirty != dirty:
        raise RuntimeError("uploader's offline package validator disagrees with package inputs")
    if source_tree_sha256(ROOT) != tree or source_tree_dirty(ROOT) != dirty:
        raise RuntimeError("firmware inputs changed while creating the app-only package")
    return {
        "environment": environment,
        "output": str(output),
        "target_mac": target_mac,
        "source_commit": commit,
        "source_dirty": dirty,
        "source_tree_sha256": tree,
        "app_bytes": len(image),
        "app_sha256": digest(app),
        "optimization": metadata["optimization"],
        "dependency_optimization": metadata["dependency_optimization"],
        "uploader_checked_offline": True,
        "serial_opened": False,
        "physical_qualification": False,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--environment", required=True)
    parser.add_argument("--target-mac", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    print(json.dumps(package(args.environment, args.target_mac, args.output), indent=2))


if __name__ == "__main__":
    main()
