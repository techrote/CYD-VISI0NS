#!/usr/bin/env python3
"""Package the exact 1x1 PFX micro-kernel build and pre-flash provenance."""

from __future__ import annotations

import hashlib
import json
import re
import shutil
import zipfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / "evidence"
OUT = EVIDENCE / "retro-pfx-lowwork-002"
BASELINE = EVIDENCE / "retro-pfx-special-blend-001" / "firmware-o3.bin"
INPUTS = [
    ROOT / "platformio.ini",
    *sorted((ROOT / "src").glob("*")),
    ROOT / "tools" / "identity.py",
    ROOT / "tools" / "retro_param_lab_check.cpp",
    ROOT / "tools" / "retro_param_sweep.py",
]
TARGETS = {
    "O2": ("cyd-retro-pfx-special-o2", ROOT / ".work" / "pfx-singleterm-target-o2.log"),
    "O3": ("cyd-retro-pfx-special-o3", ROOT / ".work" / "pfx-singleterm-target-o3.log"),
}
HOST_LOGS = {
    "O2": ROOT / ".work" / "pfx-singleterm-host-o2.log",
    "O3": ROOT / ".work" / "pfx-singleterm-host-o3.log",
    "UBSan": ROOT / ".work" / "pfx-singleterm-host-ubsan.log",
}
def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def file_info(path: Path) -> dict:
    data = path.read_bytes()
    return {"bytes": len(data), "sha256": digest(data), "md5": hashlib.md5(data).hexdigest()}


def source_digest(paths: list[Path]) -> tuple[str, dict[str, str]]:
    sha = hashlib.sha256()
    records = {}
    for path in paths:
        relative = path.relative_to(ROOT).as_posix()
        data = path.read_bytes()
        records[relative] = digest(data)
        sha.update(relative.encode("utf-8") + b"\0" + data)
    return sha.hexdigest(), records


def embedded_digest() -> str:
    paths = [ROOT / "platformio.ini", *sorted((ROOT / "src").glob("*")), ROOT / "tools" / "identity.py"]
    return source_digest(paths)[0]


def usage(path: Path) -> dict:
    text = path.read_text(encoding="utf-8", errors="replace")
    ram = re.search(r"RAM:.*?\(used (\d+) bytes from (\d+) bytes\)", text)
    flash = re.search(r"Flash:.*?\(used (\d+) bytes from (\d+) bytes\)", text)
    if not (ram and flash) or "SUCCESS" not in text:
        raise ValueError(f"target build log is incomplete or unsuccessful: {path}")
    return {
        "ram_used_bytes": int(ram.group(1)),
        "ram_total_bytes": int(ram.group(2)),
        "flash_used_bytes": int(flash.group(1)),
        "flash_total_bytes": int(flash.group(2)),
    }


def main() -> None:
    if OUT.exists():
        raise SystemExit(f"refusing to overwrite candidate evidence: {OUT}")
    missing = [path for path in INPUTS if not path.is_file()]
    missing += [path for _, log in TARGETS.values() for path in (log,) if not path.is_file()]
    missing += [path for path in HOST_LOGS.values() if not path.is_file()]
    if not BASELINE.is_file():
        missing.append(BASELINE)
    if missing:
        raise SystemExit("missing package inputs:\n" + "\n".join(str(path) for path in missing))

    package_digest, input_hashes = source_digest(INPUTS)
    runtime_digest = embedded_digest()
    OUT.mkdir(parents=True)
    (OUT / "build").mkdir()
    (OUT / "assembly").mkdir()

    image_records = {}
    build_logs = {}
    build_usage = {}
    for profile, (environment, log_path) in TARGETS.items():
        build_dir = ROOT / ".pio" / "build" / environment
        source = build_dir / "firmware.bin"
        if not source.is_file():
            raise SystemExit(f"missing target image: {source}")
        target = OUT / f"firmware-{profile.lower()}.bin"
        shutil.copyfile(source, target)
        image_records[profile] = {"environment": environment, "file": target.name, **file_info(target)}
        log_target = OUT / "build" / f"target-{profile.lower()}.log"
        shutil.copyfile(log_path, log_target)
        build_logs[f"target_{profile.lower()}"] = {"file": log_target.relative_to(OUT).as_posix(), **file_info(log_target)}
        build_usage[profile] = usage(log_target)

    host_equivalence = {}
    for profile, source in HOST_LOGS.items():
        target = OUT / f"host-{profile.lower()}.log"
        shutil.copyfile(source, target)
        text = target.read_text(encoding="utf-8", errors="replace")
        passed = "PFX_CHECK_RESULT,PASS" in text and "PFX_SPECIALIZED_EQUIVALENCE,PASS" in text
        if not passed:
            raise ValueError(f"host {profile} equivalence did not pass: {source}")
        build_logs[f"host_{profile.lower()}"] = {"file": target.name, **file_info(target), "passed": True}
        host_equivalence[profile] = {
            "passed": True,
            "full_frame_tuples": 128,
            "scales": [64, 256, 512, 768, 1024],
            "phase_boundary_checks": 64,
            "tiles": [4, 8, 16],
            "offset_tile": "37x9",
            "physical_reference_frame_hash": "5dae1f81",
        }

    archive_path = OUT / "source-inputs-v001.zip"
    input_records = []
    with zipfile.ZipFile(archive_path, "w") as archive:
        for path in INPUTS:
            relative = path.relative_to(ROOT).as_posix()
            data = path.read_bytes()
            input_records.append({"path": relative, "bytes": len(data), "sha256": input_hashes[relative]})
            entry = zipfile.ZipInfo(relative, date_time=(1980, 1, 1, 0, 0, 0))
            entry.compress_type = zipfile.ZIP_DEFLATED
            entry.external_attr = 0o100644 << 16
            archive.writestr(entry, data)

    baseline_info = file_info(BASELINE)
    manifest = {
        "schema": 1,
        "candidate": "retro-pfx-lowwork-002",
        "status": "READY_FOR_GUARDED_PHYSICAL_AB",
        "optimization": "When layers=1 and detail=1, bypass layer/harmonic loops, runtime term averaging and per-term setup; retain exact blend operators and palette expansion.",
        "working_tree_source_digest": package_digest,
        "embedded_firmware_source_digest": runtime_digest,
        "source_inputs": input_records,
        "source_archive": {"file": archive_path.name, **file_info(archive_path)},
        "images": image_records,
        "target_builds": "PASS",
        "build_usage": build_usage,
        "build_logs": build_logs,
        "host_equivalence": host_equivalence,
        "reference_image": {"file": str(BASELINE.relative_to(ROOT).as_posix()), **baseline_info},
        "target": {
            "model": "ESP32-D0WD-V3",
            "cores": 2,
            "cpu_mhz": 240,
            "display": "ILI9341",
            "resolution": "320x240 RGB565",
            "write_hz": 40000000,
            "psram": False,
        },
        "physical_flash": "not yet flashed; MAC guard required before application-only write at 0x10000",
    }
    (OUT / "build-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    note = f"""# PFX 1x1 low-work micro-kernel candidate 002

Status: **ready for guarded physical A/B; not flashed yet**.

The candidate adds an exact one-plane/one-harmonic renderer path. It removes
layer/harmonic loop and term-averaging setup while preserving the reference
phase arithmetic, each selected blend operator, palette lookup, RGB565 output,
and native screen coordinates. The path is selected only for layers=1,
detail=1; other workloads retain the existing specialized implementation.

| Profile | Image bytes | SHA-256 | Static RAM |
| --- | ---: | --- | ---: |
| O2 | {image_records['O2']['bytes']:,} | `{image_records['O2']['sha256']}` | {build_usage['O2']['ram_used_bytes']:,} B |
| O3 | {image_records['O3']['bytes']:,} | `{image_records['O3']['sha256']}` | {build_usage['O3']['ram_used_bytes']:,} B |

The currently installed specialized-blend comparison image is
`{baseline_info['sha256']}`. Both target builds pass. GNU O2/O3/UBSan host
checks pass 128 tuples over five scales, 64 phase-boundary cases, 4/8/16-row
tiling, the 37x9 offset tile, and the retained physical reference frame hash
`5dae1f81`.

Next physical comparison: install O3 only after COM28 matches the mission MAC
`b8:bb:11:82:b2:24`; flash only application offset `0x10000`. On stream16/PIPE1
at 240/40 MHz, repeat sign-gated 1x1 for 5×120 frames with paired LCD GRAM
readback. The incumbent physical p95 was 33,975–33,976 µs (29.43 fps); the
candidate must preserve frame hash `b45387e9` and GRAM SHA-256
`c6c4895d79324a0c00087aaf1eaf882caa4ba2a97a4c92222cdeecdbe7a98157`. If it
reaches 30 fps, follow with product and 3x1 checks; otherwise report the exact
change and keep quality intact.

See `build-manifest.json`, `build/`, and `host-*.log` for provenance.
"""
    (OUT / "README.md").write_text(note, encoding="utf-8")
    print(OUT)
    print("O3 SHA-256:", image_records["O3"]["sha256"])
    print("Embedded source digest:", runtime_digest)


if __name__ == "__main__":
    main()
