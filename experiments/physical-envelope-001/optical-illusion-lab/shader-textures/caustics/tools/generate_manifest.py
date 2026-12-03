#!/usr/bin/env python3
"""Write deterministic hashes for this shader-texture pack and its evidence."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EXCLUDE_DIRS = {".build", "__pycache__", ".git"}
MANIFEST = ROOT / "results" / "pack-manifest.json"


def main() -> None:
    files = []
    for path in sorted(p for p in ROOT.rglob("*") if p.is_file()):
        relative = path.relative_to(ROOT)
        if any(part in EXCLUDE_DIRS for part in relative.parts) or path == MANIFEST:
            continue
        data = path.read_bytes()
        files.append({"path": relative.as_posix(), "bytes": len(data),
                      "sha256": hashlib.sha256(data).hexdigest()})
    source = hashlib.sha256()
    for row in files:
        data = (ROOT / row["path"]).read_bytes()
        source.update(row["path"].encode("utf-8") + b"\0" + data)
    manifest = {"status": "HOST_CHECKED_XTENSA_COMPILE_ONLY_NOT_PHYSICALLY_QUALIFIED",
                "target_intent": "classic ESP32 LX6 with ILI9341 CYD, native 320x240 RGB565",
                "hardware_accessed": False,
                "content_digest": source.hexdigest(),
                "file_count": len(files), "files": files}
    MANIFEST.parent.mkdir(parents=True, exist_ok=True)
    MANIFEST.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"status": manifest["status"],
                      "content_digest": manifest["content_digest"],
                      "file_count": manifest["file_count"],
                      "manifest": MANIFEST.as_posix()}, indent=2))


if __name__ == "__main__":
    main()
