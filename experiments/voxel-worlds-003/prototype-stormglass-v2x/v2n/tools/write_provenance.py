#!/usr/bin/env python3
"""Write a reproducible source/artifact SHA-256 record for v2n."""
from __future__ import annotations

import hashlib
import json
import pathlib
import subprocess
from datetime import datetime, timezone

ROOT = pathlib.Path(__file__).resolve().parents[4]
MISSION = pathlib.Path(__file__).resolve().parents[1]
REPO = pathlib.Path(__file__).resolve().parents[5]

OWN_INPUTS = [
    ".gitignore", "README.md", "platformio.v2n-probe.ini",
    "src/stormglass_v2n.cpp", "tools/build-host.cmd", "tools/run-previews.cmd",
    "tools/render_preview.cpp", "tools/preview.py", "tools/write_provenance.py",
    "tools/compile-target.cmd", "target_src/probe.cpp", "evidence/host-build-001.log",
    "evidence/host-replay-001.log", "evidence/target-build-001.log",
    "evidence/previews/preview-manifest.json",
]
SHARED_INPUTS = [
    "include/visions/app.h", "include/visions/build.h", "include/visions/compute.h",
    "include/visions/scene.h", "include/visions/display/native_rows.h",
    "include/visions/display/pipeline.h", "include/visions/population/common.h",
    "include/visions/population/voxel_projection.h", "src/population/sine.cpp",
    "src/app/palette.cpp", "src/display/native_rows.cpp", "src/display/pipeline.cpp",
    "docs/PERFORMANCE.md", "tests/population/benchmark_voxel_renaissance.cpp",
    "tests/population/test_voxel_renaissance.cpp",
]

def sha(path: pathlib.Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()

def record(repo_path: str) -> dict[str, object]:
    path = REPO / repo_path
    if not path.is_file():
        raise FileNotFoundError(path)
    return {"path": repo_path.replace("\\", "/"), "bytes": path.stat().st_size, "sha256": sha(path)}

def main() -> None:
    own = [record((MISSION / item).relative_to(REPO).as_posix()) for item in OWN_INPUTS]
    own.extend(record((MISSION / p.relative_to(MISSION)).relative_to(REPO).as_posix())
               for p in sorted((MISSION / "evidence" / "previews").glob("*.png")))
    shared = [record(p) for p in SHARED_INPUTS]
    inputs = sorted(own + shared, key=lambda x: str(x["path"]))
    tree = "".join(f'{entry["path"]}\t{entry["sha256"]}\n' for entry in inputs).encode("utf-8")
    tree_sha = hashlib.sha256(tree).hexdigest()

    artifacts = []
    for rel, description in [
        ("build/stormglass_v2n_preview.exe", "MSVC host test/render executable"),
        ("target-build/v2n-probe/firmware.bin", "minimal classic ESP32 compile/link probe; not a product app or flashed"),
    ]:
        path = MISSION / rel
        if path.is_file():
            artifacts.append({
                "path": path.relative_to(REPO).as_posix(),
                "bytes": path.stat().st_size,
                "sha256": sha(path),
                "description": description,
            })

    try:
        commit = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=REPO, text=True).strip()
        branch = subprocess.check_output(["git", "branch", "--show-current"], cwd=REPO, text=True).strip()
    except (OSError, subprocess.CalledProcessError):
        commit, branch = "unknown", "unknown"

    manifest = {
        "mission": "Stormglass v2n — Breakwater Switchback",
        "recorded_utc": datetime.now(timezone.utc).isoformat(),
        "base_commit": commit,
        "branch": branch,
        "scope": "Isolated scene prototype; PR #27 helpers and exact schedule mappings under host test; no registry change or hardware access.",
        "pr27_reference": {
            "pull_request": "https://github.com/techrote/CYD-VISI0NS/pull/27",
            "merged_head": "67c1aa1503be06db2ad32af1e926a64a63bef644",
            "merge_commit": "8a5cab55e814993361ba0aa3724746eacaa110a4",
            "tested_helpers": ["voxelColumn serial/interleaved/grouped-four", "voxelVisible", "voxelLastDepth", "voxelDivideByDepth"],
            "integrated_physical_context": "48 cohorts / 4,608 frames; median 20.74 FPS; worst 55.169 ms; all samples passed the 12 FPS floor and none met 28 FPS; results apply only to the integrated PR27 image.",
        },
        "source_tree_fingerprint_sha256": tree_sha,
        "fingerprint_rule": "SHA-256 of sorted repository-relative path + TAB + individual input-file SHA-256 lines, UTF-8, LF terminated.",
        "inputs": inputs,
        "artifacts": artifacts,
        "bounds": {
            "native_frame": "320x240 RGB565",
            "arena_bytes": 101376,
            "max_reciprocal_depth": 168,
            "projection_samples_per_column": 42,
            "max_projection_visits_per_update": 13440,
            "schedule_test": "serial, interleaved two-lane, and grouped-four exact RGB565/state parity; host executor only",
        },
        "qualification": {
            "host": "Deterministic output and schedule mapping checks recorded in evidence/host-replay-001.log.",
            "target": "Compile/link-only minimal Arduino probe; not a production image.",
            "physical": "NOT RUN; no FPS or device-level claim.",
        },
    }
    (MISSION / "evidence" / "source-provenance.json").write_text(
        json.dumps(manifest, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"source_tree_fingerprint_sha256={tree_sha}")
    print(f"input_files={len(inputs)} artifact_files={len(artifacts)}")

if __name__ == "__main__":
    main()
