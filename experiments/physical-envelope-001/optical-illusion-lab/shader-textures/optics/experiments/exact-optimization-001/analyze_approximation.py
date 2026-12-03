#!/usr/bin/env python3
"""Render native temporal comparisons for optional quality-tradeoff kernels."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
OPTICS = HERE.parents[1]
GENERATED = HERE / "generated"
BUILD = HERE / "build" / "approx"
FRAMES_DIR = BUILD / "frames"
PREVIEWS = BUILD / "previews"
CLANG = Path(r"C:\Program Files\LLVM\bin\clang++.exe")
SOURCES = [
    OPTICS / "shader_textures.cpp",
    HERE / "approx_dump.cpp",
    GENERATED / "variant_reused_macro.cpp",
    GENERATED / "variant_pruned_warp_ripple.cpp",
    GENERATED / "variant_thinfilm_turbulence_reuse.cpp",
]
KERNELS = ("reference", "reused", "pruned", "reuse5")
sys.path.insert(0, str(OPTICS))
import host_oracle as oracle


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def build_and_dump() -> None:
    BUILD.mkdir(parents=True, exist_ok=True)
    FRAMES_DIR.mkdir(exist_ok=True)
    exe = BUILD / "approx_dump.exe"
    command = [
        str(CLANG), "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
        "-I", str(OPTICS), *map(str, SOURCES), "-o", str(exe),
    ]
    result = subprocess.run(command, check=True, text=True, capture_output=True)
    (BUILD / "compile.log").write_text(
        result.stdout + result.stderr, encoding="utf-8")
    dump = subprocess.run([str(exe), str(FRAMES_DIR)], check=True, text=True,
                          capture_output=True)
    (BUILD / "dump.log").write_text(dump.stdout + dump.stderr, encoding="utf-8")


def rgb(raw: bytes) -> list[tuple[int, int, int]]:
    words = (raw[i] | (raw[i + 1] << 8) for i in range(0, len(raw), 2))
    return [oracle.rgb565_to_rgb(word) for word in words]


def main() -> int:
    build_and_dump()
    try:
        from PIL import Image
    except ImportError as error:
        raise SystemExit("Pillow is required only for optional native PNG previews") from error
    PREVIEWS.mkdir(exist_ok=True)
    frames = (0, 1, 2, 3, 4, 64, 128, 192)
    scenes = ("liquid-crystal", "thin-film-moire")
    records = []
    temporal_records = []
    for scene in scenes:
        previous: dict[str, list[tuple[int, int, int]]] = {}
        for frame in frames:
            current = {}
            for kernel in KERNELS:
                name = f"{kernel}-{scene}-f{frame}.rgb565le"
                raw = (FRAMES_DIR / name).read_bytes()
                expected_bytes = oracle.WIDTH * oracle.HEIGHT * 2
                if len(raw) != expected_bytes:
                    raise AssertionError(f"wrong size: {name}")
                pixels = rgb(raw)
                current[kernel] = pixels
                image = Image.new("RGB", (oracle.WIDTH, oracle.HEIGHT))
                image.putdata(pixels)
                png = PREVIEWS / f"{kernel}-{scene}-f{frame}.png"
                image.save(png)
                records.append({
                    "scene": scene, "frame": frame, "kernel": kernel,
                    "rgb565le": name, "rgb565le_sha256": sha256(raw),
                    "png": png.name, "png_sha256": sha256(png.read_bytes()),
                    "unique_rgb888_colors": len(set(pixels)),
                })
            reference = current["reference"]
            for kernel in ("reused", "pruned", "reuse5"):
                alt = current[kernel]
                channel_diffs = [
                    abs(a[channel] - b[channel])
                    for a, b in zip(reference, alt) for channel in range(3)
                ]
                sorted_diffs = sorted(channel_diffs)
                records.append({
                    "scene": scene, "frame": frame,
                    "kernel": f"{kernel}_vs_reference",
                    "pixel_exact_fraction": sum(a == b for a, b in
                                                zip(reference, alt)) / len(reference),
                    "mean_abs_rgb_channel_delta":
                        sum(channel_diffs) / len(channel_diffs),
                    "p95_abs_rgb_channel_delta":
                        sorted_diffs[int(.95 * (len(sorted_diffs) - 1))],
                    "max_abs_rgb_channel_delta": max(channel_diffs),
                })
            for kernel in KERNELS:
                if kernel in previous:
                    changed = sum(a != b for a, b in
                                  zip(previous[kernel], current[kernel]))
                    channel_diffs = [
                        abs(a[channel] - b[channel])
                        for a, b in zip(previous[kernel], current[kernel])
                        for channel in range(3)
                    ]
                    temporal_records.append({
                        "scene": scene, "kernel": kernel,
                        "from_frame": frames[frames.index(frame) - 1],
                        "to_frame": frame,
                        "changed_pixel_fraction": changed / len(current[kernel]),
                        "mean_abs_rgb_channel_delta":
                            sum(channel_diffs) / len(channel_diffs),
                    })
                previous[kernel] = current[kernel]
    report = {
        "status": "APPROXIMATION_PREVIEWS_AND_TEMPORAL_METRICS_READY",
        "renderers": {
            "reused": "Replace each independent macro sine with a mean of existing fields.",
            "pruned": (
                "Derive LCD warp from existing a/b fields and reuse thin-film "
                "turbulence as ripple, retaining each independent macro sine."
            ),
            "reuse5": (
                "For thin-film, reuse turbulence as bend and ripple while retaining a/b, beat, and macro; five sine lookups per pixel."
            ),
        },
        "visual_acceptance": "NOT_REVIEWED",
        "physical_speed_claim": "NOT_MEASURED",
        "native_size": [oracle.WIDTH, oracle.HEIGHT],
        "controls": {"amount": 220, "hue": 168, "speed": 4},
        "frames": list(frames),
        "frame_artifacts": records,
        "temporal_activity": temporal_records,
        "source_sha256": {
            str(path.relative_to(OPTICS)): sha256(path.read_bytes())
            for path in [OPTICS / "shader_textures.cpp", *SOURCES[1:],
                         Path(__file__)]
        },
        "notes": (
            "RGB channel differences and pixel-change fractions are visual diagnostics, "
            "not perceptual scores or evidence of acceptable quality. No timing is included."
        ),
    }
    path = BUILD / "approximation-report.json"
    path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("Wrote 16 native temporal frames per kernel, including adjacent-frame steps.")
    print("report:", path)
    print("previews:", PREVIEWS)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except subprocess.CalledProcessError as error:
        print(error.stdout or "", end="", file=sys.stderr)
        print(error.stderr or "", end="", file=sys.stderr)
        raise SystemExit(error.returncode)
