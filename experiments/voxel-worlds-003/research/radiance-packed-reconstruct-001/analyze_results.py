from __future__ import annotations

import json
import re
from pathlib import Path
from statistics import median


ROOT = Path(__file__).resolve().parent
KERNELS = [
    "probe_reference",
    "probe_packed_separable",
    "probe_scalar_direct_inline",
    "probe_packed_direct_inline",
    "probe_scalar_direct_lut",
    "probe_packed_direct_lut",
    "probe_packed9_direct_lut",
    "probe_packed9_quotient_lut",
    "probe_packed9_expand_lut",
    "probe_packed9_expand_quotient_lut",
]


def instructions() -> dict[str, list[str]]:
    current = None
    result: dict[str, list[str]] = {}
    for line in (ROOT / "reconstruct_probe_xtensa.asm").read_text(errors="replace").splitlines():
        m = re.match(r"^[0-9a-f]+ <([^>]+)>:", line)
        if m:
            current = m.group(1)
            result.setdefault(current, [])
            continue
        if line.startswith("Disassembly of section"):
            current = None
            continue
        if current is None:
            continue
        if ":" not in line:
            continue
        tokens = line.split(":", 1)[1].strip().split()
        op_index = next((i for i, token in enumerate(tokens)
                         if not re.fullmatch(r"[0-9a-fA-F]{2,8}", token)), None)
        if op_index is not None and op_index < len(tokens):
            result[current].append(tokens[op_index].lower())
    return result


def section_sizes() -> dict[str, dict[str, int]]:
    result: dict[str, dict[str, int]] = {}
    for line in (ROOT / "xtensa-section-sizes.txt").read_text(errors="replace").splitlines():
        m = re.match(r"\.(text|literal)\.(probe_[A-Za-z0-9_]+)\s+(\d+)", line.strip())
        if m:
            result.setdefault(m.group(2), {})[m.group(1)] = int(m.group(3))
    return result


def stack_usage() -> dict[str, int]:
    result: dict[str, int] = {}
    for line in (ROOT / "reconstruct_probe_xtensa.su").read_text(errors="replace").splitlines():
        m = re.search(r"\b(probe_[A-Za-z0-9_]+)\([^\t]*\)\s+(\d+)\s+static$", line)
        if m:
            result[m.group(1)] = int(m.group(2))
    return result


def native_timing() -> dict[str, list[float]]:
    result: dict[str, list[float]] = {}
    for path in sorted(ROOT.glob("native-repeat-*.log")):
        for line in path.read_text().splitlines():
            m = re.search(r"^(\S+) median_ns/call=([0-9.]+)", line)
            if m:
                result.setdefault(m.group(1), []).append(float(m.group(2)))
    return result


def main() -> None:
    generation = json.loads((ROOT / "generation.json").read_text(encoding="utf-8"))
    ops = instructions()
    sizes = section_sizes()
    stacks = stack_usage()
    timing = native_timing()
    native_names = {"probe_reference": "scalar_source_reference"}
    rows = []
    for name in KERNELS:
        instructions_for_kernel = ops.get(name, [])
        variable_multiplies = sum(op in ("mull", "mul16u") for op in instructions_for_kernel)
        reciprocal_multiplies = sum(op in ("muluh", "mulsh") for op in instructions_for_kernel)
        sections = sizes.get(name, {})
        timing_values = timing.get(native_names.get(name, name.removeprefix("probe_")), [])
        median_ns = median(timing_values) if timing_values else None
        rows.append({
            "kernel": name,
            "xtensa_instruction_count": len(instructions_for_kernel),
            "xtensa_variable_multiply_instructions": variable_multiplies,
            "xtensa_reciprocal_divide_multiply_instructions": reciprocal_multiplies,
            "xtensa_other_instructions": len(instructions_for_kernel)-variable_multiplies-reciprocal_multiplies,
            "xtensa_l8ui_load_instructions": instructions_for_kernel.count("l8ui"),
            "xtensa_l16ui_load_instructions": instructions_for_kernel.count("l16ui"),
            "xtensa_l32r_literal_load_instructions": instructions_for_kernel.count("l32r"),
            "xtensa_text_bytes": sections.get("text"),
            "xtensa_literal_bytes": sections.get("literal", 0),
            "xtensa_text_plus_literal_bytes": sections.get("text", 0)+sections.get("literal", 0),
            "xtensa_static_stack_bytes": stacks.get(name),
            "native_process_medians_ns_per_call": timing_values,
            "native_median_of_process_medians_ns_per_call": median_ns,
            "native_full_pixel_grid_ms_if_called_once_per_pixel": (
                median_ns*320*240/1_000_000 if median_ns is not None else None
            ),
        })
    rodata = {}
    for line in (ROOT / "xtensa-section-sizes.txt").read_text(errors="replace").splitlines():
        m = re.match(r"\.rodata\.(.+?)\s+(\d+)", line.strip())
        if m:
            rodata[m.group(1)] = int(m.group(2))
    result = {
        "schema": 1,
        "source_commit": generation["source_commit"],
        "source_tree": generation["source_tree"],
        "source_file_sha256": generation["source_file_sha256"],
        "generated_source_sha256": generation["generated_source_sha256"],
        "target_compiler": "xtensa-esp32-elf-g++ 8.4.0",
        "target_flags": "-std=gnu++17 -O3 -DNDEBUG -DPROBE_TARGET_OBJECT=1 -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -fstack-usage -fno-lto",
        "native_compiler": "clang 23.1.4 x86_64-pc-windows-msvc",
        "native_flags": "-std=c++17 -O3 -DNDEBUG -march=native",
        "native_host": "AMD Ryzen 5 5600X, Windows; host-only timing",
        "table_rodata_bytes": rodata,
        "kernels": rows,
        "limitations": [
            "No ESP32 execution, cycle timing, full firmware size, flash-cache behavior, or frame-rate claim.",
            "Per-kernel Xtensa object costs use isolated noinline entry points; production inlining and linker garbage collection may change size and speed.",
            "Native timings include mapped row lookup and four rotating L1-resident 64x40 input fields; they do not predict ESP32 timing.",
        ],
    }
    (ROOT / "comparison.json").write_text(json.dumps(result, indent=2, sort_keys=True)+"\n", encoding="utf-8")
    print(json.dumps(result, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
