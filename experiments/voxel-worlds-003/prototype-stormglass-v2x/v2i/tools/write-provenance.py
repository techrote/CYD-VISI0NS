#!/usr/bin/env python3
"""Write the deterministic source/build/evidence manifest for v2i."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path

MISSION = Path(__file__).resolve().parents[1]
ROOT = MISSION.parents[3]
OUT = MISSION / "evidence" / "source-provenance.json"

INPUTS = (
    "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/src/stormglass_v2i.cpp",
    "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/tools/render_preview.cpp",
    "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/tools/preview.py",
    "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/tools/build-host.cmd",
    "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/tools/run-previews.cmd",
    "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/tools/compile-target.cmd",
    "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/tools/write-provenance.py",
    "src/population/sine.cpp",
    "src/app/palette.cpp",
    "include/visions/population/common.h",
    "include/visions/app.h",
    "include/visions/scene.h",
)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def record(path: str) -> dict[str, str]:
    return {"path": path, "sha256": sha256(ROOT / path)}


def main() -> None:
    source_inputs = [record(path) for path in INPUTS]
    tree = hashlib.sha256()
    for item in source_inputs:
        tree.update(item["path"].encode("utf-8"))
        tree.update(b"\0")
        tree.update(item["sha256"].encode("ascii"))
        tree.update(b"\n")

    host_binary = MISSION / "build" / "stormglass_v2i_preview.exe"
    target_object = MISSION / "build" / "stormglass_v2i_xtensa.o"
    evidence_paths = (
        "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/evidence/host-build-001.log",
        "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/evidence/host-replay-001.log",
        "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/evidence/target-compile-001.log",
        "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/evidence/previews/preview-manifest.json",
        "experiments/voxel-worlds-003/prototype-stormglass-v2x/v2i/evidence/previews/stormglass-v2i-contact-sheet.png",
    )
    manifest = {
        "schema": 1,
        "scene": "stormglass-v2i / Thunderhead Cliffs",
        "status": "host replay and Xtensa translation-unit compile only; no firmware link or physical qualification",
        "source_input_tree_sha256": tree.hexdigest(),
        "source_inputs": source_inputs,
        "host_build": {
            "compiler": "Microsoft C/C++ Optimizing Compiler 19.38.33145.0, x64",
            "flags": ["/std:c++17", "/O2", "/W4", "/EHsc", "/fp:precise"],
            "command": "tools/build-host.cmd",
            "binary": {
                "path": "build/stormglass_v2i_preview.exe",
                "sha256": sha256(host_binary),
                "size_bytes": host_binary.stat().st_size,
            },
        },
        "target_compile_only": {
            "compiler": "Espressif Xtensa xtensa-esp32-elf-g++ 14.2.0",
            "flags": ["-std=gnu++17", "-O3", "-Wall", "-Wextra", "-I include", "-c"],
            "command": "tools/compile-target.cmd",
            "object": {
                "path": "build/stormglass_v2i_xtensa.o",
                "sha256": sha256(target_object),
                "size_bytes": target_object.stat().st_size,
            },
            "gnu_size": {"text": 17446, "data": 0, "bss": 0},
            "limitation": "translation-unit object only; not linked firmware placement or total image size",
        },
        "evidence": [record(path) for path in evidence_paths],
    }
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"wrote {OUT.relative_to(ROOT)}")
    print(f"source_input_tree_sha256={tree.hexdigest()}")
    print(f"host_binary_sha256={manifest['host_build']['binary']['sha256']}")
    print(f"target_object_sha256={manifest['target_compile_only']['object']['sha256']}")


if __name__ == "__main__":
    main()
