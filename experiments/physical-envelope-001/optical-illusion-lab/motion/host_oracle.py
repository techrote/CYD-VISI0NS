#!/usr/bin/env python3
"""Independent integer reference, checker, and native-size preview generator."""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import struct
from pathlib import Path

W, H = 320, 240
EFFECTS = ("luminance_drift", "radial_sequence", "counterphase_moire", "cafe_wall")


def _round_positive(x: float) -> int:
    # Match JavaScript/C++-generated lookup tables' round-half-up rule.
    return math.floor(x + 0.5)


SINE = [max(1, min(255, _round_positive(128 + 127 * math.sin(2 * math.pi * i / 256))))
        for i in range(256)]
RECIPROCAL32 = [0] + [int((8192 + i / 2) // i) for i in range(1, 161)]
ATAN_OCTANT = [_round_positive(math.atan(i / 32) * 128 / math.pi) for i in range(33)]
RAMP_LEVELS = (24, 72, 232, 184)


def _trunc_div(n: int, d: int) -> int:
    return n // d if n >= 0 else -((-n) // d)


def _scale_signed(v: int, amount: int) -> int:
    return _trunc_div(v * amount, 255)


def _state(strength: int, cancel: int, speed: int, frame: int):
    if not (0 <= strength <= 255 and 0 <= cancel <= 255):
        raise ValueError("strength and cancel must be in 0..255")
    speed = min(max(speed, 0), 8)
    active = 255 - cancel
    contrast = (strength * active + 127) // 255
    phase = ((frame * speed * active) >> 8) & 0xFFFFFFFF
    return contrast, active, phase


def _ramp_luma(band: int, contrast: int) -> int:
    return max(0, min(255, 128 + _scale_signed(RAMP_LEVELS[band & 3] - 128, contrast)))


def _radial_angle(dx: int, dy: int) -> int:
    ax, ay = abs(dx), abs(dy)
    hi, lo = max(ax, ay), min(ax, ay)
    ratio = 0 if hi == 0 else (lo * RECIPROCAL32[hi]) >> 8
    if hi > 0:
        exact_numerator = lo * 32
        if ratio * hi > exact_numerator:
            ratio -= 1
        elif (ratio + 1) * hi <= exact_numerator:
            ratio += 1
    octant = ATAN_OCTANT[ratio]
    quadrant = octant if ax >= ay else 64 - octant
    if dx >= 0 and dy >= 0:
        return quadrant
    if dx < 0 and dy >= 0:
        return 128 - quadrant
    if dx < 0 and dy < 0:
        return 128 + quadrant
    return 256 - quadrant


def _pixel_luma(effect: str, x: int, y: int, contrast: int, active: int, phase: int) -> int:
    if effect == "luminance_drift":
        row_curve = y * 5 + ((y * (y >> 4)) >> 3)
        cell_phase = (x * 10 + row_curve + phase) & 0xFF
        return _ramp_luma(cell_phase >> 6, contrast)

    if effect == "radial_sequence":
        dx, dy = x - 160, y - 120
        hi, lo = max(abs(dx), abs(dy)), min(abs(dx), abs(dy))
        angle = _radial_angle(dx, dy)
        moving_angle = (angle + phase) & 0xFF
        radius = hi + ((lo * 3) >> 3)
        ring = (radius // 12) & 0xFF
        band = (((moving_angle >> 2) + ring) & 3)
        return _ramp_luma(band, contrast)

    if effect == "counterphase_moire":
        carrier = (x * 24 + y * 16) & 0xFF
        beat_base = x + (y >> 1)
        beat = ((beat_base * active) >> 8) & 0xFF
        p1, p2 = (carrier + beat + phase) & 0xFF, (carrier - beat - phase) & 0xFF
        a, b = SINE[p1] - 128, SINE[p2] - 128
        delta = _trunc_div((a + b) * contrast, 254)
        return max(0, min(255, 128 + delta))

    if effect == "cafe_wall":
        phase_q4 = phase % (40 * 16)
        shift, fraction = phase_q4 >> 4, phase_q4 & 15

        def cafe_at(px: int) -> int:
            row = y // 20
            tile_x = px + (10 if row & 1 else 0)
            if y % 20 < 2:
                return max(0, min(255, 128 + _scale_signed(38, contrast)))
            tile_column = tile_x // 20
            sign = 1 if ((tile_column + row) & 1) else -1
            return max(0, min(255, 128 + _scale_signed(sign * 96, contrast)))

        a, b = cafe_at(x + shift), cafe_at(x + shift + 1)
        return (a * (16 - fraction) + b * fraction + 8) >> 4

    return 128


def _rgb565(luma: int) -> int:
    return ((luma >> 3) << 11) | ((luma >> 2) << 5) | (luma >> 3)


def render_rect(effect: str, strength: int = 220, cancel: int = 0,
                speed: int = 1, frame: int = 0, x0: int = 0, y0: int = 0,
                width: int = W, height: int = H) -> list[int]:
    if effect not in EFFECTS:
        raise ValueError(f"unknown effect: {effect}")
    if width <= 0 or height <= 0 or x0 < 0 or y0 < 0 or x0 + width > W or y0 + height > H:
        raise ValueError("rectangle must lie inside the native 320x240 surface")
    contrast, active, phase = _state(strength, cancel, speed, frame)
    return [_rgb565(_pixel_luma(effect, x, y, contrast, active, phase))
            for y in range(y0, y0 + height) for x in range(x0, x0 + width)]


def _load_pillow():
    try:
        from PIL import Image
    except ImportError as exc:
        raise SystemExit("Pillow is required only to write PNG previews; "
                         "the host checks run without it.") from exc
    return Image


def _pixels_to_image(words: list[int], width: int, height: int) -> Image.Image:
    Image = _load_pillow()

    image = Image.new("RGB", (width, height))
    rgb = []
    for word in words:
        r5, g6, b5 = (word >> 11) & 31, (word >> 5) & 63, word & 31
        rgb.append(((r5 * 255 + 15) // 31, (g6 * 255 + 31) // 63, (b5 * 255 + 15) // 31))
    image.putdata(rgb)
    return image


def _sha(words: list[int]) -> str:
    raw = b"".join(struct.pack("<H", word) for word in words)
    return hashlib.sha256(raw).hexdigest()


def check() -> dict:
    controls = dict(strength=220, cancel=0, speed=1)
    reports = {}
    for effect in EFFECTS:
        first = render_rect(effect, **controls, frame=96)
        repeated = render_rect(effect, **controls, frame=96)
        later = render_rect(effect, **controls, frame=97)
        cancelled = render_rect(effect, strength=255, cancel=255, speed=8, frame=900)
        stopped_a = render_rect(effect, **{**controls, "speed": 0}, frame=1)
        stopped_b = render_rect(effect, **{**controls, "speed": 0}, frame=999)
        assert len(first) == W * H
        assert first == repeated, f"{effect}: nondeterministic output"
        assert first != later, f"{effect}: no frame-to-frame change at default speed"
        assert len(set(cancelled)) == 1 and cancelled[0] == _rgb565(128), f"{effect}: cancel endpoint not neutral"
        assert stopped_a == stopped_b, f"{effect}: speed=0 should freeze animation"
        for x, y in ((0, 0), (159, 119), (160, 120), (319, 239), (77, 198)):
            assert first[y * W + x] == render_rect(effect, **controls, frame=96,
                                                  x0=x, y0=y, width=1, height=1)[0]
        strips = []
        for y in range(0, H, 24):
            strips.extend(render_rect(effect, **controls, frame=96,
                                      x0=0, y0=y, width=W, height=min(24, H - y)))
        assert strips == first, f"{effect}: strip rendering differs from full frame"
        quantized_lumas = {((p >> 11) & 31) for p in first}
        assert len(quantized_lumas) >= 3, f"{effect}: insufficient visible contrast"
        reports[effect] = {"sha256_rgb565_le": _sha(first), "unique_rgb565": len(set(first)),
                           "cancel_rgb565": cancelled[0], "default_frame_changed": True}
    radial_axis_angles = {
        "right": _radial_angle(20, 0),
        "down": _radial_angle(0, 20),
        "left": _radial_angle(-20, 0),
        "up": _radial_angle(0, -20),
        "down_right": _radial_angle(20, 20),
        "down_left": _radial_angle(-20, 20),
        "up_left": _radial_angle(-20, -20),
        "up_right": _radial_angle(20, -20),
    }
    assert radial_axis_angles == {"right": 0, "down": 64, "left": 128, "up": 192,
                                  "down_right": 32, "down_left": 96,
                                  "up_left": 160, "up_right": 224}
    for hi in range(1, 161):
        for lo in range(hi + 1):
            ratio = (lo * RECIPROCAL32[hi]) >> 8
            if ratio * hi > lo * 32:
                ratio -= 1
            elif (ratio + 1) * hi <= lo * 32:
                ratio += 1
            assert ratio == (lo * 32) // hi, "reciprocal correction must be exact"
    radial_contrast, radial_active, radial_phase = _state(220, 0, 1, 96)
    for dx in range(-96, 97, 7):
        for dy in range(-96, 97, 7):
            a = _pixel_luma("radial_sequence", 160 + dx, 120 + dy,
                            radial_contrast, radial_active, radial_phase)
            b = _pixel_luma("radial_sequence", 160 - dy, 120 + dx,
                            radial_contrast, radial_active, radial_phase)
            assert a == b, "radial sequence must be fourfold symmetric across octants"

    cafe_start = render_rect("cafe_wall", strength=255, cancel=0, speed=1, frame=0)
    cafe_half = render_rect("cafe_wall", strength=255, cancel=0, speed=1, frame=322)
    cafe_wrap = render_rect("cafe_wall", strength=255, cancel=0, speed=1, frame=643)
    assert cafe_start != cafe_half, "Café-wall carrier period is 40px, not 20px"
    assert cafe_start == cafe_wrap, "Café-wall phase must wrap at its 40px texture period"

    # Parameter endpoint and safety checks.
    assert render_rect("luminance_drift", strength=0, cancel=0) == render_rect(
        "luminance_drift", strength=0, cancel=0, frame=200)
    assert render_rect("luminance_drift", strength=255, cancel=0, speed=99, frame=64) == render_rect(
        "luminance_drift", strength=255, cancel=0, speed=8, frame=64)
    return {"native_size": [W, H], "effects": reports,
            "radial_axis_angles": radial_axis_angles,
            "cafe_wall_period_px": 40, "checks": [
        "deterministic fixed-frame output", "four distinct RGB565 patterns",
        "all-pixel neutral cancel endpoint", "speed zero freezes animation",
        "pixel oracle matches full-frame samples", "strip/full-frame equivalence",
        "default frame-to-frame animation", "speed clamp", "native dimensions",
        "radial axes, exact slope buckets, and fourfold octant symmetry",
        "Café-wall 40px pattern period and phase-wrap continuity"]}


def make_previews(out_dir: Path) -> None:
    Image = _load_pillow()

    out_dir.mkdir(parents=True, exist_ok=True)
    frames = {"luminance_drift": 96, "radial_sequence": 72,
              "counterphase_moire": 96, "cafe_wall": 120}
    images = []
    for effect in EFFECTS:
        image = _pixels_to_image(render_rect(effect, strength=220, cancel=0,
                                             speed=1, frame=frames[effect]), W, H)
        image.save(out_dir / f"{effect}.png")
        images.append(image)
    sheet = Image.new("RGB", (W * 2, H * 2))
    sheet.paste(images[0], (0, 0))
    sheet.paste(images[1], (W, 0))
    sheet.paste(images[2], (0, H))
    sheet.paste(images[3], (W, H))
    sheet.save(out_dir / "motion_pack_contact.png")

    # Four full-native-size snapshots of the same effect show a continuous
    # control sweep; each panel remains exactly 320x240 with no resampling.
    sweep = Image.new("RGB", (W * 4, H))
    for i, cancel in enumerate((0, 85, 170, 255)):
        img = _pixels_to_image(render_rect("radial_sequence", strength=220,
                                           cancel=cancel, speed=1, frame=72), W, H)
        sweep.paste(img, (i * W, 0))
    sweep.save(out_dir / "radial_cancel_sweep.png")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="run deterministic oracle checks")
    parser.add_argument("--previews", type=Path, help="write native-size PNG examples")
    args = parser.parse_args()
    if args.check:
        print(json.dumps(check(), indent=2, sort_keys=True))
    if args.previews:
        make_previews(args.previews)
        print(f"wrote native-size previews to {args.previews}")
    if not args.check and not args.previews:
        print(json.dumps(check(), indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
