#!/usr/bin/env python3
"""Host-only per-pixel renderer timing; never a target FPS/cycle measurement."""

from __future__ import annotations

import csv
import hashlib
import json
from pathlib import Path
import platform
import statistics
import subprocess
import sys

HERE = Path(__file__).resolve().parent
OPTICS = HERE.parents[1]
GENERATED = HERE / "generated"
BUILD = HERE / "build" / "host-bench"
CLANG = Path(r"C:\Program Files\LLVM\bin\clang++.exe")
SOURCES = [
    OPTICS / "shader_textures.cpp",
    HERE / "host_bench.cpp",
    GENERATED / "variant_full_sine.cpp",
    GENERATED / "variant_exact_div255.cpp",
    GENERATED / "variant_combined.cpp",
    GENERATED / "variant_phase_narrow.cpp",
    GENERATED / "variant_full_sine_phase_narrow.cpp",
    GENERATED / "variant_reused_macro.cpp",
    GENERATED / "variant_pruned_warp_ripple.cpp",
    GENERATED / "variant_thinfilm_turbulence_reuse.cpp",
]
BATCHES = 9
FRAMES_PER_BATCH = 16


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> int:
    BUILD.mkdir(parents=True, exist_ok=True)
    report = {
        "status": "HOST_TIMINGS_ONLY",
        "warning": (
            "These timings describe this desktop compiler and CPU only. "
            "They are not ESP32 cycles, FPS, or evidence of board performance."
        ),
        "host_platform": platform.platform(),
        "host_processor": platform.processor(),
        "compiler": str(CLANG),
        "compiler_version": subprocess.run(
            [str(CLANG), "--version"], check=True, text=True,
            capture_output=True).stdout.splitlines()[0],
        "batches": BATCHES,
        "frames_per_batch": FRAMES_PER_BATCH,
        "kernels": {},
    }
    if not CLANG.exists():
        raise SystemExit(f"clang++ not found: {CLANG}")
    for opt in ("O2", "O3"):
        outdir = BUILD / opt
        outdir.mkdir(exist_ok=True)
        exe = outdir / "host_bench.exe"
        command = [
            str(CLANG), "-std=c++17", f"-{opt}", "-Wall", "-Wextra",
            "-Werror", "-I", str(OPTICS), *map(str, SOURCES), "-o", str(exe),
        ]
        built = subprocess.run(command, check=True, text=True, capture_output=True)
        (outdir / "compile.log").write_text(
            built.stdout + built.stderr, encoding="utf-8")
        result = subprocess.run(
            [str(exe), str(BATCHES), str(FRAMES_PER_BATCH)],
            check=True, text=True, capture_output=True)
        csv_path = outdir / "raw-host-timings.csv"
        csv_path.write_text(result.stdout, encoding="utf-8")
        parsed = list(csv.DictReader(result.stdout.splitlines()))
        grouped = {}
        for row in parsed:
            key = (row["scene"], row["kernel"])
            grouped.setdefault(key, []).append(
                int(row["elapsed_us"]) / int(row["frames"]))
        medians = {key: statistics.median(values)
                   for key, values in grouped.items()}
        for scene in sorted({key[0] for key in medians}):
            baseline = medians[(scene, "baseline")]
            for (case_scene, kernel), median_us in medians.items():
                if case_scene == scene:
                    report["kernels"][f"{opt}/{scene}/{kernel}"] = {
                        "median_us_per_full_frame": round(median_us, 3),
                        "host_relative_speedup_vs_baseline":
                            round(baseline / median_us, 4),
                        "raw_batch_us_per_frame": [
                            round(value, 3) for value in grouped[(scene, kernel)]
                        ],
                        "raw_csv": str(csv_path.relative_to(HERE)),
                        "source_sha256": {
                            str(path.relative_to(OPTICS)): sha256(path)
                            for path in SOURCES
                        },
                    }
    path = BUILD / "host-timing-report.json"
    path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("Host-only timing report:", path)
    for opt in ("O2", "O3"):
        print(opt)
        for scene in ("liquid-crystal", "thin-film-moire"):
            rows = [
                (kernel, value["median_us_per_full_frame"],
                 value["host_relative_speedup_vs_baseline"])
                for name, value in report["kernels"].items()
                if name.startswith(f"{opt}/{scene}/")
                for kernel in [name.rsplit("/", 1)[1]]
            ]
            for kernel, us, speedup in sorted(rows, key=lambda row: row[1]):
                print(f"  {scene:16} {kernel:24} {us:8.2f} us "
                      f"host-relative {speedup:.3f}x")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except subprocess.CalledProcessError as error:
        print(error.stdout or "", end="", file=sys.stderr)
        print(error.stderr or "", end="", file=sys.stderr)
        raise SystemExit(error.returncode)
