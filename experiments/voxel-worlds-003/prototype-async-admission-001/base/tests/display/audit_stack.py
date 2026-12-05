#!/usr/bin/env python3
"""Collect scoped Xtensa stack evidence without executing or flashing firmware.

Replay a captured PlatformIO build environment with only -fstack-usage added.
The output is a per-function inventory, not a whole-program stack bound.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import re
import subprocess


ROOT = Path(__file__).resolve().parents[2]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--metadata", type=Path, required=True,
                        help="pio project metadata -e cyd --json-output-path FILE")
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--jobs", type=int, default=2)
    args = parser.parse_args()
    if not 1 <= args.jobs <= 8:
        parser.error("--jobs must be 1..8")
    metadata = json.loads(args.metadata.read_text())["cyd"]
    compiler = Path(metadata["cxx_path"])
    if not compiler.is_file() or "xtensa-esp32-elf" not in compiler.name:
        parser.error("metadata must name the installed classic ESP32 compiler")
    args.out.mkdir(parents=True, exist_ok=True)
    output = args.out.resolve()
    includes = metadata["includes"]["build"]
    # Preserve the original ordered flags, macros and include list. The added
    # option emits a compiler report; it does not instrument executable code.
    common = [str(compiler), *metadata["cxx_flags"], "-fstack-usage",
              *("-D" + value for value in metadata["defines"]),
              *("-I" + value for value in includes)]
    sources = sorted(path for folder in ("app", "display", "kernels", "kernel_scenes", "population", "platform/esp32")
                     for path in (ROOT / "src" / folder).glob("*.cpp"))
    framework_core = next(Path(path) for path in includes if path.endswith("/cores/esp32"))
    sources.append(framework_core / "main.cpp")
    tracked = set(sources)
    tracked.update((ROOT / "include").rglob("*.h"))
    tracked.update((ROOT / "src/platform/esp32").glob("*.h"))
    tracked.add(ROOT / "platformio.ini")
    tracked.add(ROOT / "tools/pio_version.py")

    def label(path):
        try:
            return str(path.relative_to(ROOT))
        except ValueError:
            return str(path)

    def hashes():
        return {label(path): digest(path) for path in sorted(tracked)}

    before = hashes()
    elf_before = digest(args.elf)

    def compile_one(item):
        index, source = item
        obj = output / f"unit-{index:02d}.o"
        command = common + ["-c", str(source), "-o", str(obj)]
        result = subprocess.run(command, cwd=ROOT, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        return {"source": label(source), "object": obj.name,
                "returncode": result.returncode, "output": result.stdout,
                "stack_file": obj.with_suffix(".su").name}

    with ThreadPoolExecutor(max_workers=args.jobs) as executor:
        results = list(executor.map(compile_one, enumerate(sources)))
    failed = [result for result in results if result["returncode"]]
    if failed:
        (output / "failed-compilation.json").write_text(json.dumps(failed, indent=2) + "\n")
        raise SystemExit("Target stack compilation failed; see failed-compilation.json")

    rows = []
    for result in results:
        for line in (output / result["stack_file"]).read_text().splitlines():
            location_function, size, qualifier = line.rsplit("\t", 2)
            rows.append({"translation_unit": result["source"],
                         "location_function": location_function,
                         "frame_bytes": int(size), "qualifier": qualifier})
    objdump = compiler.with_name("xtensa-esp32-elf-objdump")
    assembly = subprocess.check_output([str(objdump), "-d", "-C", str(args.elf)], text=True)
    (output / "firmware.asm").write_text(assembly)
    functions = []
    for block in re.split(r"(?=^[0-9a-f]+ <)", assembly, flags=re.M):
        lines = block.splitlines()
        if not lines:
            continue
        match = re.fullmatch(r"([0-9a-f]+) <(.+)>:", lines[0])
        if not match:
            continue
        entry = re.search(r"\bentry\s+a1,\s*(0x[0-9a-f]+|\d+)", block)
        # A missing ENTRY is explicitly unknown, rather than assumed zero.
        frame = int(entry[1], 0) if entry else None
        direct = sorted(set(re.findall(r"\bcall[04812]+\s+[0-9a-f]+ <([^\n]+)>", block)))
        functions.append({"address": match[1], "function": match[2],
                          "entry_frame_bytes": frame, "direct_calls": direct,
                          "indirect_call_sites": len(re.findall(r"\bcallx[04812]+\b", block))})
    stable = hashes() == before and digest(args.elf) == elf_before
    receipt = {
        "status": "COLLECTED" if stable else "SOURCE_CHANGED",
        "scope": "Per-function compiler frames and linked Xtensa ENTRY instructions; not a complete stack bound",
        "physical": "NOT-RUN", "compiler": subprocess.check_output([str(compiler), "--version"], text=True).splitlines()[0],
        "metadata_sha256": digest(args.metadata), "source_sha256": before,
        "elf_sha256": elf_before, "source_and_elf_unchanged_during_audit": stable,
        "compile_command_template": [*common, "-c", "SOURCE", "-o", "OBJECT"],
        "translation_units": results, "compiler_frames": rows,
        "linked_functions": functions,
        "limitations": ["Indirect calls need source-level resolution", "Recursion and dynamic stack need separate bounds",
                        "ROM routines, interrupt/RTOS context and library call chains are not a closed bound",
                        "Separate concurrent tasks have separate stacks", "A call-site subtotal is not measured high-water headroom"],
    }
    (output / "stack-inventory.json").write_text(json.dumps(receipt, indent=2) + "\n")
    print(f"{receipt['status']}: {len(results)} translation units, {len(rows)} compiler frames, "
          f"{len(functions)} linked functions; physical NOT-RUN")
    if not stable:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
