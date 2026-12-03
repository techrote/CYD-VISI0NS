#!/usr/bin/env python3
"""Independent integer reference for the two native shader-texture effects."""

from __future__ import annotations

import math

WIDTH, HEIGHT = 320, 240
CASES = (
    ("liquid_crystal_000", "liquid-crystal", 0, 220, 72, 4),
    ("liquid_crystal_096", "liquid-crystal", 96, 255, 72, 4),
    ("liquid_crystal_224", "liquid-crystal", 224, 190, 184, 4),
    ("thin_film_moire_000", "thin-film-moire", 0, 220, 168, 4),
    ("thin_film_moire_096", "thin-film-moire", 96, 255, 168, 4),
    ("thin_film_moire_224", "thin-film-moire", 224, 190, 24, 4),
)
SINE_QUARTER = tuple(
    int(math.floor(127.0 * math.sin(math.pi * i / 63.0) + 0.5))
    for i in range(64)
)


def trunc_div(n: int, d: int) -> int:
    return n // d if n >= 0 else -((-n) // d)


def sin8(phase: int) -> int:
    phase &= 255
    quadrant, index = phase >> 6, phase & 63
    if quadrant == 0:
        return SINE_QUARTER[index]
    if quadrant == 1:
        return SINE_QUARTER[63 - index]
    if quadrant == 2:
        return -SINE_QUARTER[index]
    return -SINE_QUARTER[63 - index]


def rgb565(r: int, g: int, b: int) -> int:
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def hsv565(hue: int, value: int) -> int:
    scaled = (hue & 255) * 6
    sector, fraction = scaled >> 8, scaled & 255
    rising = (value * fraction + 127) // 255
    falling = (value * (255 - fraction) + 127) // 255
    if sector == 0:
        return rgb565(value, rising, 0)
    if sector == 1:
        return rgb565(falling, value, 0)
    if sector == 2:
        return rgb565(0, value, rising)
    if sector == 3:
        return rgb565(0, falling, value)
    if sector == 4:
        return rgb565(rising, 0, value)
    return rgb565(value, 0, falling)


def pixel(effect: str, x: int, y: int, amount: int, hue: int, phase: int) -> int:
    if effect == "liquid-crystal":
        a = sin8(x * 3 + y * 2 + phase)
        b = sin8(x * 2 - y * 3 + phase * 2)
        warp = sin8(x + y * 2 + phase * 3 + trunc_div(a, 2) - trunc_div(b, 2))
        macro = sin8(x + y + phase)
        interference = a + b + trunc_div(warp, 2)
        energy = (abs(interference) * 3 + abs(warp)) // 4
        value = max(0, min(255, 36 + (energy * amount + 127) // 255 +
                           trunc_div(macro * amount, 512)))
        color_hue = (hue + phase * 2 + trunc_div(a + b, 2) +
                     trunc_div(warp, 2) + trunc_div(macro, 2)) & 255
        return hsv565(color_hue, value)

    bend = sin8(x + y * 2 + phase * 3)
    carrier_a = (x * 4 + y * 5 + phase + trunc_div(bend, 2)) & 255
    turbulence = sin8(y * 2 - x + phase * 2)
    carrier_b = (x * 4 + y * 5 + trunc_div(x + 2 * y, 10) +
                 trunc_div(turbulence, 3) + phase * 2) & 255
    a = sin8(carrier_a)
    b = sin8(carrier_b)
    beat = sin8(carrier_a - carrier_b + 32 + trunc_div(a, 2))
    ripple = sin8(x * 2 + y + phase + trunc_div(b, 3))
    macro = sin8(x + y * 3 + phase)
    film = a + b + trunc_div(beat, 2) + trunc_div(ripple, 3) + trunc_div(macro, 2)
    energy = (abs(a + b) * 2 + abs(beat) + abs(ripple) + abs(macro) // 2) // 4
    value = max(0, min(255, 28 + (energy * amount + 127) // 255 +
                       trunc_div(macro * amount, 768)))
    color_hue = (hue + phase + trunc_div(film, 2) + trunc_div(beat, 3) +
                 trunc_div(carrier_a - carrier_b, 3) + trunc_div(macro, 3)) & 255
    return hsv565(color_hue, value)


def render_rows(effect: str, first_row: int, row_count: int,
                amount: int, hue: int, speed: int, frame: int) -> list[int]:
    if not 0 <= first_row < HEIGHT or not 0 < row_count <= HEIGHT - first_row:
        raise ValueError("row range must lie within the native 320x240 surface")
    phase = ((frame * min(speed, 8)) >> 2) & 255
    return [pixel(effect, x, y, amount, hue, phase)
            for y in range(first_row, first_row + row_count)
            for x in range(WIDTH)]


def render(effect: str, frame: int, amount: int, hue: int, speed: int) -> list[int]:
    return render_rows(effect, 0, HEIGHT, amount, hue, speed, frame)


def rgb565_to_rgb(pixel565: int) -> tuple[int, int, int]:
    r, g, b = (pixel565 >> 11) & 31, (pixel565 >> 5) & 63, pixel565 & 31
    return ((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2))


def little_endian(pixels: list[int]) -> bytes:
    raw = bytearray()
    for value in pixels:
        raw.extend((value & 255, value >> 8))
    return bytes(raw)


def verify_oracle() -> list[str]:
    checks: list[str] = []
    for effect in ("liquid-crystal", "thin-film-moire"):
        frames = [render(effect, frame, 230, 88, 4) for frame in (0, 64, 128, 192)]
        if any(frame != render(effect, frame_number, 230, 88, 4)
               for frame, frame_number in zip(frames, (0, 64, 128, 192))):
            raise AssertionError(f"nondeterministic {effect} output")
        if all(frames[0][i] == frames[1][i] for i in range(0, WIDTH * HEIGHT, 29)):
            raise AssertionError(f"temporal phase does not move {effect}")
        chunked = []
        for row in range(0, HEIGHT, 13):
            count = min(13, HEIGHT - row)
            chunked.extend(render_rows(effect, row, count, 230, 88, 4, 64))
        if chunked != frames[1]:
            raise AssertionError(f"strip/full-frame mismatch for {effect}")
        if len(set(frames[1][::97])) < 80:
            raise AssertionError(f"insufficient RGB565 color variety for {effect}")
        checks.extend((f"{effect}: deterministic frames",
                       f"{effect}: 13-row strips equal full-frame rendering",
                       f"{effect}: phase moves and color variety is sufficient"))

        # Speed zero freezes for any frame counter, including wraparound.
        frozen = render(effect, 0, 210, 91, 0)
        if frozen != render(effect, 1, 210, 91, 0) or frozen != render(
                effect, 0xffffffff, 210, 91, 0):
            raise AssertionError(f"speed=0 did not freeze {effect}")
        checks.append(f"{effect}: speed=0 freezes")

        # Overspeed values clamp to the supported maximum of eight.
        speed8 = render(effect, 173, 210, 91, 8)
        if speed8 != render(effect, 173, 210, 91, 9) or speed8 != render(
                effect, 173, 210, 91, 255):
            raise AssertionError(f"speed clamp differs from 8 for {effect}")
        checks.append(f"{effect}: speed clamps at 8")

        # Speed 4 advances one phase unit per frame and wraps after 256.
        phase0 = render(effect, 0, 210, 91, 4)
        if phase0 != render(effect, 256, 210, 91, 4):
            raise AssertionError(f"full phase cycle did not wrap for {effect}")
        checks.append(f"{effect}: full phase cycle wraps")

        # Zero amount leaves each effect's documented dark color base.
        base = 36 if effect == "liquid-crystal" else 28
        dark = render(effect, 96, 0, 91, 4)
        maxima = [max(rgb565_to_rgb(word)) for word in dark]
        if (min(maxima) < base - 8 or max(maxima) > base or
                len(set(dark)) < 12):
            raise AssertionError(f"amount=0 dark base/hue failed for {effect}")
        checks.append(f"{effect}: amount=0 retains dark base")

        # Palette endpoints are adjacent modulo 256, not a discontinuity.
        hue0 = render(effect, 96, 220, 0, 4)
        hue255 = render(effect, 96, 220, 255, 4)
        if hue0 == hue255:
            raise AssertionError(f"hue endpoints collapsed for {effect}")
        max_channel_delta = 0
        for left, right in zip(hue0, hue255):
            a = rgb565_to_rgb(left)
            b = rgb565_to_rgb(right)
            max_channel_delta = max(max_channel_delta,
                                    *(abs(x - y) for x, y in zip(a, b)))
        if max_channel_delta > 12:
            raise AssertionError(f"hue 255->0 wrap is discontinuous for {effect}: "
                                 f"delta={max_channel_delta}")
        checks.append(f"{effect}: hue endpoints 0 and 255 wrap smoothly")
    return checks
