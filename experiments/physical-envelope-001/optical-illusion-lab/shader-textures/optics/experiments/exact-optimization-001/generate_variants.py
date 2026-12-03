#!/usr/bin/env python3
"""Generate isolated exact-output alternatives from the pinned optics kernel."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
import re
import sys


HERE = Path(__file__).resolve().parent
OPTICS = HERE.parents[1]
SOURCE = OPTICS / "shader_textures.cpp"
HEADER = OPTICS / "shader_textures.h"
GENERATED = HERE / "generated"


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def make_full_sine(source: str) -> str:
    match = re.search(r"static const uint8_t kSinQuarter\[64\]\s*=\s*\{([^}]+)\};", source)
    if not match:
        raise RuntimeError("Cannot find production quarter-wave table")
    quarter = [int(value) for value in re.findall(r"-?\d+", match.group(1))]
    if len(quarter) != 64:
        raise RuntimeError(f"Expected 64 quarter entries, found {len(quarter)}")

    full: list[int] = []
    for phase in range(256):
        quadrant, index = phase >> 6, phase & 63
        if quadrant == 0:
            value = quarter[index]
        elif quadrant == 1:
            value = quarter[63 - index]
        elif quadrant == 2:
            value = -quarter[index]
        else:
            value = -quarter[63 - index]
        full.append(value)
    table = "\n".join(
        "  " + ", ".join(str(value) for value in full[i:i + 16]) + ","
        for i in range(0, 256, 16)
    )
    replacement = (
        "// Full signed wave table removes quadrant reconstruction from each lookup.\n"
        "static const int8_t kSinFull[256] = {\n" + table + "\n};\n\n"
        "static inline int8_t sin8(uint8_t phase) {\n"
        "  return kSinFull[phase];\n"
        "}\n\n"
    )
    start = source.find("// Quarter-wave sine")
    end = source.find("static inline int absInt", start)
    if start < 0 or end < 0:
        raise RuntimeError("Cannot locate quarter-wave sine implementation")
    return source[:start] + replacement + source[end:]


def make_exact_div255(source: str) -> str:
    marker = "static inline uint16_t hsv565(uint8_t hue, uint8_t value) {"
    if source.count(marker) != 1:
        raise RuntimeError("Cannot find HSV converter exactly once")
    helper = (
        "static inline uint8_t roundedDiv255(uint16_t numerator) {\n"
        "  const uint32_t n = numerator;\n"
        "  return static_cast<uint8_t>((n + 1U + (n >> 8)) >> 8);\n"
        "}\n\n"
    )
    source = source.replace(marker, helper + marker, 1)
    rising = (
        "const uint8_t rising = static_cast<uint8_t>(\n"
        "      (static_cast<uint16_t>(value) * fraction + 127U) / 255U);"
    )
    falling = (
        "const uint8_t falling = static_cast<uint8_t>(\n"
        "      (static_cast<uint16_t>(value) * (255U - fraction) + 127U) / 255U);"
    )
    optimized_rising = (
        "const uint8_t rising = roundedDiv255(static_cast<uint16_t>(\n"
        "      static_cast<uint16_t>(value) * fraction + 127U));"
    )
    optimized_falling = (
        "const uint8_t falling = roundedDiv255(static_cast<uint16_t>(\n"
        "      static_cast<uint16_t>(value) * (255U - fraction) + 127U));"
    )
    if source.count(rising) != 1 or source.count(falling) != 1:
        raise RuntimeError("Cannot identify exact HSV /255 operations")
    return source.replace(rising, optimized_rising, 1).replace(falling, optimized_falling, 1)



def make_narrow_phase(source: str) -> str:
    original = (
        "  return static_cast<uint8_t>(\n"
        "      (static_cast<uint64_t>(frame) * bounded_speed) >> 2);"
    )
    replacement = (
        "  // Only the low ten product bits can affect the returned phase byte.\n"
        "  return static_cast<uint8_t>(((frame & 0x3ffU) * bounded_speed) >> 2);"
    )
    if source.count(original) != 1:
        raise RuntimeError("Cannot identify temporal phase multiplication")
    return source.replace(original, replacement, 1)



def make_reused_macro(source: str) -> str:
    liquid = "  const int8_t macro = sin8(static_cast<uint8_t>(x + y + phase));"
    film = "  const int8_t macro = sin8(static_cast<uint8_t>(x + y * 3 + phase));"
    if source.count(liquid) != 1 or source.count(film) != 1:
        raise RuntimeError("Cannot locate both independent macro oscillators")
    source = source.replace(
        liquid,
        "  // Approximation: reuse existing fields rather than evaluate another sine.\n"
        "  const int8_t macro = static_cast<int8_t>((static_cast<int>(a) +\n"
        "      static_cast<int>(b)) / 2);",
        1,
    )
    source = source.replace(
        film,
        "  // Approximation: reuse bend/turbulence; visual change is intentional.\n"
        "  const int8_t macro = static_cast<int8_t>((static_cast<int>(bend) +\n"
        "      static_cast<int>(turbulence)) / 2);",
        1,
    )
    return source



def make_pruned_warp_ripple(source: str) -> str:
    warp = (
        "  const int8_t warp = sin8(static_cast<uint8_t>(\n"
        "      x + y * 2 + phase * 3 + static_cast<int>(a) / 2 - static_cast<int>(b) / 2));"
    )
    ripple = (
        "  const int8_t ripple = sin8(static_cast<uint8_t>(\n"
        "      x * 2 + y + phase + static_cast<int>(b) / 3));"
    )
    if source.count(warp) != 1 or source.count(ripple) != 1:
        raise RuntimeError("Cannot locate LCD warp and thin-film ripple oscillators")
    source = source.replace(
        warp,
        "  // Approximation: derive warp from existing fields and preserve macro.\n"
        "  const int8_t warp = static_cast<int8_t>((static_cast<int>(a) -\n"
        "      static_cast<int>(b)) / 2);",
        1,
    )
    source = source.replace(
        ripple,
        "  // Approximation: reuse turbulence and preserve the independent macro plane.\n"
        "  const int8_t ripple = turbulence;",
        1,
    )
    return source



def make_thinfilm_turbulence_reuse(source: str) -> str:
    original = (
        "  const int8_t bend = sin8(static_cast<uint8_t>(x + y * 2 + phase * 3));\n"
        "  const uint8_t carrier_a = static_cast<uint8_t>(\n"
        "      x * 4 + y * 5 + phase + static_cast<int>(bend) / 2);\n"
        "  const int8_t turbulence = sin8(static_cast<uint8_t>(y * 2 - x + phase * 2));"
    )
    replacement = (
        "  const int8_t turbulence = sin8(static_cast<uint8_t>(y * 2 - x + phase * 2));\n"
        "  // Optional five-sine approximation: share turbulence for bend.\n"
        "  const int8_t bend = turbulence;\n"
        "  const uint8_t carrier_a = static_cast<uint8_t>(\n"
        "      x * 4 + y * 5 + phase + static_cast<int>(bend) / 2);"
    )
    ripple = (
        "  const int8_t ripple = sin8(static_cast<uint8_t>(\n"
        "      x * 2 + y + phase + static_cast<int>(b) / 3));"
    )
    if source.count(original) != 1 or source.count(ripple) != 1:
        raise RuntimeError("Cannot locate thin-film bend/turbulence/ripple block")
    source = source.replace(original, replacement, 1)
    source = source.replace(
        ripple,
        "  // Share turbulence for ripple; retain independent macro modulation.\n"
        "  const int8_t ripple = turbulence;",
        1,
    )
    return source


def namespace_source(source: str, namespace: str) -> str:
    include = '#include "shader_textures.h"\n\nnamespace shader_textures {\n'
    if source.count(include) != 1:
        raise RuntimeError("Unexpected production translation unit header/namespace")
    source = source.replace(include, (
        '#include "shader_textures.h"\n\nnamespace ' + namespace +
        ' {\nusing namespace shader_textures;\n'
    ), 1)
    ending = "}  // namespace shader_textures\n"
    if not source.endswith(ending):
        raise RuntimeError("Unexpected production namespace terminator")
    return source[:-len(ending)] + "}  // namespace " + namespace + "\n"


def main() -> int:
    GENERATED.mkdir(parents=True, exist_ok=True)
    base = SOURCE.read_text(encoding="utf-8")
    sine = make_full_sine(base)
    div255 = make_exact_div255(base)
    narrow = make_narrow_phase(base)
    reused_macro = make_reused_macro(base)
    pruned_warp_ripple = make_pruned_warp_ripple(base)
    thinfilm_turbulence_reuse = make_thinfilm_turbulence_reuse(base)
    variants = {
        "variant_full_sine.cpp": namespace_source(sine, "optics_full_sine"),
        "variant_exact_div255.cpp": namespace_source(div255, "optics_exact_div255"),
        "variant_combined.cpp": namespace_source(
            make_exact_div255(sine), "optics_combined"),
        "variant_phase_narrow.cpp": namespace_source(
            narrow, "optics_phase_narrow"),
        "variant_full_sine_phase_narrow.cpp": namespace_source(
            make_narrow_phase(sine), "optics_full_sine_phase_narrow"),
        "variant_reused_macro.cpp": namespace_source(
            reused_macro, "optics_reused_macro"),
        "variant_pruned_warp_ripple.cpp": namespace_source(
            pruned_warp_ripple, "optics_pruned_warp_ripple"),
        "variant_thinfilm_turbulence_reuse.cpp": namespace_source(
            thinfilm_turbulence_reuse, "optics_thinfilm_turbulence_reuse"),
    }
    manifest = {
        "status": "GENERATED_ISOLATED_VARIANTS",
        "generator_sha256": sha256(Path(__file__)),
        "baseline": {
            "source": SOURCE.relative_to(OPTICS).as_posix(),
            "sha256": sha256(SOURCE),
            "header_sha256": sha256(HEADER),
        },
        "alternatives": {
            "optics_full_sine": "Replace the 64-byte quarter-wave table plus quadrant switch/mirror with a 256-byte signed sine table and one indexed load.",
            "optics_exact_div255": "Replace two rounded constant /255 operations in HSV with the exact identity floor(n/255) = (n + 1 + (n >> 8)) >> 8 for the bounded uint16 numerator.",
            "optics_combined": "Apply both the full sine lookup and exact div255 identity.",
            "optics_phase_narrow": "Reduce the once-per-frame phase product modulo 1024 before multiplication; mathematically exact because only phase modulo 256 after division by four is observed.",
            "optics_full_sine_phase_narrow": "Apply full sine lookup and exact narrow phase product.",
            "optics_reused_macro": "Optional quality tradeoff: replace independent macro sine fields with means of already-computed modulation fields, removing one sine lookup per pixel while intentionally altering visuals.",
            "optics_pruned_warp_ripple": "Optional quality tradeoff: derive LCD warp from its existing fields and reuse thin-film turbulence as ripple, removing one sine lookup per pixel while retaining each independent macro oscillator.",
            "optics_thinfilm_turbulence_reuse": "Optional Thin-Film approximation: reuse the existing turbulence sine for bend and ripple, reducing from seven to five sine lookups per pixel while retaining carrier a/b, beat, and the independent macro plane.",
        },
        "variants": {},
    }
    for filename, text in variants.items():
        path = GENERATED / filename
        path.write_text(text, encoding="utf-8", newline="\n")
        manifest["variants"][filename] = {
            "sha256": sha256(path),
            "bytes": path.stat().st_size,
        }
    path = GENERATED / "variant-manifest.json"
    path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(manifest, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
