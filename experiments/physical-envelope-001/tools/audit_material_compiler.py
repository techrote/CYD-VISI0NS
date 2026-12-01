"""Summarize observed target compiler commands from a retained verbose PIO log.

This parses build evidence; it neither changes flags nor opens a board.
"""

import argparse
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import re
import shlex


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    raw = args.log.read_bytes()
    records = defaultdict(list)
    for line in raw.decode("utf-8", errors="strict").splitlines():
        if "xtensa-esp32-elf-g++ " not in line and "xtensa-esp32-elf-gcc " not in line:
            continue
        tokens = shlex.split(line)
        if "-o" not in tokens:
            continue
        output = tokens[tokens.index("-o") + 1]
        environment = re.search(r"\.pio/build/([^/]+)/", output)
        if not environment:
            continue
        compile_step = "-c" in tokens
        if not compile_step and not output.endswith(".elf"):
            continue
        if not compile_step:
            category = "link"
        elif "/src/" in output:
            category = "project"
        elif "LovyanGFX" in output:
            category = "LovyanGFX"
        elif "FrameworkArduino" in output:
            category = "Arduino"
        else:
            category = "other_library"
        optimization = [t for t in tokens if re.fullmatch(r"-O(?:[0-3sg]|fast)", t)]
        lto = [t for t in tokens if t == "-fno-lto" or t.startswith("-flto")]
        target = [t for t in tokens if t.startswith(("-m", "-std=", "-DF_CPU=", "-DARDUINO_ARCH_", "-DESP32"))]
        behavior = [t for t in tokens if t.startswith("-f") and t not in lto]
        records[environment.group(1)].append({
            "category": category, "output": output,
            "command_sha256": digest(line.encode()), "optimization_flags_in_order": optimization,
            "effective_optimization": optimization[-1] if optimization else None,
            "lto_flags_in_order": lto, "target_flags": target, "behavior_flags": behavior,
        })
    if not records or any(not any(r["category"] == "link" for r in values) for values in records.values()):
        raise ValueError("Log lacks complete target compile/link evidence")
    summary = {}
    for environment, values in records.items():
        summary[environment] = {}
        for category in sorted({r["category"] for r in values}):
            group = [r for r in values if r["category"] == category]
            summary[environment][category] = {
                "commands": len(group),
                "effective_optimizations": sorted({r["effective_optimization"] for r in group if r["effective_optimization"]}),
                "lto_sequences": sorted({tuple(r["lto_flags_in_order"]) for r in group}),
                "target_flag_sets": sorted({tuple(r["target_flags"]) for r in group}),
            }
    document = {"schema": 1, "classification": "Observed verbose target compiler/link commands, not a speed measurement",
                "log_name": args.log.name, "log_sha256": digest(raw),
                "summary": summary, "commands": records}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(document, indent=2) + "\n")
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    main()
