from __future__ import annotations

import hashlib
from pathlib import Path


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
EVIDENCE = HERE / "native-evidence-001"
FILES = [
    HERE / ".gitignore",
    HERE / "CMakeLists.txt",
    HERE / "README.md",
    HERE / "analyze_native.py",
    HERE / "make_checksums.py",
    HERE / "make_previews.py",
    HERE / "native_preview.cpp",
    HERE / "stormglass_v2b.cpp",
    HERE / "stormglass_v2b.h",
    HERE / "build/stormglass_v2b_native.exe",
    HERE / "build/target-stormglass_v2b.o",
    ROOT / "src/population/sine.cpp",
    ROOT / "src/app/palette.cpp",
    ROOT / "include/visions/scene.h",
    ROOT / "include/visions/app.h",
    ROOT / "include/visions/population/common.h",
    ROOT / "experiments/voxel-worlds-003/scene-candidates-12fps-001/reef/stormglass_voxel.cpp",
    ROOT / "experiments/voxel-worlds-003/scene-candidates-12fps-001/reef/stormglass_voxel.h",
    *sorted(path for path in EVIDENCE.rglob("*") if path.is_file()),
]
FILES = sorted(set(path.resolve() for path in FILES))

with (HERE / "SHA256SUMS.txt").open("w", encoding="utf-8", newline="\n") as output:
    for path in FILES:
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        output.write(f"{digest}  {path.relative_to(ROOT).as_posix()}\n")
print(f"Wrote SHA-256 records for {len(FILES)} source, binary and evidence files.")
