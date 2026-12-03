#!/usr/bin/env python3
"""Compile optional approximation renderer for classic ESP32 LX6 O2/O3."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT.parent
SOURCE = ROOT / "src" / "approx_candidates.cpp"
INPUTS = (SOURCE, ROOT / "src" / "approx_candidates.h",
          PACK / "src" / "shader_textures.h", PACK / "src" / "shader_tables.h",
          PACK / "src" / "shader_textures.cpp")
DEFAULT_COMPILER = (Path.home() / ".platformio" / "packages" /
                    "toolchain-xtensa-esp32" / "bin" / "xtensa-esp32-elf-g++.exe")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, default=DEFAULT_COMPILER)
    args = parser.parse_args()
    compiler = args.compiler if args.compiler.is_file() else Path(shutil.which(str(args.compiler)) or "")
    if not compiler.is_file():
        raise FileNotFoundError(f"Xtensa compiler not found: {args.compiler}")
    build_dir = ROOT / ".build"
    results = ROOT / "results"
    build_dir.mkdir(parents=True, exist_ok=True)
    results.mkdir(parents=True, exist_ok=True)
    version = subprocess.run([str(compiler), "--version"], text=True,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             check=True).stdout
    nm_tool = compiler.with_name(compiler.name.replace("g++.exe", "nm.exe"))
    size_tool = compiler.with_name(compiler.name.replace("g++.exe", "size.exe"))
    builds, baselines = [], []
    for level in ("O2", "O3"):
        obj = build_dir / f"approx-{level.lower()}.o"
        flags = ["-std=gnu++11", f"-{level}", "-Wall", "-Wextra", "-Werror",
                 "-I", str(PACK / "src"), "-I", str(ROOT / "src"),
                 "-c", str(SOURCE), "-o", str(obj)]
        proc = subprocess.run([str(compiler), *flags], cwd=ROOT, text=True,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              check=False)
        (results / f"xtensa-{level.lower()}.log").write_text(
            "$ " + str(compiler) + " " + " ".join(flags) + "\n" + proc.stdout,
            encoding="utf-8")
        if proc.returncode:
            raise RuntimeError(f"Xtensa {level} compile failed; inspect results log")
        data = obj.read_bytes()
        symbols = {}
        sections = {}
        if size_tool.is_file():
            size_output = subprocess.run([str(size_tool), "-A", str(obj)],
                                         text=True, stdout=subprocess.PIPE,
                                         stderr=subprocess.STDOUT, check=True).stdout
            for line in size_output.splitlines():
                parts = line.split()
                if len(parts) == 3 and parts[0].startswith("."):
                    try:
                        sections[parts[0]] = int(parts[1])
                    except ValueError:
                        pass
        if nm_tool.is_file():
            nm_output = subprocess.run([str(nm_tool), "-S", "-C", str(obj)],
                                       text=True, stdout=subprocess.PIPE,
                                       stderr=subprocess.STDOUT, check=True).stdout
            for line in nm_output.splitlines():
                parts = line.split(maxsplit=3)
                if len(parts) == 4 and "renderRect" in parts[3]:
                    try:
                        symbols[parts[3]] = int(parts[1], 16)
                    except ValueError:
                        pass
        builds.append({"optimization": level, "status": "PASS",
                       "object_bytes": len(data),
                       "section_bytes": sections,
                       "renderer_symbol_bytes": symbols,
                       "object_sha256": hashlib.sha256(data).hexdigest(),
                       "log": f"xtensa-{level.lower()}.log"})

        base_obj = build_dir / f"baseline-{level.lower()}.o"
        base_flags = ["-std=gnu++11", f"-{level}", "-Wall", "-Wextra", "-Werror",
                      "-I", str(PACK / "src"), "-c",
                      str(PACK / "src" / "shader_textures.cpp"),
                      "-o", str(base_obj)]
        base_proc = subprocess.run([str(compiler), *base_flags], cwd=ROOT, text=True,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                  check=False)
        if base_proc.returncode:
            raise RuntimeError(f"Baseline {level} compile failed: {base_proc.stdout}")
        base_data = base_obj.read_bytes()
        base_symbols = {}
        base_sections = {}
        if size_tool.is_file():
            size_output = subprocess.run([str(size_tool), "-A", str(base_obj)],
                                         text=True, stdout=subprocess.PIPE,
                                         stderr=subprocess.STDOUT, check=True).stdout
            for line in size_output.splitlines():
                parts = line.split()
                if len(parts) == 3 and parts[0].startswith("."):
                    try:
                        base_sections[parts[0]] = int(parts[1])
                    except ValueError:
                        pass
        if nm_tool.is_file():
            nm_output = subprocess.run([str(nm_tool), "-S", "-C", str(base_obj)],
                                       text=True, stdout=subprocess.PIPE,
                                       stderr=subprocess.STDOUT, check=True).stdout
            for line in nm_output.splitlines():
                parts = line.split(maxsplit=3)
                if len(parts) == 4 and "renderRect" in parts[3]:
                    try:
                        base_symbols[parts[3]] = int(parts[1], 16)
                    except ValueError:
                        pass
        baselines.append({"optimization": level, "status": "PASS",
                          "object_bytes": len(base_data),
                          "section_bytes": base_sections,
                          "renderer_symbol_bytes": base_symbols,
                          "object_sha256": hashlib.sha256(base_data).hexdigest()})

    hashes = {p.relative_to(ROOT).as_posix() if ROOT in p.parents else
              "baseline/" + p.name: hashlib.sha256(p.read_bytes()).hexdigest()
              for p in INPUTS}
    digest = hashlib.sha256()
    for path in INPUTS:
        label = (path.relative_to(ROOT).as_posix() if ROOT in path.parents else
                 "baseline/" + path.name)
        digest.update(label.encode("utf-8") + b"\0" + path.read_bytes())
    manifest = {"status": "XTENSA_COMPILE_ONLY_VISUAL_REVIEW_PENDING",
                "target": "classic ESP32 LX6", "compiled_source": SOURCE.name,
                "source_inputs_sha256": hashes,
                "source_digest": digest.hexdigest(),
                "compiler": str(compiler), "compiler_version": version.splitlines()[0],
                "builds": builds, "baseline_builds": baselines}
    (results / "xtensa-build.json").write_text(json.dumps(manifest, indent=2) + "\n",
                                               encoding="utf-8")
    print(json.dumps(manifest, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
