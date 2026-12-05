#!/usr/bin/env python3
"""Hash candidate source, host builds and generated visual evidence."""
from __future__ import annotations

import hashlib
import json
import re
import subprocess
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent
REPO = ROOT.parents[3]
LOG = ROOT / "qualification-logs" / "host-qualification.log"


def digest(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def git(*args: str) -> str:
    return subprocess.check_output(["git", *args], cwd=REPO, text=True).strip()


def describe_files(paths: list[Path]) -> list[dict]:
    return [{"path": str(path.relative_to(REPO)), "bytes": path.stat().st_size,
             "sha256": digest(path)} for path in paths if path.is_file()]


def main() -> int:
    build_log = LOG.read_text(encoding="utf-8", errors="replace")
    timings = []
    pattern = re.compile(
        r"rendered native 320x240, frames=3000, avg_host_us=(\d+), "
        r"median_host_us=(\d+), p95_host_us=(\d+), max_host_us=(\d+), "
        r"arena_used=(\d+), bounded_projection_samples_per_frame=(\d+)"
    )
    for match in pattern.finditer(build_log):
        average, median, p95, maximum, arena, samples = map(int, match.groups())
        depth = samples // 320 * 2
        timings.append({"max_depth": depth, "frames": 3000, "arena_used_bytes": arena,
                        "projection_samples_per_frame": samples,
                        "host_average_us": average, "host_median_us": median,
                        "host_p95_us": p95, "host_max_us": maximum})

    source_names = [
        "citadel_scene.h", "citadel_scene.cpp", "capture.cpp", "CMakeLists.txt",
        "generate_gallery.ps1", "qualify_host.ps1", "analyze_gallery.py",
        "record_provenance.py", "verify_host.py", "README.md", ".gitignore",
    ]
    source_files = describe_files([ROOT / name for name in source_names])
    source_files.extend(describe_files([
        LOG,
        ROOT / "gallery" / "visual-differences.json",
        ROOT / "evidence" / "host-checks" / "replay-control-qualification.json",
    ]))
    builds = describe_files([
        ROOT / "build" / "Release" / "citadel_capture.exe",
        ROOT / "build-depth-56" / "Release" / "citadel_capture.exe",
        ROOT / "build-depth-48" / "Release" / "citadel_capture.exe",
    ])
    gallery = describe_files(sorted(p for p in (ROOT / "gallery").glob("*") if p.suffix.lower() in {".png", ".ppm"}))
    status = git("status", "--porcelain")
    report = {
        "schema": 1,
        "captured_utc": datetime.now(timezone.utc).isoformat(),
        "candidate": "Citadel Pass voxel scene candidate",
        "qualification_scope": "host-only; no ESP32 flash or physical LCD measurement",
        "repo_head": git("rev-parse", "HEAD"),
        "repo_branch": git("branch", "--show-current"),
        "repo_worktree_dirty": bool(status),
        "host_toolchain": {
            "cmake_generator": "Visual Studio 17 2022 x64",
            "configuration": "Release /O2",
            "msvc": "19.38.33145.0",
            "host": "Windows x64",
        },
        "tested_configuration": {
            "resolution": [320, 240],
            "palettes": [0, 1, 2],
            "horizon_rows": [32, 54, 76, 96, 144],
            "camera_height_params": [0.0, 0.5, 1.0],
            "route_pace_params": [0.0, 0.55, 1.0],
            "depth_builds": [84, 56, 48],
        },
        "timing_runs": timings,
        "source_and_log_files": source_files,
        "host_executables": builds,
        "native_gallery_files": gallery,
    }
    if len(timings) != 3:
        raise SystemExit(f"expected 3 depth runs, found {len(timings)}")
    output = ROOT / "provenance.json"
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"outcome": "PASS_PROVENANCE", "timings": timings,
                      "source_files": len(source_files), "gallery_files": len(gallery),
                      "output": str(output)}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
