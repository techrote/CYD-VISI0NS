#!/usr/bin/env python3
"""Measure host CPU render times; results are not ESP32/LX6 estimates."""

from __future__ import annotations

import argparse
import csv
import io
import json
import os
from pathlib import Path
import platform
import shutil
import statistics
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT.parent
EXACT = PACK / "optimization-exact-001"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("CXX"))
    args = parser.parse_args()
    compiler = args.compiler or shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        raise SystemExit("Supply --compiler or set CXX to a native C++ compiler")
    with tempfile.TemporaryDirectory(prefix="caustic-host-time-") as temp_name:
        temp = Path(temp_name)
        exe = temp / "host-benchmark.exe"
        command = [str(compiler), "-std=c++17", "-O3", "-DNDEBUG", "-Wall", "-Wextra",
                   "-Werror", "-I", str(PACK / "src"), "-I", str(EXACT / "src"),
                   "-I", str(ROOT / "src"), str(PACK / "src" / "shader_textures.cpp"),
                   str(EXACT / "src" / "exact_candidates.cpp"),
                   str(ROOT / "src" / "approx_candidates.cpp"),
                   str(ROOT / "tools" / "host_benchmark.cpp"), "-o", str(exe)]
        subprocess.run(command, cwd=ROOT, check=True)
        output = subprocess.run([str(exe)], cwd=ROOT, text=True, capture_output=True,
                                check=True).stdout
    rows = list(csv.DictReader(io.StringIO(output)))
    summary = {}
    for renderer in sorted({row["renderer"] for row in rows}):
        for effect_id, effect in (("0", "pool_caustics"), ("1", "turbulent_marble")):
            selected = [row for row in rows if row["renderer"] == renderer and
                        row["effect"] == effect_id]
            if not selected:
                raise AssertionError(f"Missing host samples: {renderer}/{effect}")
            per_frame = [int(row["elapsed_ns"]) / int(row["frames"])
                         for row in selected]
            summary.setdefault(effect, {})[renderer] = {
                "host_ns_per_frame_samples": per_frame,
                "host_median_ms_per_frame": statistics.median(per_frame) / 1_000_000,
                "repetitions": len(selected),
                "frames_per_repetition": int(selected[0]["frames"]),
                "checksums": [int(row["checksum"]) for row in selected],
            }
    compiler_version = subprocess.run([str(compiler), "--version"], text=True,
                                      stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                      check=True).stdout.splitlines()[0]
    receipt = {
        "status": "HOST_TIMING_ONLY_NOT_PHYSICAL",
        "platform": platform.platform(),
        "processor": platform.processor(),
        "compiler": str(compiler),
        "compiler_version": compiler_version,
        "compile_flags": ["-std=c++17", "-O3", "-DNDEBUG", "-Wall", "-Wextra", "-Werror"],
        "resolution": [320, 240],
        "controls": {"strength": 220, "speed": 3, "hue": 19, "phase": 37},
        "repetitions_per_renderer_effect": 5,
        "frames_per_repetition": 80,
        "renderer_order": ["baseline", "palette_map", "row_hoisted", "row_mapped", "approx"],
        "results": summary,
        "limitations": [
            "Host timings measure this desktop CPU/compiler and do not predict ESP32 LX6 cycles or FPS.",
            "No LCD transfers, DMA, Wi-Fi, interrupts, or firmware scheduler are involved.",
        ],
    }
    path = ROOT / "results" / "host-timing.json"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"status": receipt["status"], "platform": receipt["platform"],
                      "results": {effect: {name: data["host_median_ms_per_frame"]
                                            for name, data in values.items()}
                                  for effect, values in summary.items()},
                      "receipt": path.as_posix()}, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
