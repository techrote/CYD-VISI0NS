#!/usr/bin/env python3
"""Cross-check optional approximate fields and generate native temporal previews."""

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

sys.path.insert(0, str(ROOT))
import approx_oracle

ROI = (23, 29, 73, 41)
TEMPORAL_FRAMES = (0, 4, 8, 12)
CONTROLS = {"strength": 220, "speed": 3, "hue": 19, "phase": 37}
EFFECT_LABELS = {
    "pool_caustics": "two-wave",
    "turbulent_marble": "no-cloud",
}


def png_from_words(words: list[int], path: Path) -> None:
    from PIL import Image
    rgb = bytearray()
    for word in words:
        rgb.extend((((word >> 11) & 31) * 255 // 31,
                    ((word >> 5) & 63) * 255 // 63,
                    (word & 31) * 255 // 31))
    Image.frombytes("RGB", (host_oracle.W, host_oracle.H), bytes(rgb)).save(path)


def decode_words(data: bytes) -> list[int]:
    return [data[i] | (data[i + 1] << 8) for i in range(0, len(data), 2)]


def rgb_error(reference: bytes, candidate: bytes) -> dict[str, float | int]:
    ref_words, cand_words = decode_words(reference), decode_words(candidate)
    channel_error = 0
    max_channel_error = 0
    changed_pixels = 0
    for left, right in zip(ref_words, cand_words):
        lr = ((left >> 11) & 31) * 255 // 31
        lg = ((left >> 5) & 63) * 255 // 63
        lb = (left & 31) * 255 // 31
        rr = ((right >> 11) & 31) * 255 // 31
        rg = ((right >> 5) & 63) * 255 // 63
        rb = (right & 31) * 255 // 31
        errors = (abs(lr - rr), abs(lg - rg), abs(lb - rb))
        channel_error += sum(errors)
        max_channel_error = max(max_channel_error, *errors)
        changed_pixels += left != right
    channels = len(ref_words) * 3
    return {"mean_absolute_rgb_error": channel_error / channels,
            "max_absolute_channel_error": max_channel_error,
            "changed_pixel_fraction": changed_pixels / len(ref_words)}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", default=os.environ.get("CXX"))
    args = parser.parse_args()
    compiler = args.compiler or shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        raise SystemExit("Supply --compiler or set CXX to a native C++ compiler")
    try:
        from PIL import Image
    except ImportError as exc:
        raise SystemExit("Pillow is required for previews: python -m pip install pillow") from exc

    cases = host_oracle.cross_language_cases()
    previews = ROOT / "previews"
    previews.mkdir(parents=True, exist_ok=True)
    frame_size = host_oracle.W * host_oracle.H * 2
    roi_size = ROI[2] * ROI[3] * 2
    quality = {}
    with tempfile.TemporaryDirectory(prefix="caustic-approx-") as temp_name:
        temp = Path(temp_name)
        output_dir = temp / "outputs"
        output_dir.mkdir()
        exe = temp / "compare-approx.exe"
        command = [str(compiler), "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                   "-I", str(PACK / "src"), "-I", str(ROOT / "src"),
                   str(ROOT / "src" / "approx_candidates.cpp"),
                   str(ROOT / "tools" / "compare_approx.cpp"), "-o", str(exe)]
        subprocess.run(command, cwd=ROOT, check=True)
        run = subprocess.run([str(exe), str(output_dir)], cwd=ROOT,
                             capture_output=True, text=True, check=True)
        print(run.stdout, end="")
        pass_lines = [line for line in run.stdout.splitlines()
                      if line.startswith("PASS,effect=")]
        if len(pass_lines) != len(host_oracle.EFFECTS):
            raise AssertionError("C++ harness did not report each approximate effect")

        result_effects = []
        for effect in host_oracle.EFFECTS:
            effect_cases = [case for case in cases if case[0] == effect]
            candidate_full = (output_dir / f"{effect}-full.rgb565le").read_bytes()
            candidate_roi = (output_dir / f"{effect}-roi.rgb565le").read_bytes()
            if len(candidate_full) != len(effect_cases) * frame_size:
                raise AssertionError(f"{effect}: wrong full-frame byte count")
            if len(candidate_roi) != len(effect_cases) * roi_size:
                raise AssertionError(f"{effect}: wrong ROI byte count")
            full_hash = hashlib.sha256()
            roi_hash = hashlib.sha256()
            cursor_full = cursor_roi = 0
            frame_errors = []
            for _, name, frame, controls in effect_cases:
                reference = host_oracle.frame_bytes(host_oracle.render_rect(
                    effect, controls, frame, 0, 0, host_oracle.W, host_oracle.H))
                expected = host_oracle.frame_bytes(approx_oracle.render_rect(
                    effect, controls, frame, 0, 0, host_oracle.W, host_oracle.H))
                got = candidate_full[cursor_full:cursor_full + frame_size]
                if got != expected:
                    first = next(i for i, (a, b) in enumerate(zip(got, expected)) if a != b)
                    raise AssertionError(f"{effect}/{name}: C++/Python approximate mismatch at {first}")
                full_hash.update(got)
                frame_errors.append({"case": name, **rgb_error(reference, got)})
                expected_roi = host_oracle.frame_bytes(approx_oracle.render_rect(
                    effect, controls, frame, *ROI))
                got_roi = candidate_roi[cursor_roi:cursor_roi + roi_size]
                if got_roi != expected_roi:
                    first = next(i for i, (a, b) in enumerate(zip(got_roi, expected_roi)) if a != b)
                    raise AssertionError(f"{effect}/{name}: C++/Python ROI mismatch at {first}")
                roi_hash.update(got_roi)
                cursor_full += frame_size
                cursor_roi += roi_size

            sample_hashes = []
            temporal_change_pixels = []
            baseline_temporal_change_pixels = []
            previous = None
            previous_baseline = None
            baseline_samples = []
            approx_samples = []
            for frame in TEMPORAL_FRAMES:
                path = output_dir / f"{effect}-frame-{frame:02d}.rgb565le"
                actual = path.read_bytes()
                expected = host_oracle.frame_bytes(approx_oracle.render_rect(
                    effect, CONTROLS, frame, 0, 0, host_oracle.W, host_oracle.H))
                if actual != expected:
                    raise AssertionError(f"{effect}/frame{frame}: C++/Python preview mismatch")
                baseline = host_oracle.frame_bytes(host_oracle.render_rect(
                    effect, CONTROLS, frame, 0, 0, host_oracle.W, host_oracle.H))
                label = EFFECT_LABELS[effect]
                png_from_words(host_oracle.render_rect(
                    effect, CONTROLS, frame, 0, 0, host_oracle.W, host_oracle.H),
                    previews / f"{effect}-frame-{frame:02d}-baseline.png")
                png_from_words(decode_words(actual),
                    previews / f"{effect}-frame-{frame:02d}-{label}.png")
                baseline_samples.append(Image.open(
                    previews / f"{effect}-frame-{frame:02d}-baseline.png").convert("RGB"))
                approx_samples.append(Image.open(
                    previews / f"{effect}-frame-{frame:02d}-{label}.png").convert("RGB"))
                sample_hashes.append(hashlib.sha256(actual).hexdigest())
                if previous is not None:
                    left, right = decode_words(previous), decode_words(actual)
                    temporal_change_pixels.append(sum(a != b for a, b in zip(left, right)))
                    base_left, base_right = decode_words(previous_baseline), decode_words(baseline)
                    baseline_temporal_change_pixels.append(
                        sum(a != b for a, b in zip(base_left, base_right)))
                previous = actual
                previous_baseline = baseline

            panel = Image.new("RGB", (host_oracle.W * 2, host_oracle.H * len(TEMPORAL_FRAMES)))
            for index, (base_image, approx_image) in enumerate(zip(baseline_samples, approx_samples)):
                panel.paste(base_image, (0, index * host_oracle.H))
                panel.paste(approx_image, (host_oracle.W, index * host_oracle.H))
            panel.save(previews / f"{effect}-temporal-comparison.png")
            if len(set(sample_hashes)) != len(TEMPORAL_FRAMES):
                raise AssertionError(f"{effect}: temporal samples are not all distinct")
            quality[effect] = {
                "formula": EFFECT_LABELS[effect],
                "host_case_count": len(effect_cases),
                "host_full_frame_oracle_equality": True,
                "host_roi_oracle_equality": True,
                "full_stream_sha256": full_hash.hexdigest(),
                "roi_stream_sha256": roi_hash.hexdigest(),
                "frame_errors_vs_baseline": frame_errors,
                "temporal_frames": list(TEMPORAL_FRAMES),
                "temporal_distinct_frames": len(set(sample_hashes)),
                "temporal_changed_pixels_between_samples": temporal_change_pixels,
                "baseline_temporal_changed_pixels_between_samples": baseline_temporal_change_pixels,
                "temporal_sample_sha256": sample_hashes,
                "preview_panel": f"previews/{effect}-temporal-comparison.png",
            }

    receipt = {
        "status": "PASS_HOST_ONLY_VISUAL_ACCEPTANCE_PENDING",
        "scope": "experimental approximations; baseline renderer untouched; no hardware",
        "compiler": str(compiler),
        "compile_flags": ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror"],
        "native_resolution": [host_oracle.W, host_oracle.H],
        "roi": {"x": ROI[0], "y": ROI[1], "width": ROI[2], "height": ROI[3]},
        "controls": CONTROLS,
        "effects": quality,
    }
    results = ROOT / "results"
    results.mkdir(parents=True, exist_ok=True)
    receipt_path = results / "approx-check.json"
    receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"status": receipt["status"], "receipt": receipt_path.as_posix(),
                      "effects": {key: {"formula": row["formula"],
                                        "temporal_distinct_frames": row["temporal_distinct_frames"],
                                        "frame_errors_vs_baseline": row["frame_errors_vs_baseline"]}
                                  for key, row in quality.items()}}, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
