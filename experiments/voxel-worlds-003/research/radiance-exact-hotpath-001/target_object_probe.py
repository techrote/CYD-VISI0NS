"""Compile the frozen and exact Radiance kernels with classic ESP32 GCC 8.4."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[4]
OUT = ROOT / "out/radiance-exact-hotpath-001/target-object-probe"
BIN = Path(r"C:/Users/_/.platformio/packages/toolchain-xtensa-esp32/bin")
CC = BIN / "xtensa-esp32-elf-g++.exe"
SIZE = BIN / "xtensa-esp32-elf-size.exe"
NM = BIN / "xtensa-esp32-elf-nm.exe"
OBJDUMP = BIN / "xtensa-esp32-elf-objdump.exe"
BASELINE = ROOT / "experiments/voxel-worlds-003/research/radiance-exact-hotpath-001/reference/radiance_voxel_244194ff.cpp"
SOURCE = ROOT / "src/population/radiance_voxel.cpp"
VARIANTS = {
    "baseline": [],
    "hotpath": ["-DVISIONS_RADIANCE_EXACT_HOTPATH=1"],
    "map_only": ["-DVISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP=1"],
    "combined": ["-DVISIONS_RADIANCE_EXACT_HOTPATH=1", "-DVISIONS_RADIANCE_EXACT_RECONSTRUCT_MAP=1"],
}


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run(args: list[str], output: Path) -> str:
    result = subprocess.run(args, cwd=ROOT, text=True, capture_output=True)
    output.write_text(result.stdout + result.stderr, encoding="utf-8")
    if result.returncode:
        raise RuntimeError(f"command failed ({result.returncode}): {args!r}\n{result.stderr}")
    return result.stdout


def method_sizes(nm_text: str) -> dict[str, int]:
    found = {}
    for line in nm_text.splitlines():
        match = re.match(r"\s*[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+\w\s+.*Radiance::(prepare|columns)\(", line)
        if match:
            found[match.group(2)] = int(match.group(1), 16)
    return found


def section_sizes(size_text: str) -> dict[str, int]:
    result = {}
    for line in size_text.splitlines():
        match = re.match(r"(\.(?:text|rodata)\.[^\s]+)\s+(\d+)", line)
        if match:
            result[match.group(1)] = int(match.group(2))
    return result


def stack_sizes(text: str) -> dict[str, int]:
    result = {}
    for line in text.splitlines():
        if "Radiance::prepare()" in line:
            result["prepare"] = int(line.split("\t")[1].split()[0])
        if "Radiance::columns(" in line:
            result["columns"] = int(line.split("\t")[1].split()[0])
    return result


def main() -> None:
    if sha256(BASELINE) != "a7513564e3c40fe259e616ce5715c81636f8e5b4e3082bb04e7401ed20cfdbA8".lower():
        raise RuntimeError("frozen 244194ff source hash changed")
    if not CC.is_file():
        raise FileNotFoundError(CC)
    OUT.mkdir(parents=True, exist_ok=True)
    results = []
    compiler = subprocess.check_output([str(CC), "--version"], text=True)
    common = [
        "-std=gnu++17", "-mlongcalls", "-mtext-section-literals", "-fno-exceptions", "-fno-rtti",
        "-fno-threadsafe-statics", "-fno-use-cxa-atexit", "-ffunction-sections", "-fdata-sections",
        "-fstack-usage", "-MD", "-DARDUINO=10819", "-DARDUINO_ARCH_ESP32=1",
        "-DVISIONS_PR_SCENES_028_036=1", "-I", str(ROOT / "include"),
    ]
    for variant, defines in VARIANTS.items():
        source = BASELINE if variant == "baseline" else SOURCE
        variant_dir = OUT / variant
        variant_dir.mkdir(exist_ok=True)
        for opt in ("O2", "O3"):
            stem = f"radiance-{opt}"
            obj = variant_dir / f"{stem}.o"
            command = [str(CC), *common, f"-{opt}", *defines, "-c", str(source), "-o", str(obj)]
            run(command, variant_dir / f"{stem}-compile.log")
            size_text = run([str(SIZE), "-A", str(obj)], variant_dir / f"{stem}-size.txt")
            nm_text = run([str(NM), "-S", "--size-sort", "-C", str(obj)], variant_dir / f"{stem}-nm.txt")
            run([str(OBJDUMP), "-drC", str(obj)], variant_dir / f"{stem}-disasm.txt")
            su = obj.with_suffix(".su")
            sizes = section_sizes(size_text)
            results.append({
                "variant": variant,
                "optimization": opt,
                "source_sha256": sha256(source),
                "object_sha256": sha256(obj),
                "object_bytes": obj.stat().st_size,
                "method_text_bytes": method_sizes(nm_text),
                "text_section_bytes": sum(n for key, n in sizes.items() if key.startswith(".text.")),
                "rodata_section_bytes": sum(n for key, n in sizes.items() if key.startswith(".rodata.")),
                "stack_bytes": stack_sizes(su.read_text(encoding="utf-8")),
                "artifacts": {"object": str(obj.relative_to(ROOT)), "size": str((variant_dir / f"{stem}-size.txt").relative_to(ROOT)),
                              "disassembly": str((variant_dir / f"{stem}-disasm.txt").relative_to(ROOT)),
                              "stack_usage": str(su.relative_to(ROOT))},
                "command": command,
            })
    receipt = {
        "scope": "Classic ESP32 GCC 8.4 translation-unit object audit; no linked IRAM map, board execution, or FPS claim",
        "compiler": compiler,
        "compiler_sha256": sha256(CC),
        "baseline_source": str(BASELINE.relative_to(ROOT)),
        "baseline_source_sha256": sha256(BASELINE),
        "candidate_source": str(SOURCE.relative_to(ROOT)),
        "candidate_source_sha256": sha256(SOURCE),
        "results": results,
    }
    (OUT / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    for item in results:
        print(item["variant"], item["optimization"], item["method_text_bytes"],
              "text", item["text_section_bytes"], "rodata", item["rodata_section_bytes"],
              "stack", item["stack_bytes"])


if __name__ == "__main__":
    main()
