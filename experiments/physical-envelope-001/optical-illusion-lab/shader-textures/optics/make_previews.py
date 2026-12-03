#!/usr/bin/env python3
"""Compile C++ on the host, compare an independent Python oracle, emit previews."""

from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile

import host_oracle as oracle


ROOT = Path(__file__).resolve().parent
PREVIEWS = ROOT / "previews"
REFERENCES = ROOT / "references"
SOURCES = (ROOT / "shader_textures.h", ROOT / "shader_textures.cpp",
           ROOT / "host_check.cpp", ROOT / "host_oracle.py",
           ROOT / "make_previews.py")


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def compiler_command() -> list[str]:
    raw = os.environ.get("CXX")
    if raw:
        direct = Path(raw.strip('"'))
        if direct.is_file():
            return [str(direct)]
        return shlex.split(raw, posix=os.name != "nt")
    for candidate in ("clang++", "g++", "c++"):
        path = shutil.which(candidate)
        if path:
            return [path]
    raise RuntimeError("Set CXX to a host C++11 compiler, such as clang++")


def main() -> int:
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-only", action="store_true",
                        help="run C++/oracle checks and write raw references without PNG previews")
    args = parser.parse_args()
    oracle_checks = oracle.verify_oracle()
    compiler = compiler_command()
    PREVIEWS.mkdir(exist_ok=True)
    REFERENCES.mkdir(exist_ok=True)
    results = []
    with tempfile.TemporaryDirectory(prefix="shader-optics-") as tmp:
        temp = Path(tmp)
        cpp_frames = temp / "cpp"
        cpp_frames.mkdir()
        executable = temp / "host_check.exe"
        command = compiler + [
            "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
            str(ROOT / "shader_textures.cpp"), str(ROOT / "host_check.cpp"),
            "-o", str(executable),
        ]
        build = subprocess.run(command, capture_output=True, text=True)
        if build.returncode:
            raise RuntimeError("C++ host build failed:\n" + build.stdout + build.stderr)
        print("CXX_BUILD,PASS," + " ".join(command), flush=True)
        run = subprocess.run([str(executable), str(cpp_frames)],
                             capture_output=True, text=True)
        if run.returncode:
            raise RuntimeError("C++ renderer failed:\n" + run.stdout + run.stderr)
        print(run.stdout, end="", flush=True)

        for name, effect, frame, amount, hue, speed in oracle.CASES:
            pixels = oracle.render(effect, frame, amount, hue, speed)
            reference = oracle.little_endian(pixels)
            cpp_path = cpp_frames / f"{name}.rgb565le"
            cpp = cpp_path.read_bytes()
            if len(cpp) != oracle.WIDTH * oracle.HEIGHT * 2 or cpp != reference:
                mismatch = next((i for i, (a, b) in enumerate(zip(cpp, reference)) if a != b), -1)
                raise AssertionError(f"C++/Python mismatch for {name} at byte {mismatch}")

            raw_path = REFERENCES / f"{name}.rgb565le"
            raw_path.write_bytes(reference)
            png_hash = None
            if not args.check_only:
                # Pillow is only needed for preview conversion, never for the
                # C++/oracle equivalence or control-contract checks.
                from PIL import Image
                image = Image.new("RGB", (oracle.WIDTH, oracle.HEIGHT))
                image.putdata([oracle.rgb565_to_rgb(pixel) for pixel in pixels])
                png_path = PREVIEWS / f"{name}.png"
                image.save(png_path)
                png_hash = sha256(png_path)
            results.append({
                "name": name,
                "effect": effect,
                "size": [oracle.WIDTH, oracle.HEIGHT],
                "frame": frame,
                "amount": amount,
                "hue": hue,
                "speed": speed,
                "rgb565le_sha256": hashlib.sha256(reference).hexdigest(),
                "png_sha256": png_hash,
            })

    manifest = {
        "status": "HOST_ORACLE_AND_CPP_MATCH_PASS",
        "classification": "native-sized host reference images; not LCD captures",
        "preview_images_generated": not args.check_only,
        "oracle_control_checks": oracle_checks,
        "compiler": compiler,
        "flags": ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror"],
        "source_sha256": {path.name: sha256(path) for path in SOURCES},
        "frames": results,
    }
    (PREVIEWS / "manifest.json").write_text(
        json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"PASS,{len(results)} C++/oracle comparisons; 320x240 previews in {PREVIEWS}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
