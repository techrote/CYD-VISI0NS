"""Package exact local O2/O3 materials images with the target source snapshot."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import zipfile


ROOT = Path(__file__).resolve().parents[1]


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    out = args.output if args.output.is_absolute() else ROOT / args.output
    out.mkdir(parents=True, exist_ok=True)

    inputs = [ROOT / "platformio.ini", *sorted((ROOT / "src").glob("*")),
              ROOT / "tools/identity.py"]
    source_digest = hashlib.sha256()
    for path in inputs:
        source_digest.update(path.relative_to(ROOT).as_posix().encode() + b"\0" + path.read_bytes())

    try:
        base_commit = subprocess.check_output(
            ["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
        branch = subprocess.check_output(
            ["git", "branch", "--show-current"], cwd=ROOT, text=True).strip()
    except (OSError, subprocess.CalledProcessError):
        base_commit, branch = "unknown", "unknown"

    digest = source_digest.hexdigest()
    source_zip = out / "source-snapshot.zip"
    with zipfile.ZipFile(source_zip, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for path in inputs:
            archive.write(path, path.relative_to(ROOT).as_posix())

    images = []
    for profile in ("o2", "o3"):
        image_path = ROOT / ".pio" / "build" / f"cyd-materials-{profile}" / "firmware.bin"
        image = image_path.read_bytes()
        output_image = out / f"firmware-{profile}.bin"
        output_image.write_bytes(image)
        images.append({"file": output_image.name, "bytes": len(image),
                       "sha256": sha(image), "md5": hashlib.md5(image).hexdigest()})

    manifest = {
        "schema": 1,
        "candidate": out.name,
        "repository": "https://github.com/techrote/CYD-VISI0NS",
        "base_commit": base_commit,
        "branch": branch,
        "build_source_digest": digest,
        "digest_inputs": [path.relative_to(ROOT).as_posix() for path in inputs],
        "board_target": "classic ESP32 CYD, ESP32-D0WD-V3 rev3, no PSRAM, 320x240 ILI9341 SPI2 40MHz; native portrait test viewport 240x320",
        "expected_mission_mac": "b8:bb:11:82:b2:24",
        "optimization": {"O2": "-O2 application", "O3": "-O3 project sources; framework/library release flags inherited"},
        "toolchain": {"platform": "espressif32 7.1.3", "framework": "Arduino ESP32 2.0.17", "xtensa": "8.4.0+2021r2-patch5", "LovyanGFX": "1.2.32"},
        "images": images,
        "source_snapshot": {"file": source_zip.name, "bytes": source_zip.stat().st_size,
                            "sha256": sha(source_zip.read_bytes())},
        "source_sha256": {path.relative_to(ROOT).as_posix(): sha(path.read_bytes()) for path in inputs},
        "qualification": "Built and host-validated; candidate not yet flashed or physically qualified.",
        "test": "Portrait steam one-stream versus two-stream full-frame LCD A/B; one/two plume-envelope evaluation only differs.",
    }
    manifest_path = out / "build-manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"manifest": str(manifest_path), "source_digest": digest,
                      "images": images, "source_snapshot_sha256": manifest["source_snapshot"]["sha256"]}, indent=2))


if __name__ == "__main__":
    main()
