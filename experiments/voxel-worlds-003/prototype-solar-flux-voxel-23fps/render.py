from __future__ import annotations

import argparse
import hashlib
import json
import math
from pathlib import Path
from PIL import Image, ImageDraw

WIDTH, HEIGHT = 320, 240
CENTER_X, CENTER_Y = 160, 126
RADIUS_X, RADIUS_Y = 108, 88
VOXEL = 4  # Deliberate 4x4 native-pixel solar cells; the 320x240 image is rendered directly.
GRID_W, GRID_H = WIDTH // VOXEL, HEIGHT // VOXEL
TABLE_SIZE = 256
SIN = tuple(round(math.sin(2 * math.pi * i / TABLE_SIZE) * 32767) for i in range(TABLE_SIZE))

# Hot, sunward palette. Space remains exact black; color is limited to 16 entries.
PALETTES = (
    ((81, 13, 1), (126, 22, 0), (164, 37, 0), (196, 57, 0),
     (222, 79, 0), (240, 109, 0), (248, 142, 3), (252, 171, 9),
     (255, 194, 24), (255, 212, 43), (255, 226, 73), (255, 236, 108),
     (255, 244, 146), (255, 248, 179), (255, 250, 209), (255, 253, 235)),
    ((89, 11, 0), (135, 20, 0), (173, 36, 0), (202, 55, 0),
     (226, 75, 0), (243, 103, 0), (251, 137, 2), (255, 167, 8),
     (255, 190, 18), (255, 209, 36), (255, 224, 66), (255, 235, 102),
     (255, 243, 142), (255, 248, 177), (255, 251, 207), (255, 253, 232)),
    ((70, 8, 0), (117, 17, 0), (156, 31, 0), (191, 50, 0),
     (219, 73, 0), (239, 102, 0), (249, 138, 1), (253, 169, 8),
     (255, 193, 19), (255, 212, 39), (255, 227, 70), (255, 237, 111),
     (255, 245, 152), (255, 250, 187), (255, 252, 216), (255, 254, 239)),
)
SPACE = (0, 0, 0)
FILAMENTS = (
    # x0, x1, lift, baseline offset, color, far-side, bend amplitude
    ((31, 174, 47, 5, (255, 105, 20), True, 3),
     (102, 292, 35, 9, (255, 150, 43), False, 4),
     (8, 143, 25, 11, (255, 78, 12), False, 3),
     (190, 315, 42, 4, (255, 181, 61), True, 3)),
    ((18, 160, 38, 7, (255, 112, 17), False, 5),
     (82, 305, 49, 4, (255, 176, 51), True, 3),
     (0, 123, 29, 13, (255, 82, 12), False, 4),
     (175, 319, 34, 9, (255, 140, 22), True, 5)),
    ((23, 186, 54, 3, (255, 99, 15), True, 4),
     (110, 317, 31, 10, (255, 190, 69), False, 4),
     (0, 135, 36, 5, (255, 130, 23), False, 5),
     (165, 307, 46, 7, (255, 164, 37), True, 3)),
)
SPOTS = ((14, 24, 4), (41, 37, 5), (29, 13, 3), (54, 22, 3))


def mix32(value: int) -> int:
    value &= 0xFFFFFFFF
    value ^= value >> 16
    value = (value * 0x7FEB352D) & 0xFFFFFFFF
    value ^= value >> 15
    value = (value * 0x846CA68B) & 0xFFFFFFFF
    return (value ^ (value >> 16)) & 0xFFFFFFFF


def make_material(seed: int = 0x51A2F10D) -> tuple[tuple[int, ...], ...]:
    """Create a deterministic 64x64 4-bit flash atlas with coherent plates."""
    rows = []
    for y in range(64):
        row = []
        for x in range(64):
            coarse = mix32(seed ^ ((x >> 3) * 0x045D9F3B) ^ ((y >> 3) * 0x27D4EB2D))
            fine = mix32(seed ^ ((x >> 1) * 0x9E3779B1) ^ ((y >> 1) * 0x85EBCA77))
            # Two coarse bits form broad voxel plates; two fine bits add sparse
            # faculae and pores without turning the surface into random speckle.
            fine_kind = (fine >> 30) & 3
            for sx, sy, radius in SPOTS:
                dx = min((x - sx) & 63, (sx - x) & 63)
                dy = min((y - sy) & 63, (sy - y) & 63)
                d2 = dx * dx + dy * dy
                if d2 < radius * radius:
                    fine_kind = 3 if d2 > (radius - 2) * (radius - 2) else 2
                    break
            row.append((((coarse >> 30) & 3) << 2) | fine_kind)
        rows.append(tuple(row))
    return tuple(rows)


MATERIAL = make_material()
RADIAL_X_Q = tuple(((gx * VOXEL + VOXEL // 2 - CENTER_X) ** 2 * 256) // (RADIUS_X * RADIUS_X)
                   for gx in range(GRID_W))
RADIAL_Y_Q = tuple(((gy * VOXEL + VOXEL // 2 - CENTER_Y) ** 2 * 256) // (RADIUS_Y * RADIUS_Y)
                   for gy in range(GRID_H))


def make_inside_mask() -> tuple[tuple[bool, ...], ...]:
    """Exact deterministic 1bpp silhouette, including the stepped limb jitter."""
    rows = []
    den = RADIUS_X * RADIUS_X * RADIUS_Y * RADIUS_Y
    for gy in range(GRID_H):
        py = gy * VOXEL + VOXEL // 2
        dy = py - CENTER_Y
        row = []
        for gx in range(GRID_W):
            px = gx * VOXEL + VOXEL // 2
            dx = px - CENTER_X
            exact = (dx * dx * RADIUS_Y * RADIUS_Y + dy * dy * RADIUS_X * RADIUS_X) * 256 // den
            edge_noise = int(mix32(gx * 0x9E3779B1 ^ gy * 0x85EBCA77 ^ 0xC001D00D) & 3) - 1
            row.append(exact <= 256 + edge_noise)
        rows.append(tuple(row))
    return tuple(rows)


INSIDE_MASK = make_inside_mask()


def sine(phase: int) -> int:
    return SIN[(phase >> 8) & 255]


def upper_limb_y(x: int) -> int:
    dx = x - CENTER_X
    rem = max(0, RADIUS_X * RADIUS_X - dx * dx)
    dy = math.isqrt((RADIUS_Y * RADIUS_Y * rem) // (RADIUS_X * RADIUS_X))
    return CENTER_Y - dy


def path_for(frame: int, preset: int, index: int) -> tuple[list[tuple[int, int]], dict[str, int | bool]]:
    x0_base, x1_base, lift_base, offset, _color, far_side, bend_amp = FILAMENTS[preset][index]
    orbital = (frame * (137 + preset * 11) + index * 71 + preset * 29) & 65535
    shift = (sine(orbital) * (5 + index) >> 15)
    x0 = max(0, min(WIDTH - 2, x0_base + shift))
    x1 = max(x0 + 1, min(WIDTH - 1, x1_base - shift // 2))
    y0 = upper_limb_y(x0) + offset + (sine(orbital + 9000) * 3 >> 15)
    y1 = upper_limb_y(x1) + offset + (sine(orbital + 23000) * 3 >> 15)
    lift = lift_base + (sine(orbital + 16000) * 5 >> 15)
    points = []
    for x in range(x0, x1 + 1):
        t = ((x - x0) << 8) // max(1, x1 - x0)
        parabola = (4 * lift * t * (256 - t)) >> 16
        slow_bend = (sine((x * 263 + orbital * 3 + index * 1777) & 65535) * bend_amp) >> 15
        fine_bend = (sine((x * 907 + orbital * 11 + index * 4511) & 65535) * (bend_amp // 2 + 1)) >> 15
        wave = slow_bend + fine_bend
        y = ((y0 * (256 - t) + y1 * t) >> 8) - parabola + wave
        points.append((x, y))
    meta = {"x0": x0, "x1": x1, "lift": lift, "far_side": far_side,
            "point_samples": len(points), "max_bend_px": bend_amp}
    return points, meta


def surface_color(q: int, material: int, light: int, preset: int) -> tuple[int, int, int]:
    # Radial bands make the photosphere convex; coarse plates shade by at most
    # one level and only a small fraction of fine cells become bright faculae.
    plate = ((material >> 2) & 3) - 1
    fine_kind = material & 3
    if fine_kind == 2:
        band = max(2, min(7, 5 + plate))
    else:
        facula = 1 if fine_kind == 3 else 0
        pore = -1 if fine_kind == 0 else 0
        band = max(0, min(15, 12 - ((q * 10) >> 8) + plate + facula + pore + light))
    return PALETTES[preset][band]


def render(frame: int, preset: int = 2) -> tuple[Image.Image, dict]:
    preset %= 3
    image = Image.new("RGB", (WIDTH, HEIGHT), SPACE)
    draw = ImageDraw.Draw(image)
    paths = [path_for(frame, preset, i) for i in range(4)]
    far_count = near_count = 0
    # Back-side arcs sit behind the convex limb; they peek above the globe.
    for i, (points, meta) in enumerate(paths):
        if meta["far_side"]:
            color = FILAMENTS[preset][i][4]
            draw.line(points, fill=(color[0] // 2, color[1] // 3, color[2] // 5), width=4, joint="curve")
            draw.line(points, fill=color, width=2, joint="curve")
            far_count += int(meta["point_samples"])

    cells_inside = face_pixels = texture_reads = 0
    # Surface longitude uses the same slow fixed-point orbital phase as the
    # target candidate: one material-cell step per ~7 frames at default speed.
    phase_cells = ((frame * (137 + preset * 11)) >> 10) & 63
    for gy in range(GRID_H):
        py = gy * VOXEL + VOXEL // 2
        y_term = RADIAL_Y_Q[gy]
        for gx in range(GRID_W):
            x_term = RADIAL_X_Q[gx]
            q = x_term + y_term
            # A one-bit flash mask preserves exact silhouette despite the
            # independent Q8 radial terms used for fast material shading.
            if not INSIDE_MASK[gy][gx]:
                continue
            px = gx * VOXEL + VOXEL // 2
            dx = px - CENTER_X
            dy = py - CENTER_Y
            u = (gx + phase_cells) & 63
            v = gy & 63
            material = MATERIAL[v][u]
            texture_reads += 1
            cells_inside += 1
            light = 1 if dx < -20 and dy < 0 else 0
            color = surface_color(q, material, light, preset)
            if material & 3 == 2:
                color = PALETTES[preset][max(2, min(7, 5 + ((material >> 2) & 3) - 1))]
            elif material & 3 == 3:
                color = PALETTES[preset][min(15, 9 + ((material >> 2) & 3))]
            x0, y0 = gx * VOXEL, gy * VOXEL
            x1, y1 = min(WIDTH - 1, x0 + VOXEL - 1), min(HEIGHT - 1, y0 + VOXEL - 1)
            draw.rectangle((x0, y0, x1, y1), fill=color)
            face_pixels += (x1 - x0 + 1) * (y1 - y0 + 1)

    # Front-side loops are brighter and add the parallax cue of a close orbit.
    for i, (points, meta) in enumerate(paths):
        if not meta["far_side"]:
            color = FILAMENTS[preset][i][4]
            halo = (min(255, color[0]), min(255, color[1] // 3 + 46), max(0, color[2] // 7))
            core = (255, min(255, color[1] + 71), min(180, color[2] + 30))
            draw.line(points, fill=halo, width=5, joint="curve")
            draw.line(points, fill=color, width=2, joint="curve")
            draw.line(points, fill=core, width=1, joint="curve")
            near_count += int(meta["point_samples"])

    # Tiny segmented amber limb rim, not a bloom or full-screen overlay.
    rim_hits = 0
    den = RADIUS_X * RADIUS_X * RADIUS_Y * RADIUS_Y
    for gy in range(GRID_H):
        py = gy * VOXEL + VOXEL // 2
        dy = py - CENTER_Y
        for gx in range(GRID_W):
            px = gx * VOXEL + VOXEL // 2
            dx = px - CENTER_X
            q_num = dx * dx * RADIUS_Y * RADIUS_Y + dy * dy * RADIUS_X * RADIUS_X
            q = q_num * 256 // den
            if 258 <= q <= 274 and ((gx + gy + frame // 3) & 3) == 0:
                draw.rectangle((gx * VOXEL, gy * VOXEL, gx * VOXEL + VOXEL - 1,
                                gy * VOXEL + VOXEL - 1), fill=(125, 28, 0))
                rim_hits += 1

    total_path_samples = sum(int(meta["point_samples"]) for _, meta in paths)
    counters = {
        "frame": frame, "preset": preset, "native_pixels": WIDTH * HEIGHT,
        "native_rgb565_bytes": WIDTH * HEIGHT * 2,
        "voxel_candidates": GRID_W * GRID_H, "voxel_cells_drawn": cells_inside,
        "texture_lookups": texture_reads, "voxel_face_pixels": face_pixels,
        "rim_voxels": rim_hits, "filament_paths": len(paths),
        "filament_column_samples": total_path_samples,
        "far_path_samples": far_count, "near_path_samples": near_count,
        "front_pixel_test_worst_case": WIDTH * HEIGHT * 4,
        # Includes the packed cell field, four fixed path arrays, row masks,
        # extrema, lifecycle data, and alignment for deterministic draw order.
        "estimated_target_state_bytes": 5232,
        "read_only_atlas_bytes_4bpp": 64 * 64 // 2,
        "read_only_radial_lut_bytes": GRID_W * 2 + GRID_H * 2 + 257,
        "read_only_silhouette_mask_bytes": (GRID_W * GRID_H + 7) // 8,
        "read_only_limb_y_table_bytes": WIDTH,
        "read_only_palette_bytes": 3 * 16 * 2,
        "read_only_filament_palette_bytes": 3 * 4 * 3 * 2,
        "read_only_scene_tables_bytes": 2048 + 537 + (GRID_W * GRID_H + 7) // 8 + WIDTH + 3 * 16 * 2 + 3 * 4 * 3 * 2,
        "fps_target_interval_us": 50000,
        "target_fps_qualification": "20 FPS engineering gate; not measured; host work counts are not ESP32 timing",
    }
    return image, counters


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> int:
    parser = argparse.ArgumentParser(description="Centered, starless voxel Sun and filament orbit study")
    parser.add_argument("--frames", type=int, default=72)
    parser.add_argument("--frame-ms", type=int, default=70)
    parser.add_argument("--preset", type=int, default=2, choices=(0, 1, 2))
    parser.add_argument("--outdir", type=Path, default=Path(__file__).resolve().parent)
    args = parser.parse_args()
    if args.frames < 2 or args.frames > 240:
        parser.error("--frames must be 2..240")
    args.outdir.mkdir(parents=True, exist_ok=True)
    counts = []
    rendered = []
    for frame in range(args.frames):
        im, c = render(frame, args.preset)
        rendered.append(im)
        counts.append(c)
    preview = rendered[0]
    preview.save(args.outdir / "preview.png", optimize=True)
    rendered[0].save(args.outdir / "motion.gif", save_all=True, append_images=rendered[1:],
                     duration=args.frame_ms, loop=0, optimize=False, disposal=2)
    sample_indices = sorted(set(round(i * (args.frames - 1) / 5) for i in range(6)))
    contact = Image.new("RGB", (WIDTH * 3, HEIGHT * 2), SPACE)
    for i, index in enumerate(sample_indices):
        contact.paste(rendered[index], ((i % 3) * WIDTH, (i // 3) * HEIGHT))
    contact.save(args.outdir / "orbit-contact-sheet.png", optimize=True)
    (args.outdir / "work-counts.json").write_text(json.dumps({
        "schema": 1, "renderer": "integer fixed-point host model; native 320x240 output",
        "frames": args.frames, "frame_ms": args.frame_ms, "preset": args.preset,
        "work": counts,
        "summary": {key: round(sum(int(row[key]) for row in counts) / len(counts), 2)
                    for key in ("native_pixels", "voxel_candidates", "voxel_cells_drawn",
                                "texture_lookups", "voxel_face_pixels", "filament_column_samples",
                                "front_pixel_test_worst_case", "estimated_target_state_bytes")},
        "timing_scope": "Python host renderer; no target FPS inference",
    }, indent=2) + "\n", encoding="utf-8")
    print(f"preview: {args.outdir / 'preview.png'} sha256={sha256(args.outdir / 'preview.png')}")
    print(f"frames: {args.frames} native 320x240; orbit-contact-sheet={args.outdir / 'orbit-contact-sheet.png'}")
    print(f"work counts: {args.outdir / 'work-counts.json'}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
