#!/usr/bin/env python3
"""Warning-clean Xtensa O2/O3 object builds; no device timing is performed."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

HERE = Path(__file__).resolve().parent
OPTICS = HERE.parents[1]
GENERATED = HERE / "generated"
BUILD = HERE / "build" / "xtensa"
CXX = Path(r"C:\Users\_\.platformio\packages\toolchain-xtensa-esp32\bin\xtensa-esp32-elf-g++.exe")
OBJDUMP = CXX.with_name("xtensa-esp32-elf-objdump.exe")
SOURCES = {
    "baseline": OPTICS / "shader_textures.cpp",
    "full_sine": GENERATED / "variant_full_sine.cpp",
    "exact_div255": GENERATED / "variant_exact_div255.cpp",
    "combined": GENERATED / "variant_combined.cpp",
    "phase_narrow": GENERATED / "variant_phase_narrow.cpp",
    "full_sine_phase_narrow": GENERATED / "variant_full_sine_phase_narrow.cpp",
    "reused_macro": GENERATED / "variant_reused_macro.cpp",
    "pruned_warp_ripple": GENERATED / "variant_pruned_warp_ripple.cpp",
    "thinfilm_turbulence_reuse": GENERATED / "variant_thinfilm_turbulence_reuse.cpp",
}


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> int:
    if not CXX.exists():
        raise SystemExit(f"Xtensa compiler not found: {CXX}")
    BUILD.mkdir(parents=True, exist_ok=True)
    rows = []
    for opt in ("O2", "O3"):
        opt_dir = BUILD / opt
        opt_dir.mkdir(exist_ok=True)
        for name, source in SOURCES.items():
            obj = opt_dir / f"{name}.o"
            log = opt_dir / f"{name}.log"
            command = [
                str(CXX), "-std=gnu++17", f"-{opt}", "-Wall", "-Wextra",
                "-Werror", "-I", str(OPTICS), "-c", str(source), "-o", str(obj),
            ]
            result = subprocess.run(command, text=True, capture_output=True)
            output = result.stdout + result.stderr
            log.write_text(output, encoding="utf-8")
            if result.returncode:
                print(output, file=sys.stderr)
                raise SystemExit(result.returncode)
            sections = {}
            if OBJDUMP.exists():
                dump = subprocess.run([str(OBJDUMP), "-h", str(obj)],
                                      check=True, text=True, capture_output=True).stdout
                for match in re.finditer(
                    r"^\s*\d+\s+(\S+)\s+([0-9a-fA-F]+)\s+",
                    dump, re.MULTILINE,
                ):
                    sections[match.group(1)] = int(match.group(2), 16)
            rows.append({
                "optimization": opt,
                "variant": name,
                "source": str(source.relative_to(HERE)) if source.is_relative_to(HERE)
                          else "production/shader_textures.cpp",
                "source_sha256": sha256(source),
                "object": str(obj.relative_to(HERE)),
                "object_bytes": obj.stat().st_size,
                "object_sha256": sha256(obj),
                "section_bytes_hex": {key: f"0x{value:x}" for key, value in sections.items()},
                "warnings": output.strip().splitlines(),
                "flags": command[1:7],
            })
    report = {
        "status": "XTENSA_O2_O3_WARNING_CLEAN",
        "target_compiler": str(CXX),
        "target_build_script_sha256": sha256(Path(__file__)),
        "toolchain_version": subprocess.run(
            [str(CXX), "--version"], check=True, text=True, capture_output=True
        ).stdout.splitlines()[0],
        "scope": (
            "Compile/object-size comparison only. These isolated source objects "
            "are not linked into firmware; no target cycle count or FPS was measured."
        ),
        "physical_speed_claim": "NOT_MEASURED",
        "builds": rows,
    }
    out = BUILD / "xtensa-build-manifest.json"
    out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    for row in rows:
        print(f'{row["optimization"]:>2} {row["variant"]:<12} '
              f'object={row["object_bytes"]}B sha256={row["object_sha256"][:16]}')
    print("manifest:", out)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except subprocess.CalledProcessError as error:
        print(error.stdout or "", end="", file=sys.stderr)
        print(error.stderr or "", end="", file=sys.stderr)
        raise SystemExit(error.returncode)
