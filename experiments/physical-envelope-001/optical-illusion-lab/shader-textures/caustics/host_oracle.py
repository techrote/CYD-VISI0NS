#!/usr/bin/env python3
"""Independent integer oracle, native-frame checker, and preview writer."""

from __future__ import annotations

import argparse
import hashlib
import json
import math
from pathlib import Path
import struct


W, H = 320, 240
EFFECTS = ("pool_caustics", "turbulent_marble")


def cross_language_cases() -> list[tuple[str, str, int, dict[str, int]]]:
    """Ordered full-frame vectors mirrored by tools/host_cpp_compare.cpp."""
    result = []
    per_effect = (
        ("phase0", 0, 220, 3, 19, 37),
        ("phase47", 47, 220, 3, 19, 37),
        ("phase255", 255, 220, 3, 19, 37),
        ("speed_clamp9", 47, 220, 9, 19, 37),
        ("speed_max8", 47, 220, 8, 19, 37),
        ("hue0", 47, 220, 3, 0, 37),
        ("hue255", 47, 220, 3, 255, 37),
        ("strength0", 47, 0, 3, 19, 37),
        ("strength255", 47, 255, 3, 19, 37),
        ("phase_boundary_a", 1, 220, 1, 19, 255),
        ("phase_boundary_b", 0, 220, 1, 19, 0),
        ("speed0_frame0", 0, 220, 0, 19, 37),
        ("speed0_u32max", 0xffffffff, 220, 0, 19, 37),
        ("frame255_phase0", 255, 220, 1, 19, 0),
        ("frame256_phase0", 256, 220, 1, 19, 0),
        ("frame_u32max_speed8", 0xffffffff, 255, 8, 255, 129),
    )
    for effect in EFFECTS:
        for name, frame, strength, speed, hue, phase in per_effect:
            result.append((effect, name, frame,
                           {"strength": strength, "speed": speed,
                            "hue": hue, "phase": phase}))
    return result


def round_half_up(value: float) -> int:
    return math.floor(value + 0.5)


def trunc_div(value: int, divisor: int) -> int:
    return value // divisor if value >= 0 else -((-value) // divisor)


SINE = [max(1, min(255, round_half_up(128 + 127 * math.sin(2 * math.pi * i / 256))))
        for i in range(256)]


def rgb565(r: int, g: int, b: int) -> int:
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def palette(effect: str, index: int) -> int:
    phases, amplitudes, offsets = (
        ((224, 0, 36), (74, 113, 120), (74, 130, 150))
        if effect == "pool_caustics"
        else ((192, 0, 62), (109, 125, 121), (120, 128, 128))
    )
    channels = []
    for phase, amplitude, offset in zip(phases, amplitudes, offsets):
        angle = 2 * math.pi * ((index + phase) & 255) / 256
        channels.append(max(0, min(255, offset + round_half_up(amplitude * math.sin(angle)))))
    return rgb565(*channels)


def caustic_index(x: int, y: int, phase: int) -> int:
    warp_y = SINE[(y * 2 + phase * 2) & 255] - 128
    warp_x = SINE[(x * 2 - phase * 3) & 255] - 128
    pa = (x * 3 + phase + trunc_div(warp_y, 8)) & 255
    pb = (y * 3 - phase + trunc_div(warp_x, 8)) & 255
    a, b = SINE[pa], SINE[pb]
    pc = (x * 2 + y * 2 + phase + trunc_div(a - b, 8)) & 255
    c = SINE[pc]
    ua, ub, uc = a - 128, b - 128, c - 128
    pair_focus = abs(ua * ub) + abs(ub * uc) + abs(uc * ua)
    contour = abs(a - b) + abs(b - c) + abs(c - a)
    return max(0, min(255, 16 + (a + b + c) // 48 + pair_focus // 256 + contour // 24))


def marble_index(x: int, y: int, phase: int) -> int:
    warp_x = trunc_div(SINE[(y * 2 + phase * 3) & 255] - 128, 8)
    warp_y = trunc_div(SINE[(x * 3 - phase * 2) & 255] - 128, 8)
    warp_diagonal = trunc_div(SINE[(x + y + phase * 2) & 255] - 128, 16)
    fiber_phase = (x * 2 + y * 3 + warp_x * 4 + warp_y * 3 + warp_diagonal * 6 + phase) & 255
    grain_phase = (x * 5 - y * 2 + warp_x * 2 - warp_y * 4 + phase * 2) & 255
    cloud_phase = (fiber_phase * 3 + grain_phase + phase) & 255
    ridge = 127 - abs(SINE[fiber_phase] - 128)
    grain = SINE[grain_phase]
    cloud = abs(SINE[cloud_phase] - 128)
    return max(0, min(255, 18 + ridge + grain // 3 + cloud // 2))


def render_rect(effect: str, controls: dict[str, int], frame: int,
                x0: int, y0: int, width: int, height: int) -> list[int]:
    if effect not in EFFECTS or x0 < 0 or y0 < 0 or width <= 0 or height <= 0 \
            or x0 + width > W or y0 + height > H:
        raise ValueError("Invalid native rectangle/effect")
    speed = min(8, controls["speed"])
    phase = (controls["phase"] + frame * speed) & 255
    result = []
    for y in range(y0, y0 + height):
        for x in range(x0, x0 + width):
            source = caustic_index(x, y, phase) if effect == "pool_caustics" \
                else marble_index(x, y, phase)
            value = (source * controls["strength"] + 127) // 255
            result.append(palette(effect, (value + controls["hue"]) & 255))
    return result


def frame_bytes(pixels: list[int]) -> bytes:
    return struct.pack("<" + "H" * len(pixels), *pixels)


def check() -> dict[str, object]:
    controls = {"strength": 220, "speed": 3, "hue": 19, "phase": 37}
    full_frame_cases = 0
    frame_hashes = {}
    edge_probes = ((0, 0), (1, 1), (17, 31), (159, 119), (319, 239), (271, 82))
    for effect in EFFECTS:
        reference = render_rect(effect, controls, 23, 0, 0, W, H)
        full_frame_cases += 1
        strip = []
        for y in range(0, H, 16):
            strip.extend(render_rect(effect, controls, 23, 0, y, W, 16))
        if strip != reference:
            raise AssertionError(f"{effect}: 16-row strips differ from full frame")
        if render_rect(effect, controls, 23 + 256, 0, 0, W, H) != reference:
            raise AssertionError(f"{effect}: 256-phase period failed")
        full_frame_cases += 1
        if render_rect(effect, controls, 23, 0, 0, W, H) != reference:
            raise AssertionError(f"{effect}: deterministic render failed")
        full_frame_cases += 1

        # Explicit control-boundary probes use a mix of corners and interior
        # points; C++/Python comparison separately covers complete frames.
        hue_differences = 0
        for x, y in edge_probes:
            if render_rect(effect, {**controls, "speed": 0}, 0xffffffff,
                           x, y, 1, 1) != render_rect(effect, {**controls, "speed": 0},
                                                    0, x, y, 1, 1):
                raise AssertionError(f"{effect}: zero speed does not freeze phase")
            if render_rect(effect, {**controls, "speed": 9}, 47, x, y, 1, 1) != \
                    render_rect(effect, {**controls, "speed": 8}, 47, x, y, 1, 1):
                raise AssertionError(f"{effect}: speed above 8 is not clamped")
            if render_rect(effect, {**controls, "speed": 1, "phase": 255}, 1,
                           x, y, 1, 1) != render_rect(
                    effect, {**controls, "speed": 1, "phase": 0}, 0, x, y, 1, 1):
                raise AssertionError(f"{effect}: base-phase addition does not wrap at 256")
            zero = render_rect(effect, {**controls, "strength": 0}, 23, x, y, 1, 1)
            if zero != render_rect(effect, {**controls, "strength": 0}, 199, x, y, 1, 1):
                raise AssertionError(f"{effect}: zero strength varies with the field")
            if zero[0] != palette(effect, controls["hue"]):
                raise AssertionError(f"{effect}: zero strength misses its constant palette base")
            hue0 = render_rect(effect, {**controls, "hue": 0}, 23, x, y, 1, 1)[0]
            hue255 = render_rect(effect, {**controls, "hue": 255}, 23, x, y, 1, 1)[0]
            hue_differences += hue0 != hue255
        if hue_differences == 0:
            raise AssertionError(f"{effect}: hue endpoint rotation has no visible effect")
        alternate = render_rect(effect, controls, 91, 0, 0, W, H)
        full_frame_cases += 1
        if alternate == reference:
            raise AssertionError(f"{effect}: phase motion produced no frame change")
        frame_hashes[effect] = hashlib.sha256(frame_bytes(reference)).hexdigest()
    return {"status": "PASS", "effects": list(EFFECTS),
            "full_frame_cases": full_frame_cases,
            "pixels_checked": full_frame_cases * W * H, "controls": controls,
            "reference_sha256": frame_hashes,
            "checks": ["determinism", "phase period", "zero-speed freeze",
                       "zero-strength uniformity", "strength boundary (0,255)",
                       "speed clamp (0,8,9)", "hue endpoint rotation (0,255)",
                       "base phase and frame wrap", "16-row/full-frame equivalence",
                       "visible phase change"],
            "cross_language_case_count": len(cross_language_cases())}


def write_previews(folder: Path) -> None:
    try:
        from PIL import Image
    except ImportError as exc:
        raise SystemExit("Pillow is required only for previews: python -m pip install pillow") from exc
    folder.mkdir(parents=True, exist_ok=True)
    controls = {"strength": 220, "speed": 3, "hue": 19, "phase": 37}
    for effect in EFFECTS:
        words = render_rect(effect, controls, 47, 0, 0, W, H)
        rgb = bytearray()
        for value in words:
            rgb.extend((((value >> 11) & 31) * 255 // 31,
                        ((value >> 5) & 63) * 255 // 63,
                        (value & 31) * 255 // 31))
        image = Image.frombytes("RGB", (W, H), bytes(rgb))
        path = folder / f"{effect}-frame47.png"
        image.save(path)
        raw_path = path.with_suffix(".rgb565le")
        raw_path.write_bytes(frame_bytes(words))
        print(f"{path} sha256={hashlib.sha256(path.read_bytes()).hexdigest()}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="run host invariants (default)")
    parser.add_argument("--previews", type=Path)
    parser.add_argument("--output", type=Path, help="save checker JSON receipt")
    args = parser.parse_args()
    receipt = check()
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(receipt, indent=2))
    if args.previews:
        write_previews(args.previews)


if __name__ == "__main__":
    main()
