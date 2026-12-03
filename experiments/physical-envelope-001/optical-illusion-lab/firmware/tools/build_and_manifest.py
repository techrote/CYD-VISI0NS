#!/usr/bin/env python3
"""Rebuild both audition profiles and record source/binary provenance."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
LAB = ROOT.parent
REPO = ROOT.parents[3]
RESULTS = ROOT / "results"
EVIDENCE = ROOT.parent.parent / "evidence" / "optical-illusion-lab-001"
PACK_INPUTS = (
    LAB / "geometric/illusion_geometry.h",
    LAB / "contrast-inversion/contrast_inversion.h",
    LAB / "contrast-inversion/contrast_inversion.cpp",
    LAB / "motion/motion_illusions.h",
    LAB / "motion/motion_illusions.cpp",
    LAB / "shader-textures/flow/shader_flow.h",
    LAB / "shader-textures/flow/shader_flow.cpp",
    LAB / "shader-textures/flow/smooth-quality-001/shader_flow_full_sine.h",
    LAB / "shader-textures/flow/smooth-quality-001/shader_flow_full_sine.cpp",
    LAB / "shader-textures/flow/smooth-quality-001/full_sine_table.h",
    LAB / "shader-textures/flow/fast-quality-001/shader_flow_quality.h",
    LAB / "shader-textures/flow/fast-quality-001/shader_flow_quality.cpp",
    LAB / "shader-textures/caustics/src/shader_textures.h",
    LAB / "shader-textures/caustics/src/shader_textures.cpp",
    LAB / "shader-textures/caustics/src/shader_tables.h",
    LAB / "shader-textures/caustics/fast-quality-001/approx_candidates.h",
    LAB / "shader-textures/caustics/fast-quality-001/approx_candidates.cpp",
    LAB / "shader-textures/optics/shader_textures.h",
    LAB / "shader-textures/optics/shader_textures.cpp",
    LAB / "shader-textures/optics/smooth-quality-001/optics_quality.h",
    LAB / "shader-textures/optics/smooth-quality-001/optics_full_sine.cpp",
    LAB / "shader-textures/optics/smooth-quality-001/optics_thinfilm_fast.cpp",
)


def source_digest() -> tuple[str, list[str]]:
    inputs = [ROOT / "platformio.ini", *sorted((ROOT / "src").glob("*")),
              ROOT / "tools/identity.py", *PACK_INPUTS]
    digest = hashlib.sha256()
    names: list[str] = []
    for path in inputs:
        name = path.relative_to(LAB).as_posix()
        names.append(name)
        digest.update(name.encode("utf-8") + b"\0" + path.read_bytes())
    return digest.hexdigest(), names


def git_value(*args: str) -> str | None:
    result = subprocess.run(
        ["git", *args], cwd=REPO, text=True,
        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False,
    )
    return result.stdout.strip() if result.returncode == 0 else None


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def build(profile: str, digest: str) -> dict[str, object]:
    env = f"cyd-illusion-{profile}"
    proc = subprocess.run(
        ["pio", "run", "-e", env], cwd=ROOT,
        text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        check=False,
    )
    log_path = RESULTS / f"build-{profile}.log"
    log_path.write_text(proc.stdout, encoding="utf-8")
    if proc.returncode:
        raise RuntimeError(f"{env} failed; see {log_path}")

    binary = ROOT / ".pio" / "build" / env / "firmware.bin"
    elf = ROOT / ".pio" / "build" / env / "firmware.elf"
    contents = binary.read_bytes()
    if digest.encode("ascii") not in contents:
        raise RuntimeError(f"{env} binary does not contain the current source digest")

    artifact_name = f"firmware-{profile}.bin"
    shutil.copy2(binary, EVIDENCE / artifact_name)
    shutil.copy2(log_path, EVIDENCE / f"build-{profile}.log")

    def used_bytes(label: str) -> int | None:
        match = re.search(rf"{label}:.*?\(used (\d+) bytes", proc.stdout)
        return int(match.group(1)) if match else None

    compile_flags = ["-std=gnu++17", "-O2", "-DLGFX_USE_V1",
                     "-Wall", "-Wextra", "-Werror"]
    if profile == "o3":
        compile_flags.append("source -O3")
    return {
        "environment": env,
        "profile": profile.upper(),
        "status": "PASS",
        "compile_flags": compile_flags,
        "firmware_bin": binary.relative_to(ROOT).as_posix(),
        "evidence_firmware_bin": (EVIDENCE / artifact_name).relative_to(REPO).as_posix(),
        "firmware_sha256": hashlib.sha256(contents).hexdigest(),
        "firmware_bytes": len(contents),
        "elf_bytes": elf.stat().st_size,
        "pio_ram_used_bytes": used_bytes("RAM"),
        "pio_flash_used_bytes": used_bytes("Flash"),
        "embedded_source_digest": digest,
        "build_log": log_path.relative_to(ROOT).as_posix(),
    }


def main() -> int:
    RESULTS.mkdir(parents=True, exist_ok=True)
    EVIDENCE.mkdir(parents=True, exist_ok=True)
    digest, inputs = source_digest()
    profiles = [build(profile, digest) for profile in ("o2", "o3")]
    procedure_paths = [
        ROOT / "tools/build_and_manifest.py",
        ROOT / "tools/identity.py",
        ROOT / "tools/qualify_pack.py",
        ROOT / "tools/summarize_qualification.py",
        ROOT / "tools/illusion_control.py",
        ROOT / "tools/host_tile_split_check.py",
        ROOT / "tools/host_tile_split_compare.cpp",
    ]
    git_status = git_value("status", "--porcelain")
    manifest = {
        "schema": 2,
        "status": "BOTH_PROFILES_BUILT_NOT_FLASHED",
        "repository": {
            "commit": git_value("rev-parse", "HEAD"),
            "branch": git_value("branch", "--show-current"),
            "working_tree_dirty": bool(git_status),
        },
        "target": "Classic ESP32 CYD, ILI9341 320x240",
        "platformio_platform": "espressif32 @ 7.1.3",
        "framework": "Arduino ESP32 2.0.17 / ESP-IDF 4.4.7 family",
        "xtensa_toolchain": "8.4.0+2021r2-patch5",
        "display_write_hz": 40000000,
        "runtime_cpu_mhz": 240,
        "tile_buffers": {"count": 2, "rows_each": 16, "bytes_each": 10240,
                          "total_internal_dma_bytes": 20480},
        "source_digest": digest,
        "source_digest_method": "SHA-256 over each ordered repository-relative path, NUL byte, and file bytes",
        "source_inputs": inputs,
        "procedure_files": {
            path.relative_to(LAB).as_posix(): sha256(path)
            for path in procedure_paths
        },
        "evidence_bundle": EVIDENCE.relative_to(REPO).as_posix(),
        "profiles": profiles,
    }
    path = RESULTS / "build-manifest.json"
    path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    shutil.copy2(path, EVIDENCE / "build-manifest.json")
    print(json.dumps({"status": manifest["status"], "source_digest": digest,
                      "profiles": profiles, "manifest": path.as_posix()}, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)

