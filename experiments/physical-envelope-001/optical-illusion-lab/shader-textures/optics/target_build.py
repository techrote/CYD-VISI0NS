#!/usr/bin/env python3
"""Compile the shader texture translation unit with the classic ESP32 LX6 toolchain."""

from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parent
RESULTS = ROOT / "results"
OBJECTS = RESULTS / "objects"


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def compiler() -> list[str]:
    raw = os.environ.get("XTENSA_CXX")
    if raw:
        direct = Path(raw.strip('"'))
        if direct.is_file():
            return [str(direct)]
        return shlex.split(raw, posix=os.name != "nt")
    candidate = Path(
        "C:/Users/_/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-g++.exe")
    if candidate.is_file():
        return [str(candidate)]
    path = shutil.which("xtensa-esp32-elf-g++")
    if path:
        return [path]
    raise RuntimeError("Set XTENSA_CXX to xtensa-esp32-elf-g++")


def main() -> int:
    RESULTS.mkdir(exist_ok=True)
    OBJECTS.mkdir(exist_ok=True)
    cxx = compiler()
    source = ROOT / "shader_textures.cpp"
    header = ROOT / "shader_textures.h"
    profiles = []
    for optimization in ("O2", "O3"):
        output = OBJECTS / f"shader_textures-{optimization.lower()}.o"
        command = cxx + [
            "-std=gnu++17", f"-{optimization}", "-Wall", "-Wextra", "-Werror",
            "-c", str(source), "-o", str(output),
        ]
        proc = subprocess.run(command, capture_output=True, text=True)
        log_path = RESULTS / f"target-{optimization.lower()}.log"
        log_path.write_text("$ " + " ".join(command) + "\n" +
                            proc.stdout + proc.stderr, encoding="utf-8")
        if proc.returncode:
            raise RuntimeError(f"Target {optimization} build failed; see {log_path}")
        profiles.append({
            "optimization": optimization,
            "status": "PASS",
            "command": command,
            "object": output.relative_to(ROOT).as_posix(),
            "object_bytes": output.stat().st_size,
            "object_sha256": sha256(output),
            "log": log_path.name,
        })
    result = {
        "status": "LX6_TRANSLATION_UNIT_O2_O3_PASS",
        "target": "classic ESP32 LX6, Xtensa GCC",
        "source_sha256": {source.name: sha256(source), header.name: sha256(header)},
        "profiles": profiles,
        "full_firmware_link": "NOT_RUN",
        "physical_display_timing": "NOT_RUN",
    }
    manifest = RESULTS / "target-build-manifest.json"
    manifest.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
