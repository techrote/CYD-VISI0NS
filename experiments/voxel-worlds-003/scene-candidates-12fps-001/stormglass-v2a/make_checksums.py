from __future__ import annotations

import hashlib
from pathlib import Path


ROOT = Path(__file__).resolve().parents[4]
HERE = Path(__file__).resolve().parent
EVIDENCE = HERE / "native-evidence-001"
FILES = [
    HERE / ".gitignore",
    HERE / "CMakeLists.txt",
    HERE / "README.md",
    HERE / "analyze_native.py",
    HERE / "make_checksums.py",
    HERE / "make_gallery.py",
    HERE / "native_preview.cpp",
    HERE / "stormglass_v2a.cpp",
    HERE / "stormglass_v2a.h",
    HERE / "build/Release/stormglass_native.exe",
    ROOT / "src/population/sine.cpp",
    ROOT / "src/app/palette.cpp",
    ROOT / "include/visions/scene.h",
    ROOT / "include/visions/app.h",
    ROOT / "include/visions/population/common.h",
    *sorted(path for path in EVIDENCE.rglob("*") if path.is_file()),
]
FILES = sorted(set(path.resolve() for path in FILES))

with (HERE / "SHA256SUMS.txt").open("w", encoding="utf-8", newline="\n") as output:
    for path in FILES:
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        try:
            label = path.relative_to(ROOT).as_posix()
        except ValueError:
            label = path.name
        output.write(f"{digest}  {label}\n")
print(f"Wrote SHA-256 records for {len(FILES)} source, binary and evidence files.")
