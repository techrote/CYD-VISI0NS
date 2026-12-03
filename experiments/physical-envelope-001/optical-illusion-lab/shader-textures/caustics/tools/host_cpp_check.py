#!/usr/bin/env python3
"""Compare control-boundary C++ frames with Python and check strip/ROI layout."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
import host_oracle


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("CXX"))
    args = parser.parse_args()
    compiler = args.compiler or shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        raise SystemExit("Supply --compiler or set CXX to a native C++ compiler")

    cases = host_oracle.cross_language_cases()
    frame_bytes = host_oracle.W * host_oracle.H * 2
    with tempfile.TemporaryDirectory(prefix="caustic-cpp-") as tmp:
        tmp_path = Path(tmp)
        exe = tmp_path / "compare.exe"
        output = tmp_path / "frames.rgb565le"
        command = [str(compiler), "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                   "-I", str(ROOT / "src"), str(ROOT / "src" / "shader_textures.cpp"),
                   str(ROOT / "tools" / "host_cpp_compare.cpp"), "-o", str(exe)]
        subprocess.run(command, cwd=ROOT, check=True)
        run = subprocess.run([str(exe), str(output)], cwd=ROOT,
                             capture_output=True, text=True, check=True)
        print(run.stdout, end="")
        layout_lines = [line for line in run.stdout.splitlines()
                        if line.startswith("PASS,layout,")]
        if len(layout_lines) != len(host_oracle.EFFECTS):
            raise AssertionError("C++ did not report strip and nonzero ROI checks for each effect")

        actual = output.read_bytes()
        expected_size = len(cases) * frame_bytes
        if len(actual) != expected_size:
            raise RuntimeError(f"C++ output has {len(actual)} bytes; expected {expected_size}")
        cursor = 0
        cases_by_key: dict[tuple[str, str], bytes] = {}
        case_receipts = []
        for effect, name, frame, controls in cases:
            reference = host_oracle.frame_bytes(
                host_oracle.render_rect(effect, controls, frame, 0, 0,
                                        host_oracle.W, host_oracle.H))
            got = actual[cursor:cursor + frame_bytes]
            if got != reference:
                first = next(i for i, (a, b) in enumerate(zip(got, reference)) if a != b)
                raise AssertionError(f"{effect} {name}: byte mismatch at {first}")
            cases_by_key[(effect, name)] = got
            case_receipts.append({
                "effect": effect, "case": name, "frame": frame,
                "controls": controls,
                "rgb565le_sha256": hashlib.sha256(got).hexdigest(),
            })
            cursor += frame_bytes

        invariants = []
        for effect in host_oracle.EFFECTS:
            def decoded(case_name: str) -> list[int]:
                raw = cases_by_key[(effect, case_name)]
                return [raw[i] | (raw[i + 1] << 8) for i in range(0, len(raw), 2)]

            pairs = (
                ("speed_clamp9", "speed_max8", "speed clamp 9 equals speed 8"),
                ("phase_boundary_a", "phase_boundary_b", "base phase wraps at 256"),
                ("speed0_frame0", "speed0_u32max", "speed zero freezes across uint32 frame boundary"),
            )
            for left, right, label in pairs:
                if cases_by_key[(effect, left)] != cases_by_key[(effect, right)]:
                    raise AssertionError(f"{effect}: {label} failed")
                invariants.append(f"{effect}: {label}")
            if len(set(decoded("strength0"))) != 1:
                raise AssertionError(f"{effect}: zero strength is not one constant palette color")
            if cases_by_key[(effect, "strength0")] == cases_by_key[(effect, "strength255")]:
                raise AssertionError(f"{effect}: strength endpoints produced identical frames")
            if cases_by_key[(effect, "hue0")] == cases_by_key[(effect, "hue255")]:
                raise AssertionError(f"{effect}: hue endpoints produced identical frames")
            if cases_by_key[(effect, "frame255_phase0")] == cases_by_key[(effect, "frame256_phase0")]:
                raise AssertionError(f"{effect}: frame 255-to-256 step did not change output")
            invariants.extend((f"{effect}: strength 0/255 differ; zero is uniform",
                               f"{effect}: hue 0/255 rotate output",
                               f"{effect}: frame 255-to-256 phase step"))

        receipt = {
            "status": "PASS",
            "compiler": str(compiler),
            "compile_flags": ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror"],
            "full_frame_cases": len(cases),
            "pixels_cross_checked": len(cases) * host_oracle.W * host_oracle.H,
            "output_bytes": len(actual),
            "layout_checks": layout_lines,
            "control_invariants": invariants,
            "cases": case_receipts,
        }
        receipt_path = ROOT / "results" / "host-cpp-check.json"
        receipt_path.parent.mkdir(parents=True, exist_ok=True)
        receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
        print(f"PASS: {len(cases)} complete RGB565 frames, "
              f"{len(cases) * host_oracle.W * host_oracle.H:,} pixels match Python")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
