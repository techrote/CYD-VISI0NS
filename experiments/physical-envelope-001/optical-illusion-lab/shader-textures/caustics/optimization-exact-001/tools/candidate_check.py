#!/usr/bin/env python3
"""Check isolated exact-output candidates against C++ baseline and Python oracle."""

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
PACK = ROOT.parent
sys.path.insert(0, str(PACK))
import host_oracle

VARIANTS = ("palette_map", "row_hoisted", "row_mapped")
ROI = (23, 29, 73, 41)


def expected_files(effect: str, name: str, frame: int,
                   controls: dict[str, int]) -> tuple[bytes, bytes]:
    full = host_oracle.frame_bytes(host_oracle.render_rect(
        effect, controls, frame, 0, 0, host_oracle.W, host_oracle.H))
    roi = host_oracle.frame_bytes(host_oracle.render_rect(
        effect, controls, frame, *ROI))
    return full, roi


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("CXX"))
    args = parser.parse_args()
    compiler = args.compiler or shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        raise SystemExit("Supply --compiler or set CXX to a native C++ compiler")

    cases = host_oracle.cross_language_cases()
    frame_bytes = host_oracle.W * host_oracle.H * 2
    roi_bytes = ROI[2] * ROI[3] * 2
    with tempfile.TemporaryDirectory(prefix="caustic-exact-") as tmp:
        temp = Path(tmp)
        out_dir = temp / "out"
        out_dir.mkdir()
        exe = temp / "compare-candidates.exe"
        command = [str(compiler), "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                   "-I", str(PACK / "src"), "-I", str(ROOT / "src"),
                   str(PACK / "src" / "shader_textures.cpp"),
                   str(ROOT / "src" / "exact_candidates.cpp"),
                   str(ROOT / "tools" / "compare_candidates.cpp"),
                   "-o", str(exe)]
        subprocess.run(command, cwd=ROOT, check=True)
        run = subprocess.run([str(exe), str(out_dir)], cwd=ROOT,
                             capture_output=True, text=True, check=True)
        print(run.stdout, end="")
        pass_lines = [line for line in run.stdout.splitlines()
                      if line.startswith("PASS,variant=")]
        if len(pass_lines) != len(VARIANTS):
            raise AssertionError("C++ harness did not report every candidate")

        candidate_receipts = []
        for variant in VARIANTS:
            actual_full = (out_dir / f"{variant}-full.rgb565le").read_bytes()
            actual_roi = (out_dir / f"{variant}-roi.rgb565le").read_bytes()
            if len(actual_full) != len(cases) * frame_bytes:
                raise AssertionError(f"{variant}: incorrect full-frame byte count")
            if len(actual_roi) != len(cases) * roi_bytes:
                raise AssertionError(f"{variant}: incorrect ROI byte count")
            cursor_full = cursor_roi = 0
            full_hash = hashlib.sha256()
            roi_hash = hashlib.sha256()
            for effect, name, frame, controls in cases:
                expected_full, expected_roi = expected_files(effect, name, frame, controls)
                got_full = actual_full[cursor_full:cursor_full + frame_bytes]
                got_roi = actual_roi[cursor_roi:cursor_roi + roi_bytes]
                if got_full != expected_full:
                    first = next(i for i, (a, b) in enumerate(zip(got_full, expected_full))
                                 if a != b)
                    raise AssertionError(f"{variant}/{effect}/{name}: full mismatch at byte {first}")
                if got_roi != expected_roi:
                    first = next(i for i, (a, b) in enumerate(zip(got_roi, expected_roi))
                                 if a != b)
                    raise AssertionError(f"{variant}/{effect}/{name}: ROI mismatch at byte {first}")
                cursor_full += frame_bytes
                cursor_roi += roi_bytes
                full_hash.update(got_full)
                roi_hash.update(got_roi)
            candidate_receipts.append({
                "candidate": variant,
                "status": "PASS",
                "complete_frames": len(cases),
                "roi_cases": len(cases),
                "stitched_strip_renders": len(cases) * (host_oracle.H // 16),
                "full_output_bytes": len(actual_full),
                "roi_output_bytes": len(actual_roi),
                "full_stream_sha256": full_hash.hexdigest(),
                "roi_stream_sha256": roi_hash.hexdigest(),
                "cpp_baseline_equality": True,
                "python_oracle_equality": True,
            })
        receipt = {
            "status": "PASS",
            "scope": "isolated host comparison; no firmware or hardware changes",
            "compiler": str(compiler),
            "compile_flags": ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror"],
            "effects": list(host_oracle.EFFECTS),
            "cases": len(cases),
            "pixels_per_full_frame_case": host_oracle.W * host_oracle.H,
            "roi": {"x": ROI[0], "y": ROI[1], "width": ROI[2], "height": ROI[3]},
            "control_cases": [
                "speed clamp 9 and upper-bound 8", "hue 0 and 255",
                "strength 0 and 255", "base phase carry 255 to 0",
                "speed zero at frame 0 and UINT32_MAX", "frame 255 to 256",
                "UINT32_MAX frame at speed 8",
            ],
            "candidates": candidate_receipts,
        }
        results = ROOT / "results"
        results.mkdir(parents=True, exist_ok=True)
        receipt_path = results / "candidate-check.json"
        receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
        print(f"PASS: {len(VARIANTS)} candidates matched C++ baseline and Python oracle "
              f"for {len(cases)} full frames plus {len(cases)} nonzero-origin ROIs each")
        print(f"Receipt: {receipt_path}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
