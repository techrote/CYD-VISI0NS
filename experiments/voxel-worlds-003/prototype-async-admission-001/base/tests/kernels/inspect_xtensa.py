#!/usr/bin/env python3
"""Record classic Xtensa compiler observations; never report them as timings."""
from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--elf", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    compiler = args.compiler.resolve()
    flags = ["-std=gnu++17", "-O2", "-fno-fast-math", "-ffp-contract=off", "-fverbose-asm", "-Iinclude", "-S"]
    sources = ["src/kernels/math.cpp", "tests/kernels/codegen_probes.cpp"]
    sections = []
    with tempfile.TemporaryDirectory(prefix="visions-xtensa-") as temporary:
        for source in sources:
            assembly = Path(temporary) / (Path(source).stem + ".s")
            subprocess.run([str(compiler), *flags, source, "-o", str(assembly)], cwd=root, check=True)
            sections.append(assembly.read_text())
    text = "\n".join(sections)
    named = ("sineLineReference", "sineLineLookup", "sineLineBranchless", "sineLineUnrolled", "decay565Reference", "decay565Packed", "blend565Packed", "blend565", "lifePacked32", "advectAoS", "advectSoA", "visions_probe_bilinear_scalar", "visions_probe_bilinear_cached")
    functions = []
    active = None
    operations: list[tuple[str, str]] = []
    for line in text.splitlines():
        function = re.match(r"\s*\.type\s+(\S+),\s*@function", line)
        if function:
            symbol = function.group(1)
            active = next((name for name in named if name in symbol), None)
            operations = []
        if active and re.match(r"\s*\.size\s+", line):
            counts = Counter(operation for operation, _ in operations)
            functions.append({
                "name": active, "symbol": symbol,
                "static_function_instruction_count": len(operations),
                "mnemonics": dict(sorted(counts.items())),
                "calls": [operands for operation, operands in operations if operation.startswith("call")],
                "scope": "entire emitted function including branches, tails, entry and return; not cycles",
            })
            active = None
        if active:
            instruction = re.match(r"\s+([a-z][a-z0-9.]*)\s*([^#]*)", line)
            if instruction:
                operations.append((instruction.group(1), instruction.group(2).strip()))
    if {function["name"] for function in functions} != set(named):
        raise RuntimeError("Compiler output did not contain every expected function")
    source_paths = [Path(source) for source in sources] + [Path("include/visions/kernels/math.h"), Path("src/kernels/sine_table.cpp")]
    receipt = {
        "scope": "CLASSIC_ESP32_COMPILER_ONLY", "physical_timing": "NOT-RUN",
        "compiler": subprocess.check_output([str(compiler), "--version"], text=True).splitlines()[0],
        "compiler_executable_sha256": digest(compiler),
        "commands": [["xtensa-esp32-elf-g++", *flags, source, "-o", Path(source).stem + ".s"] for source in sources],
        "source_sha256": {str(path): digest(root / path) for path in source_paths},
        "assembly_note": "Temporary verbose assembly includes installation-dependent paths; reproduce using the recorded command.",
        "functions": functions,
    }
    if args.elf:
        elf = args.elf.resolve()
        objdump = compiler.with_name("xtensa-esp32-elf-objdump" + (".exe" if compiler.suffix.lower() == ".exe" else ""))
        symbols = subprocess.check_output([str(objdump), "-t", str(elf)], text=True)
        matches = [line.strip() for line in symbols.splitlines() if "sineTable" in line]
        receipt["optional_linked_table_observation"] = {
            "elf_sha256": digest(elf), "matching_symbol_lines": matches,
            "scope": "this ELF only; independent of the standalone assembly compilation above",
        }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(receipt, indent=2) + "\n")


if __name__ == "__main__":
    main()
