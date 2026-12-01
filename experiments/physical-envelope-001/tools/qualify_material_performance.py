"""Sanitized host oracles and byte-for-byte 576-frame comparison to pinned source."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
GROUPS = ("thermal", "vapour", "fluids", "wires", "signal", "nature")
SOURCES = ["src/material_dispatch.cpp", *[f"src/material_{g}.cpp" for g in GROUPS]]
BASE_SHA = "32c947c5e2af850839770aad5ac444c78c8ebe0a"

def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def source_hashes(root):
    paths = [root / "platformio.ini", *sorted((root / "src").glob("*")), root / "tools/identity.py"]
    return {p.relative_to(root).as_posix(): sha256(p) for p in paths if p.is_file()}

def run(command, cwd, log, records):
    started = time.monotonic()
    with log.open("w") as stream:
        result = subprocess.run(command, cwd=cwd, stdout=stream, stderr=subprocess.STDOUT, check=False)
    records.append({"command": [str(v) for v in command], "cwd": str(cwd), "log": log.name,
                    "exit_code": result.returncode, "wall_seconds": round(time.monotonic() - started, 6),
                    "log_sha256": sha256(log)})
    if result.returncode:
        raise RuntimeError(f"Command failed ({result.returncode}); see {log}")

def frame_hashes(directory):
    frames = sorted(directory.glob("*.rgb565le"))
    if len(frames) != 576 or any(p.stat().st_size != 153600 for p in frames):
        raise ValueError("Expected exactly 576 full 320x240 RGB565 frames")
    return {p.name: sha256(p) for p in frames}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--baseline-ref", default=BASE_SHA)
    parser.add_argument("--candidate", type=Path, default=ROOT)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    base, candidate, output = args.baseline.resolve(), args.candidate.resolve(), args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    commands = []
    result = {"schema": 1, "classification": "HOST_CORRECTNESS_ONLY", "baseline_ref": args.baseline_ref,
              "baseline_source_sha256": source_hashes(base), "candidate_source_sha256": source_hashes(candidate),
              "host": {"system": platform.platform(), "machine": platform.machine(),
                       "compiler": subprocess.check_output([args.cxx, "--version"], text=True).splitlines()[0]},
              "sanitizer_environment": {k: os.environ.get(k, "runtime default")
                                          for k in ("ASAN_OPTIONS", "UBSAN_OPTIONS")},
              "commands": commands, "status": "RUNNING", "comparisons": []}
    try:
        common = [args.cxx, "-std=c++11", "-Wall", "-Wextra", "-Werror"]
        base_dir = output / "baseline"
        base_dir.mkdir()
        base_exe = output / "baseline-gallery"
        run([*common, "-O3", *SOURCES, "tools/material_gallery.cpp", "-o", str(base_exe)],
            base, output / "baseline-build.log", commands)
        run([str(base_exe), str(base_dir)], base, output / "baseline-gallery.log", commands)
        expected = frame_hashes(base_dir)
        if (base_dir / "manifest.csv").read_bytes() != (base / "evidence/material-native-002/manifest.csv").read_bytes():
            raise ValueError("Pinned baseline does not reproduce frozen 576-frame manifest")
        for frozen in (base / "evidence/material-native-002").glob("*.rgb565le"):
            if frozen.read_bytes() != (base_dir / frozen.name).read_bytes():
                raise ValueError(f"Pinned baseline changed frozen bytes: {frozen.name}")
        (output / "baseline-frame-sha256.json").write_text(json.dumps(expected, indent=2) + "\n")
        for opt in (2, 3):
            # Host-only non-PIE; not a firmware flag.
            flags = [*common, f"-O{opt}", "-fsanitize=address,undefined",
                     "-fno-omit-frame-pointer", "-fno-pie", "-no-pie"]
            for group in GROUPS:
                name = f"{group}-O{opt}"
                exe = output / name
                run([*flags, f"src/material_{group}.cpp", f"tools/material_{group}_check.cpp",
                     "-o", str(exe)], candidate, output / f"{name}-build.log", commands)
                run([str(exe)], candidate, output / f"{name}-check.log", commands)
            exe = output / f"material_exact_luts-O{opt}"
            run([*flags, "tools/material_exact_luts_check.cpp", "-o", str(exe)], candidate,
                output / f"material_exact_luts-O{opt}-build.log", commands)
            run([str(exe)], candidate, output / f"material_exact_luts-O{opt}-check.log", commands)
            for check in ("material_selection", "material_block2"):
                exe = output / f"{check}-O{opt}"
                extra = ["src/material_block2.cpp"] if check == "material_block2" else []
                run([*flags, *SOURCES, *extra, f"tools/{check}_check.cpp", "-o", str(exe)], candidate,
                    output / f"{check}-O{opt}-build.log", commands)
                run([str(exe)], candidate, output / f"{check}-O{opt}-check.log", commands)
            frames = output / f"candidate-O{opt}"
            frames.mkdir()
            exe = output / f"gallery-O{opt}"
            run([*flags, *SOURCES, "tools/material_gallery.cpp", "-o", str(exe)], candidate,
                output / f"gallery-O{opt}-build.log", commands)
            run([str(exe), str(frames)], candidate, output / f"gallery-O{opt}.log", commands)
            actual = frame_hashes(frames)
            if set(actual) != set(expected):
                raise ValueError(f"O{opt} frame names differ from baseline")
            differing = [name for name in expected if expected[name] != actual[name]
                         or (base_dir / name).read_bytes() != (frames / name).read_bytes()]
            (output / f"candidate-O{opt}-frame-sha256.json").write_text(json.dumps(actual, indent=2) + "\n")
            result["comparisons"].append({"optimization": f"O{opt}", "frames": len(actual),
                "bytes_each": 153600, "differing_frames": differing,
                "byte_comparison": "PASS" if not differing else "FAIL"})
            if differing:
                raise ValueError(f"O{opt} changed full-quality frames: {differing}")
        result["status"] = "PASS"
    except Exception as error:
        result["status"] = "FAIL"
        result["error"] = str(error)
        raise
    finally:
        (output / "qualification.json").write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps({"status": result["status"], "comparisons": result["comparisons"]}, indent=2))

if __name__ == "__main__":
    main()
