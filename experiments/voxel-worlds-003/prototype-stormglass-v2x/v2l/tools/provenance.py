#!/usr/bin/env python3
"""Regenerate the v2l source/evidence SHA-256 inventory."""
from __future__ import annotations

import hashlib
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parents[3]
OUT = ROOT / "evidence" / "provenance-001.json"

FILES = [
    ROOT / ".gitignore",
    ROOT / "README.md",
    ROOT / "include" / "stormglass_v2l.h",
    ROOT / "src" / "stormglass_v2l.cpp",
    ROOT / "tools" / "build-host.cmd",
    ROOT / "tools" / "run-previews.cmd",
    ROOT / "tools" / "render_preview.cpp",
    ROOT / "tools" / "preview.py",
    ROOT / "tools" / "provenance.py",
    ROOT / "platformio.v2l-probe.ini",
    ROOT / "target_src" / "probe.cpp",
    REPO / "include" / "visions" / "scene.h",
    REPO / "include" / "visions" / "compute.h",
    REPO / "include" / "visions" / "population" / "common.h",
    REPO / "include" / "visions" / "population" / "voxel_projection.h",
    REPO / "src" / "population" / "sine.cpp",
    REPO / "src" / "app" / "palette.cpp",
    ROOT / "evidence" / "host-build-001.log",
    ROOT / "evidence" / "host-replay-001.log",
    ROOT / "evidence" / "target-build-001.log",
    ROOT / "evidence" / "previews" / "preview-manifest.json",
    ROOT / "evidence" / "previews" / "stormglass-v2l-contact-sheet.png",
]
FILES.extend(sorted((ROOT / "evidence" / "previews").glob("*.png")))
FILES = sorted(set(path.resolve() for path in FILES))


def main() -> None:
    absent = [str(path) for path in FILES if not path.is_file()]
    if absent:
        raise SystemExit("Missing provenance input(s): " + ", ".join(absent))
    head = subprocess.run(
        ["git", "rev-parse", "HEAD"], cwd=REPO, check=True,
        capture_output=True, text=True,
    ).stdout.strip()
    files = {}
    for path in FILES:
        relative = path.relative_to(REPO).as_posix()
        files[relative] = hashlib.sha256(path.read_bytes()).hexdigest()
    tree_material = b"".join(
        relative.encode("utf-8") + b"\0" + digest.encode("ascii") + b"\n"
        for relative, digest in sorted(files.items())
    )
    payload = {
        "scene": "stormglass-v2l",
        "worktree_head_at_inventory": head,
        "pr_27_merge_commit": "8a5cab55e814993361ba0aa3724746eacaa110a4",
        "scope": "source, exact host/target configuration, logs, manifest and generated PNG previews; build directories excluded",
        "tree_fingerprint_formula": "SHA-256(UTF-8(path + NUL + lowercase_file_sha256_hex + LF) for files_sha256 entries sorted by POSIX repository path); provenance JSON excluded",
        "tree_fingerprint_sha256": hashlib.sha256(tree_material).hexdigest(),
        "files_sha256": files,
    }
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    print(f"wrote {OUT.relative_to(REPO).as_posix()} ({len(files)} inputs)")


if __name__ == "__main__":
    main()
