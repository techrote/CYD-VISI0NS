#!/usr/bin/env python3
"""Cross-compile the isolated render kernel for classic ESP32 LX6."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / "results"
SOURCE_FILES = (
    ROOT / "src" / "shader_textures.cpp",
    ROOT / "src" / "shader_textures.h",
    ROOT / "src" / "shader_tables.h",
)
SOURCE = SOURCE_FILES[0]
DEFAULT_COMPILER = (Path.home() / ".platformio" / "packages" /
                    "toolchain-xtensa-esp32" / "bin" / "xtensa-esp32-elf-g++.exe")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, default=DEFAULT_COMPILER)
    args = parser.parse_args()
    compiler = args.compiler if args.compiler.is_file() else Path(shutil.which(str(args.compiler)) or "")
    if not compiler.is_file():
        raise FileNotFoundError(f"Xtensa compiler not found: {args.compiler}")
    RESULTS.mkdir(parents=True, exist_ok=True)
    build_dir = ROOT / ".build"
    build_dir.mkdir(parents=True, exist_ok=True)
    version = subprocess.run([str(compiler), "--version"], text=True,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=True).stdout
    records = []
    for level in ("O2", "O3"):
        obj = build_dir / f"shader-{level.lower()}.o"
        flags = ["-std=gnu++11", f"-{level}", "-Wall", "-Wextra", "-Werror",
                 "-c", str(SOURCE), "-o", str(obj)]
        proc = subprocess.run([str(compiler), *flags], cwd=ROOT, text=True,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False)
        (RESULTS / f"xtensa-{level.lower()}.log").write_text(
            "$ " + str(compiler) + " " + " ".join(flags) + "\n" + proc.stdout,
            encoding="utf-8")
        if proc.returncode:
            raise RuntimeError(f"Xtensa {level} compile failed; see results/xtensa-{level.lower()}.log")
        data = obj.read_bytes()
        records.append({"optimization": level, "status": "PASS",
                        "flags": flags[:5], "object_bytes": len(data),
                        "object_sha256": hashlib.sha256(data).hexdigest(),
                        "log": f"xtensa-{level.lower()}.log"})
    source_hashes = {path.relative_to(ROOT).as_posix(): hashlib.sha256(path.read_bytes()).hexdigest()
                     for path in SOURCE_FILES}
    source_digest = hashlib.sha256()
    for path in SOURCE_FILES:
        source_digest.update(path.relative_to(ROOT).as_posix().encode("utf-8") + b"\0" + path.read_bytes())
    manifest = {"target": "classic ESP32 LX6, compile-only object",
                "compiled_source": "src/shader_textures.cpp",
                "source_inputs_sha256": source_hashes,
                "source_digest": source_digest.hexdigest(),
                "compiler": str(compiler), "compiler_version": version.splitlines()[0],
                "builds": records}
    (RESULTS / "xtensa-build.json").write_text(json.dumps(manifest, indent=2) + "\n",
                                               encoding="utf-8")
    print(json.dumps(manifest, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
