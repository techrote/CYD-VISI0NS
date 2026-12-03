"""Independent Python oracle for optional reduced-operation caustics variants."""

from __future__ import annotations

from pathlib import Path
import sys

PACK = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PACK))
import host_oracle

W, H = host_oracle.W, host_oracle.H


def two_wave_index(x: int, y: int, phase: int) -> int:
    warp_y = host_oracle.SINE[(y * 2 + phase * 2) & 255] - 128
    warp_x = host_oracle.SINE[(x * 2 - phase * 3) & 255] - 128
    pa = (x * 3 + phase + host_oracle.trunc_div(warp_y, 8)) & 255
    pb = (y * 3 - phase + host_oracle.trunc_div(warp_x, 8)) & 255
    a, b = host_oracle.SINE[pa], host_oracle.SINE[pb]
    ua, ub = a - 128, b - 128
    focus = abs(ua * ub)
    crossing = abs(a - b)
    return max(0, min(255, 20 + (a + b) // 16 + focus // 96 + crossing // 6))


def marble_no_cloud_index(x: int, y: int, phase: int) -> int:
    warp_x = host_oracle.trunc_div(
        host_oracle.SINE[(y * 2 + phase * 3) & 255] - 128, 8)
    warp_y = host_oracle.trunc_div(
        host_oracle.SINE[(x * 3 - phase * 2) & 255] - 128, 8)
    warp_diagonal = host_oracle.trunc_div(
        host_oracle.SINE[(x + y + phase * 2) & 255] - 128, 16)
    fiber_phase = (x * 2 + y * 3 + warp_x * 4 + warp_y * 3 +
                   warp_diagonal * 6 + phase) & 255
    grain_phase = (x * 5 - y * 2 + warp_x * 2 - warp_y * 4 + phase * 2) & 255
    ridge = 127 - abs(host_oracle.SINE[fiber_phase] - 128)
    grain = host_oracle.SINE[grain_phase]
    return max(0, min(255, 38 + ridge + grain // 3))


def render_rect(effect: str, controls: dict[str, int], frame: int,
                x0: int, y0: int, width: int, height: int) -> list[int]:
    if effect not in host_oracle.EFFECTS or x0 < 0 or y0 < 0 or width <= 0 or height <= 0 \
            or x0 + width > W or y0 + height > H:
        raise ValueError("Invalid native rectangle/effect")
    speed = min(8, controls["speed"])
    phase = (controls["phase"] + frame * speed) & 255
    field = two_wave_index if effect == "pool_caustics" else marble_no_cloud_index
    palette_effect = effect
    result = []
    for y in range(y0, y0 + height):
        for x in range(x0, x0 + width):
            source = field(x, y, phase)
            value = (source * controls["strength"] + 127) // 255
            result.append(host_oracle.palette(palette_effect,
                                             (value + controls["hue"]) & 255))
    return result
