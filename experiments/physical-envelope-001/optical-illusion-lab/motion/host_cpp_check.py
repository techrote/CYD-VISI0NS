#!/usr/bin/env python3
"""Compile the C++ renderer and compare every emitted RGB565 pixel to host_oracle."""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

import host_oracle as oracle

ROOT = Path(__file__).resolve().parent
CASES = [
    ("luminance_drift", 220, 0, 1, 96),
    ("radial_sequence", 220, 0, 1, 96),
    ("counterphase_moire", 220, 0, 1, 96),
    ("cafe_wall", 220, 0, 1, 96),
    ("luminance_drift", 220, 128, 1, 129),
    ("radial_sequence", 220, 128, 1, 129),
    ("counterphase_moire", 220, 128, 1, 129),
    ("cafe_wall", 220, 128, 1, 129),
    ("luminance_drift", 220, 255, 8, 900),
    ("radial_sequence", 220, 255, 8, 900),
    ("counterphase_moire", 220, 255, 8, 900),
    ("cafe_wall", 220, 255, 8, 900),
    ("cafe_wall", 255, 0, 1, 0),
    ("cafe_wall", 255, 0, 1, 322),
    ("cafe_wall", 255, 0, 1, 643),
    ("luminance_drift", 220, 0, 8, 64),
    ("luminance_drift", 220, 0, 99, 64),
    ("radial_sequence", 220, 0, 8, 64),
    ("radial_sequence", 220, 0, 99, 64),
    ("counterphase_moire", 220, 0, 8, 64),
    ("counterphase_moire", 220, 0, 99, 64),
    ("cafe_wall", 220, 0, 8, 64),
    ("cafe_wall", 220, 0, 99, 64),
    ("luminance_drift", 180, 0, 0, 0),
    ("luminance_drift", 180, 0, 0, 500),
    ("radial_sequence", 180, 0, 0, 0),
    ("radial_sequence", 180, 0, 0, 500),
    ("counterphase_moire", 180, 0, 0, 0),
    ("counterphase_moire", 180, 0, 0, 500),
    ("cafe_wall", 180, 0, 0, 0),
    ("cafe_wall", 180, 0, 0, 500),
]
PROBES = ((0, 0), (159, 119), (160, 120), (319, 239), (77, 198))


def find_compiler(explicit: str | None) -> str:
    candidates = [explicit, os.environ.get("CXX"), shutil.which("clang++"),
                  shutil.which("g++"), shutil.which("c++"),
                  r"C:\Program Files\LLVM\bin\clang++.exe"]
    for candidate in candidates:
        if candidate and (Path(candidate).is_file() or shutil.which(candidate)):
            return str(Path(candidate)) if Path(candidate).is_file() else candidate
    raise RuntimeError("No host C++ compiler found; pass --compiler or set CXX")


def expected_bytes() -> bytearray:
    expected = bytearray()
    for effect, strength, cancel, speed, frame in CASES:
        words = oracle.render_rect(effect, strength=strength, cancel=cancel,
                                   speed=speed, frame=frame)
        for word in words:
            expected.extend((word & 0xFF, word >> 8))
    for effect in oracle.EFFECTS:
        words = oracle.render_rect(effect, strength=220, cancel=0,
                                   speed=1, frame=96)
        for x, y in PROBES:
            word = words[y * oracle.W + x]
            expected.extend((word & 0xFF, word >> 8))
    return expected


def run(compiler: str, keep_artifacts: bool) -> dict:
    build = ROOT / ".build"
    build.mkdir(exist_ok=True)
    executable = build / ("host_cpp_compare.exe" if os.name == "nt" else "host_cpp_compare")
    raw_path = build / "cpp-pixels.rgb565le"
    compile_command = [compiler, "-std=c++11", "-O2", "-Wall", "-Wextra", "-Werror",
                       str(ROOT / "host_cpp_compare.cpp"),
                       str(ROOT / "motion_illusions.cpp"), "-o", str(executable)]
    compile_result = subprocess.run(compile_command, capture_output=True, text=True)
    if compile_result.returncode:
        raise RuntimeError(compile_result.stdout + compile_result.stderr)
    run_result = subprocess.run([str(executable), str(raw_path)],
                                capture_output=True, text=True)
    if run_result.returncode:
        raise RuntimeError(run_result.stdout + run_result.stderr)
    actual = raw_path.read_bytes()
    expected = expected_bytes()
    if actual != expected:
        mismatch = next(i for i, (a, b) in enumerate(zip(actual, expected)) if a != b)
        raise AssertionError(f"C++/Python RGB565 mismatch at byte {mismatch}: "
                             f"C++={actual[mismatch]} Python={expected[mismatch]}")
    result = {"status": "PASS", "compiler": subprocess.run(
        [compiler, "--version"], capture_output=True, text=True, check=True).stdout.splitlines()[0],
        "compile_flags": ["-std=c++11", "-O2", "-Wall", "-Wextra", "-Werror"],
        "cases": len(CASES), "full_frame_pixels_compared": len(CASES) * oracle.W * oracle.H,
        "renderPixel_probe_samples": len(oracle.EFFECTS) * len(PROBES),
        "compared_bytes": len(actual), "cafe_wrap_frames": [0, 322, 643],
        "pillow_required": False}
    if not keep_artifacts:
        executable.unlink(missing_ok=True)
        raw_path.unlink(missing_ok=True)
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", help="native C++ compiler path (or set CXX)")
    parser.add_argument("--keep-artifacts", action="store_true")
    args = parser.parse_args()
    oracle_result = oracle.check()
    compiler = find_compiler(args.compiler)
    result = run(compiler, args.keep_artifacts)
    result["oracle_checks"] = oracle_result["checks"]
    print(__import__("json").dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
