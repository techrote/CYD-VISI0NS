#!/usr/bin/env python3
"""Compile the audition adapter kernels and verify 8+8 row-split equality."""

from __future__ import annotations

import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
LAB = ROOT.parent
SOURCES = (
    ROOT / "tools/host_tile_split_compare.cpp",
    LAB / "contrast-inversion/contrast_inversion.cpp",
    LAB / "motion/motion_illusions.cpp",
    LAB / "shader-textures/flow/shader_flow.cpp",
    LAB / "shader-textures/flow/smooth-quality-001/shader_flow_full_sine.cpp",
    LAB / "shader-textures/flow/fast-quality-001/shader_flow_quality.cpp",
    LAB / "shader-textures/caustics/src/shader_textures.cpp",
    LAB / "shader-textures/caustics/fast-quality-001/approx_candidates.cpp",
    LAB / "shader-textures/optics/shader_textures.cpp",
    LAB / "shader-textures/optics/smooth-quality-001/optics_full_sine.cpp",
    LAB / "shader-textures/optics/smooth-quality-001/optics_thinfilm_fast.cpp",
)


def main() -> int:
    compiler = os.environ.get("CXX") or shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        compiler = r"C:\Program Files\LLVM\bin\clang++.exe"
    if not Path(compiler).is_file() and not shutil.which(compiler):
        raise RuntimeError("Set CXX to a native C++17 compiler")
    with tempfile.TemporaryDirectory(prefix="cyd-tile-split-") as temporary:
        executable = Path(temporary) / "tile_split_compare.exe"
        subprocess.run(
            [compiler, "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
             *(str(source) for source in SOURCES), "-o", str(executable)],
            cwd=LAB, check=True,
        )
        result = subprocess.run([str(executable)], capture_output=True, text=True, check=True)
        print(result.stdout, end="")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
