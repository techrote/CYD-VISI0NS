from __future__ import annotations

import hashlib
import json
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SOURCE = ROOT / "src/population/solar_flux_voxel.cpp"
SINE_SOURCE = ROOT / "src/population/sine.cpp"
TABLES = ROOT / "src/population/solar_flux_voxel_tables.h"
PRESETS = 3
PATHS = 4
WIDTH = 320
HEIGHT = 240
FRAMES = 192
SEED = 0x5A17F10D
DEFAULT_SEED = 0x51A2F10D
FLARE = (0.0, 1.0, 0.5, 0.25, 0.75, 0.4)


def values_for_array(text: str, name: str) -> list[int]:
    match = re.search(rf"{name}\[\d+\]\s*=\s*\{{(.*?)\}};", text, re.S)
    if not match:
        raise ValueError(f"missing array {name}")
    return list(map(int, re.findall(r"-?\d+", match.group(1))))


def trunc_div(numerator: int, denominator: int) -> int:
    return numerator // denominator if numerator >= 0 else -((-numerator) // denominator)


def mix32(value: int) -> int:
    value &= 0xFFFFFFFF
    value ^= value >> 16
    value = (value * 0x7FEB352D) & 0xFFFFFFFF
    value ^= value >> 15
    value = (value * 0x846CA68B) & 0xFFFFFFFF
    return (value ^ (value >> 16)) & 0xFFFFFFFF


source_text = SOURCE.read_text(encoding="utf-8")
sine_table = values_for_array(SINE_SOURCE.read_text(encoding="utf-8"), "kSine")
upper_limb = values_for_array(TABLES.read_text(encoding="utf-8"), "kUpperLimbY")
filament_block = re.search(
    r"constexpr FilamentDef kFilaments\[3\]\[kPathCount\]\s*=\s*\{(.*?)\};",
    source_text,
    re.S,
)
if not filament_block:
    raise ValueError("cannot read kFilaments from current C++ source")
filaments = [tuple(map(int, match)) for match in re.findall(
    r"\{(-?\d+),(-?\d+),(-?\d+),(-?\d+),(-?\d+),(-?\d+)\}",
    filament_block.group(1),
)]
if len(sine_table) != 256 or len(upper_limb) != WIDTH or len(filaments) != PRESETS * PATHS:
    raise ValueError("source lookup or filament geometry count changed")


def sine(phase: int) -> int:
    phase &= 0xFFFFFFFF
    index = (phase >> 8) & 255
    a = sine_table[index]
    b = sine_table[(index + 1) & 255]
    return a + trunc_div((b - a) * (phase & 255), 256)


def make_path(preset: int, path: int, phase: int, flare_bias: int) -> tuple[int, int, int, int, int]:
    x0_base, x1_base, lift_base, offset, _far, bend = filaments[preset * PATHS + path]
    orbital = (phase + path * 71 + preset * 29) & 0xFFFFFFFF
    shift = (sine(orbital) * (5 + path)) >> 15
    x0 = max(0, min(WIDTH - 2, x0_base + shift))
    x1 = max(x0 + 1, min(WIDTH - 1, x1_base - trunc_div(shift, 2)))
    y0 = upper_limb[x0] + offset + ((sine(orbital + 9000) * 3) >> 15)
    y1 = upper_limb[x1] + offset + ((sine(orbital + 23000) * 3) >> 15)
    lift = max(1, lift_base + ((sine(orbital + 16000) * 5) >> 15) + flare_bias)
    span = x1 - x0
    inverse_span_q16 = (256 << 16) // span
    ys = []
    for x in range(x0, x1 + 1):
        t = ((x - x0) * inverse_span_q16) >> 16
        parabola = (4 * lift * t * (256 - t)) >> 16
        slow_phase = (x * 263 + orbital * 3 + path * 1777) & 0xFFFFFFFF
        fine_phase = (x * 907 + orbital * 11 + path * 4511) & 0xFFFFFFFF
        slow_bend = (sine(slow_phase) * bend) >> 15
        fine_bend = (sine(fine_phase) * (bend // 2 + 1)) >> 15
        lerped = (y0 * (256 - t) + y1 * t) >> 8
        ys.append(max(0, min(HEIGHT - 1, lerped - parabola + slow_bend + fine_bend)))
    first_active_row = max(0, min(ys) - 2)
    last_active_row = min(HEIGHT - 1, max(ys) + 2)
    active_rows = last_active_row - first_active_row + 1
    return x0, x1, active_rows, int(_far), len(ys)


def flare_bias(frame: int) -> int:
    value = FLARE[frame % len(FLARE)]
    return int((value - 0.5) * 16.0)


results = []
for preset in range(PRESETS):
    phase = mix32(SEED ^ DEFAULT_SEED) & 0xFFFF
    frames = []
    for frame in range(FRAMES):
        phase = (phase + 178 + preset * 11) & 0xFFFFFFFF
        active_total = 0
        old_overlay_calls = 0
        clipped_y_candidates = 0
        clipped_far_cell_mask_checks = 0
        total_x_span = 0
        for path in range(PATHS):
            x0, x1, active_rows, far, samples = make_path(preset, path, phase, flare_bias(frame))
            active_total += active_rows
            old_overlay_calls += WIDTH * active_rows
            candidates = (x1 - x0 + 1) * active_rows
            clipped_y_candidates += candidates
            if far:
                clipped_far_cell_mask_checks += ((x1 >> 2) - (x0 >> 2) + 1) * active_rows
            total_x_span += x1 - x0 + 1
        frames.append({
            "frame": frame,
            "active_path_rows": active_total,
            "old_overlay_path_calls_and_filament_y_reads": old_overlay_calls,
            "new_clipped_filament_y_candidates": clipped_y_candidates,
            "new_far_side_inside_mask_checks_cached_per_cell": clipped_far_cell_mask_checks,
            "sum_path_widths": total_x_span,
        })
    results.append({
        "preset": preset,
        "frames": frames,
        "summary": {
            key: {
                "min": min(int(row[key]) for row in frames),
                "mean": round(sum(int(row[key]) for row in frames) / len(frames), 2),
                "max": max(int(row[key]) for row in frames),
            }
            for key in (
                "active_path_rows",
                "old_overlay_path_calls_and_filament_y_reads",
                "new_clipped_filament_y_candidates",
                "new_far_side_inside_mask_checks_cached_per_cell",
                "sum_path_widths",
            )
        },
    })

summary = {
    "schema": 1,
    "scene": "solarflux",
    "scope": "C++ path-equation mirror; operation bounds only, not target timing",
    "seed": SEED,
    "frames_per_preset": FRAMES,
    "params": {"orbit_speed": 1.0, "flare_values": list(FLARE)},
    "old_path_mask_bit_tests_per_full_frame_row_render": WIDTH * HEIGHT * PATHS,
    "new_path_mask_bit_tests_per_full_frame_row_render": HEIGHT * PATHS,
    "mask_test_reduction_factor_for_one_full_width_span_per_row": (WIDTH * HEIGHT * PATHS) / (HEIGHT * PATHS),
    "path_mask_bit_test_bound_per_render_span": PATHS,
    "base_inside_silhouette_tests_per_full_frame_row_render": (WIDTH // 4) * HEIGHT,
    "candidate_x_span_bound": "sum per active path row of that path's inclusive x0..x1 width; reported per preset below",
    "presets": results,
    "target_fps": "not measured; no inference from operation counts",
}
(HERE / "path-work-counts.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
digest = hashlib.sha256((HERE / "path-work-counts.json").read_bytes()).hexdigest()
print(f"path work counts: {HERE / 'path-work-counts.json'} sha256={digest}")
print(f"full-frame path-mask bit tests: {summary['old_path_mask_bit_tests_per_full_frame_row_render']} -> {summary['new_path_mask_bit_tests_per_full_frame_row_render']}")
for result in results:
    summary = result["summary"]
    old_mean = summary["old_overlay_path_calls_and_filament_y_reads"]["mean"]
    new_mean = summary["new_clipped_filament_y_candidates"]["mean"]
    checks_mean = summary["new_far_side_inside_mask_checks_cached_per_cell"]["mean"]
    print(
        f"preset {result['preset']}: old path candidates mean={old_mean:.0f}, "
        f"clipped candidates mean={new_mean:.0f} max={summary['new_clipped_filament_y_candidates']['max']}, "
        f"far-side cached cell checks mean={checks_mean:.0f}"
    )
