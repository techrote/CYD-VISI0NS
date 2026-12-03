#!/usr/bin/env python3
"""Rebuild oracle fixtures, then byte-compare host renderer alternatives."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
OPTICS = HERE.parents[1]
GENERATED = HERE / "generated"
FIXTURES = HERE / "fixtures"
BUILD = HERE / "build" / "host"
CLANG = Path(r"C:\Program Files\LLVM\bin\clang++.exe")
SOURCES = [
    OPTICS / "shader_textures.cpp",
    HERE / "host_compare.cpp",
    GENERATED / "variant_full_sine.cpp",
    GENERATED / "variant_exact_div255.cpp",
    GENERATED / "variant_combined.cpp",
    GENERATED / "variant_phase_narrow.cpp",
    GENERATED / "variant_full_sine_phase_narrow.cpp",
]


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run(command: list[str], log: Path | None = None) -> str:
    result = subprocess.run(command, check=True, text=True, capture_output=True)
    output = result.stdout + result.stderr
    if log:
        log.write_text(output, encoding="utf-8")
    return output


def main() -> int:
    if not CLANG.exists():
        raise SystemExit(f"clang++ not found: {CLANG}")
    BUILD.mkdir(parents=True, exist_ok=True)
    for script in ("generate_variants.py", "generate_fixtures.py"):
        run([sys.executable, str(HERE / script)])
    exe = BUILD / "host_compare.exe"
    command = [
        str(CLANG), "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
        "-I", str(OPTICS), *map(str, SOURCES), "-o", str(exe),
    ]
    compile_output = run(command, BUILD / "compile.log")
    compare_output = run([
        str(exe), str(FIXTURES / "cases.csv"), str(FIXTURES),
    ], BUILD / "comparison.log")
    report = {
        "status": "BYTE_EXACT_HOST_PASS",
        "scope": "No timing or physical speed claim; this proves output equality only.",
        "compiler": str(CLANG),
        "compile_flags": command[1:6],
        "source_sha256": {str(path.relative_to(OPTICS)): sha256(path)
                          for path in SOURCES},
        "fixtures_manifest_sha256": sha256(FIXTURES / "fixture-manifest.json"),
        "fixture_generator_sha256": sha256(HERE / "generate_fixtures.py"),
        "variant_generator_sha256": sha256(HERE / "generate_variants.py"),
        "python": sys.version.split()[0],
        "compile_output": compile_output,
        "comparison_output": compare_output.strip(),
    }
    (BUILD / "host-comparison.json").write_text(
        json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(compare_output, end="")
    print("report:", BUILD / "host-comparison.json")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except subprocess.CalledProcessError as error:
        print(error.stdout or "", end="", file=sys.stderr)
        print(error.stderr or "", end="", file=sys.stderr)
        raise SystemExit(error.returncode)
