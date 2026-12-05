#!/usr/bin/env python3
"""Render Solar Flux as a native 320x240 convex voxel world."""

from __future__ import annotations

import argparse
import math
from pathlib import Path

from PIL import Image

WIDTH, HEIGHT = 320, 240
MAP = 128
FOCAL = 160.0
HORIZON = 134
MAX_DEPTH = 112
CENTER_X = CENTER_Y = 64.0
DOME_RADIUS = 58.0
DOME_HEIGHT = 32.0
CAMERA_RADIUS = 102.0
CAMERA_ALTITUDE = 24.0
LOOK_TANGENT = 0.0
FILAMENT_FIRST = 136

AIR, PHOTOSPHERE, HOT_CELL, SUNSPOT, FACULA, LIMB = range(6)

MATERIAL_RGB = {
    PHOTOSPHERE: (255, 196, 45),
    HOT_CELL: (255, 228, 84),
    SUNSPOT: (88, 22, 13),
    FACULA: (255, 248, 164),
    LIMB: (255, 127, 24),
}
SPOTS = ((CENTER_X + 44.0, CENTER_Y - 25.0, 4.6, 3.4),
         (CENTER_X + 48.0, CENTER_Y + 13.0, 4.8, 4.4),
         (CENTER_X - 41.0, CENTER_Y - 22.0, 5.1, 3.9),
         (CENTER_X - 49.0, CENTER_Y + 18.0, 4.3, 4.8))


def hash8(x: int, y: int, seed: int = 0x50A1) -> int:
    value = (x * 0x45D9F3B) ^ (y * 0x119DE1F3) ^ seed
    value &= 0xFFFFFFFF
    value ^= value >> 16
    value = (value * 0x7FEB352D) & 0xFFFFFFFF
    value ^= value >> 15
    value = (value * 0x846CA68B) & 0xFFFFFFFF
    value ^= value >> 16
    return value & 255


def smooth_noise(x: int, y: int, scale: int, seed: int) -> int:
    gx, gy = x // scale, y // scale
    fx = (x % scale) * 256 // scale
    fy = (y % scale) * 256 // scale
    fx = fx * fx * (768 - 2 * fx) // 65536
    fy = fy * fy * (768 - 2 * fy) // 65536
    period = MAP // scale

    def corner(cx: int, cy: int) -> int:
        return hash8(cx % period, cy % period, seed)

    top = (corner(gx, gy) * (256 - fx) + corner(gx + 1, gy) * fx) >> 8
    bottom = (corner(gx, gy + 1) * (256 - fx) + corner(gx + 1, gy + 1) * fx) >> 8
    return (top * (256 - fy) + bottom * fy) >> 8


def dome_height_at_radius(radius: float) -> int:
    if radius >= DOME_RADIUS:
        return 0
    dome = math.sqrt(max(0.0, 1.0 - (radius * radius) / (DOME_RADIUS * DOME_RADIUS)))
    return round(DOME_HEIGHT * dome)


def dome_height_continuous(radius: float) -> float:
    if radius >= DOME_RADIUS:
        return 0.0
    return DOME_HEIGHT * math.sqrt(max(0.0, 1.0 - (radius * radius) / (DOME_RADIUS * DOME_RADIUS)))


def granule_at(x: int, y: int) -> tuple[float, int]:
    """Return distance to a jittered convective cell edge and its seed."""
    spacing = 7
    gx, gy = x // spacing, y // spacing
    nearest = second = 1 << 30
    owner = 0
    for cy in range(gy - 1, gy + 2):
        for cx in range(gx - 1, gx + 2):
            px = cx * spacing + hash8(cx, cy, 0xA11C) % spacing
            py = cy * spacing + hash8(cx, cy, 0xE771) % spacing
            dx, dy = x - px, y - py
            distance = dx * dx + dy * dy
            if distance < nearest:
                second, nearest, owner = nearest, distance, hash8(cx, cy, 0x51A5)
            elif distance < second:
                second = distance
    edge = math.sqrt(second) - math.sqrt(nearest)
    return edge, owner


def sample_height(heights: list[int], x: float, y: float) -> int:
    ix, iy = int(round(x)), int(round(y))
    if not (0 <= ix < MAP and 0 <= iy < MAP):
        return 0
    return heights[iy * MAP + ix]


def build_world() -> tuple[list[int], list[int], list[int]]:
    """Build a terraced convex cap, reversing the Amber Rift radial profile."""
    heights = [0] * (MAP * MAP)
    materials = [AIR] * (MAP * MAP)
    shades = [0] * (MAP * MAP)

    for y in range(MAP):
        for x in range(MAP):
            dx, dy = x - CENTER_X, y - CENTER_Y
            radius = math.hypot(dx, dy)
            if radius >= DOME_RADIUS:
                continue

            broad = smooth_noise(x, y, 16, 0xF10A)
            detail = smooth_noise(x, y, 4, 0x51A2)
            edge, cell = granule_at(x, y)
            height = dome_height_at_radius(radius)

            # Broad irregular terracing gives the convex photosphere the same
            # voxel readability as the canyon worlds without a perfect cone.
            ridge = (broad - 128) // 56 + (detail - 128) // 140 + (cell % 3) - 1
            height = max(1, min(DOME_HEIGHT + 4, ((height + ridge + 1) // 2) * 2))

            material = PHOTOSPHERE
            if radius > DOME_RADIUS * 0.985:
                material = LIMB
            elif edge < 0.58:
                material = SUNSPOT
                height = max(1, height - 1)
            elif detail > 216 or (broad > 207 and cell % 2 == 0):
                material = FACULA
                height = min(DOME_HEIGHT + 4, height + 1)
            elif cell % 4 in (0, 1) or broad > 164:
                material = HOT_CELL
                height = min(DOME_HEIGHT + 4, height + 1)

            # Four deliberate, shallow active regions provide recognizable
            # sunspots surrounded by brighter facular rims.
            for sx, sy, rx, ry in SPOTS:
                qx, qy = (x - sx) / rx, (y - sy) / ry
                d2 = qx * qx + qy * qy
                if d2 < 0.50:
                    material = SUNSPOT
                    height = max(1, height - 2)
                    break
                if d2 < 1.15:
                    material = FACULA
                    height = min(DOME_HEIGHT + 4, height + 1)

            index = y * MAP + x
            heights[index] = height
            materials[index] = material

    # Radial self-emission darkens the limb; mild directional relief keeps
    # local terraces readable while the surface remains luminous.
    for y in range(1, MAP - 1):
        for x in range(1, MAP - 1):
            index = y * MAP + x
            if materials[index] == AIR:
                continue
            radius = math.hypot(x - CENTER_X, y - CENTER_Y)
            radial = 7 - int(radius * 3.0 / DOME_RADIUS)
            hx = heights[index + 1] - heights[index - 1]
            hy = heights[index + MAP] - heights[index - MAP]
            relief = max(-2, min(2, (-hx + hy) // 9))
            shades[index] = max(1, min(7, radial + relief))
    return heights, materials, shades


def palette() -> list[int]:
    colors: list[tuple[int, int, int]] = [
        (2, 3, 9), (23, 34, 66), (41, 72, 120), (77, 112, 165),
        (116, 155, 202), (152, 181, 218), (205, 220, 234), (255, 239, 205),
    ]
    colors.extend([(0, 0, 0)] * (16 - len(colors)))
    for material in range(PHOTOSPHERE, LIMB + 1):
        base = MATERIAL_RGB[material]
        for fog in range(3):
            for shade in range(8):
                light = 0.37 + shade * 0.09
                fog_mix = (0.0, 0.11, 0.27)[fog]
                colors.append(tuple(round(base[c] * light * (1.0 - fog_mix)
                                          + (18, 7, 5)[c] * fog_mix)
                                     for c in range(3)))
    colors.extend((
        (153, 45, 13), (231, 93, 20), (255, 206, 94), (255, 239, 169),
        (31, 88, 150), (47, 155, 210), (135, 220, 247), (205, 245, 255),
    ))
    colors = colors[:256]
    while len(colors) < 256:
        colors.append((0, 0, 0))
    flat: list[int] = []
    for r, g, b in colors:
        # Quantize the palette to the CYD panel's 5-6-5 channels.
        flat.extend((((r >> 3) << 3) | ((r >> 3) >> 2),
                     ((g >> 2) << 2) | ((g >> 2) >> 4),
                     ((b >> 3) << 3) | ((b >> 3) >> 2)))
    return flat


PALETTE = palette()


def terrain_color_index(material: int, shade: int, depth: int) -> int:
    fog = min(2, max(0, (depth - 13) // 34))
    return 16 + (material - 1) * 24 + fog * 8 + max(0, min(7, shade))


def make_filaments(heights: list[int]) -> list[tuple[float, int, list[tuple[float, float, float]]]]:
    """Make irregular, world-anchored arches rising from active regions."""
    paths = []
    twists = (-0.28, 0.09, 0.27, -0.14)
    spans = (31.0, 23.0, 27.0, 20.0)
    lifts = (14.0, 10.5, 13.0, 11.3)
    ripple_amplitudes = (1.3, 0.65, 1.0, 1.45)
    phases = (0.35, 1.9, 3.45, 4.65)
    for spot_index, (spot_x, spot_y, radius_x, radius_y) in enumerate(SPOTS):
        radial_length = math.hypot(spot_x - CENTER_X, spot_y - CENTER_Y)
        radial_x = (spot_x - CENTER_X) / radial_length
        radial_y = (spot_y - CENTER_Y) / radial_length
        tangent_x, tangent_y = -radial_y, radial_x
        phi = math.atan2(spot_y - CENTER_Y, spot_x - CENTER_X)
        twist = twists[spot_index]
        axis_x = tangent_x * math.cos(twist) + radial_x * math.sin(twist)
        axis_y = tangent_y * math.cos(twist) + radial_y * math.sin(twist)
        span = spans[spot_index]
        lift = lifts[spot_index]
        path_phase = phases[spot_index]
        ripple_amplitude = ripple_amplitudes[spot_index]
        points = []
        for step in range(49):
            t = step / 48.0
            arch = math.sin(math.pi * t)
            ripple = math.sin(2.0 * math.pi * t + path_phase)
            along = (t - 0.5) * span
            inward = (-0.82 - 0.17 * spot_index) * arch + 0.24 * ripple
            x = spot_x + axis_x * along + radial_x * inward
            y = spot_y + axis_y * along + radial_y * inward
            terrain = max(dome_height_continuous(math.hypot(x - CENTER_X, y - CENTER_Y)),
                          float(sample_height(heights, x, y)))
            # The endpoints touch the facular rim; a broad uneven arch rises
            # over the spot and travels tangentially with the orbiting camera.
            z = (terrain + 0.7 + lift * arch + ripple_amplitude * arch * ripple
                 + 0.38 * arch * math.sin(3.0 * math.pi * t + path_phase))
            points.append((x, y, z))
        paths.append((phi, spot_index, points))
    return paths


def camera_basis(theta: float):
    radial_x, radial_y = math.cos(theta), math.sin(theta)
    tangent_x, tangent_y = math.sin(theta), -math.cos(theta)
    direction_x = -radial_x * math.cos(LOOK_TANGENT) + tangent_x * math.sin(LOOK_TANGENT)
    direction_y = -radial_y * math.cos(LOOK_TANGENT) + tangent_y * math.sin(LOOK_TANGENT)
    right_x = tangent_x * math.cos(LOOK_TANGENT) + radial_x * math.sin(LOOK_TANGENT)
    right_y = tangent_y * math.cos(LOOK_TANGENT) + radial_y * math.sin(LOOK_TANGENT)
    return direction_x, direction_y, right_x, right_y


def render_terrain(world: tuple[list[int], list[int], list[int]], frame: int,
                   frames: int) -> tuple[bytearray, tuple[float, ...]]:
    heights, materials, shades = world
    phase = 2.0 * math.pi * frame / frames
    theta = -phase
    # The radial wobble gives nearby features visible parallax without changing
    # the orbit path into a large zoom. Altitude varies independently by a few
    # world units; both are deterministic at any requested frame.
    camera_radius = CAMERA_RADIUS + 0.7 * math.sin(2.0 * phase + 0.25)
    cam_x = CENTER_X + camera_radius * math.cos(theta)
    cam_y = CENTER_Y + camera_radius * math.sin(theta)
    direction_x, direction_y, right_x, right_y = camera_basis(theta)
    eye = CAMERA_ALTITUDE + 0.9 * math.sin(2.0 * phase + 0.8)
    pixels = bytearray(WIDTH * HEIGHT)

    for screen_x in range(WIDTH):
        ray_offset = (screen_x - WIDTH / 2.0) / FOCAL
        ray_scale = math.sqrt(1.0 + ray_offset * ray_offset)
        ray_x = (direction_x + ray_offset * right_x) / ray_scale
        ray_y = (direction_y + ray_offset * right_y) / ray_scale
        forward_scale = ray_scale
        ceiling = HEIGHT
        for distance in range(1, MAX_DEPTH + 1):
            wx = int(cam_x + ray_x * distance)
            wy = int(cam_y + ray_y * distance)
            if not (0 <= wx < MAP and 0 <= wy < MAP):
                # An orbital camera can begin outside the heightfield; keep
                # marching until its forward ray enters the mapped surface.
                continue
            index = wy * MAP + wx
            material = materials[index]
            if material == AIR:
                continue
            forward_depth = distance / forward_scale
            top = HORIZON + int((eye - heights[index]) * FOCAL / forward_depth)
            top = max(0, top)
            if top >= ceiling:
                continue
            color_index = terrain_color_index(material, shades[index], int(forward_depth))
            for screen_y in range(top, ceiling):
                pixels[screen_y * WIDTH + screen_x] = color_index
            ceiling = top
            if ceiling == 0:
                break
    return pixels, (cam_x, cam_y, theta, eye, direction_x, direction_y, right_x, right_y)


def wrap_angle(angle: float) -> float:
    return (angle + math.pi) % (2.0 * math.pi) - math.pi


def occlusion_clear(heights: list[int], camera, world_x: float, world_y: float,
                    world_z: float, forward_depth: float, lateral: float,
                    screen_y: float) -> bool:
    cam_x, cam_y, _, eye, direction_x, direction_y, right_x, right_y = camera
    surface = sample_height(heights, world_x, world_y)
    if world_z <= surface:
        return False
    offset = lateral / forward_depth
    ray_x = direction_x + offset * right_x
    ray_y = direction_y + offset * right_y
    # Sparse 2-unit tests reject far-side arches hidden behind the voxel limb.
    for depth in range(2, max(2, int(forward_depth) - 1), 2):
        wx = int(cam_x + ray_x * depth)
        wy = int(cam_y + ray_y * depth)
        if not (0 <= wx < MAP and 0 <= wy < MAP):
            continue
        height = heights[wy * MAP + wx]
        if height == 0:
            continue
        blocker_top = HORIZON + (eye - height) * FOCAL / depth
        if blocker_top <= screen_y:
            return False
    return True


def plot_index(pixels: bytearray, x: int, y: int, color: int) -> None:
    if 0 <= x < WIDTH and 0 <= y < HEIGHT:
        pixels[y * WIDTH + x] = color


def bresenham(pixels: bytearray, a: tuple[int, int], b: tuple[int, int],
              halo: int, strand: int, core: int) -> None:
    x0, y0 = a
    x1, y1 = b
    dx, sx = abs(x1 - x0), (1 if x0 < x1 else -1)
    dy, sy = -abs(y1 - y0), (1 if y0 < y1 else -1)
    error = dx + dy
    step = 0
    while True:
        # A compact, warm two-pixel halo keeps the filaments distinct against
        # the photosphere while writing directly into the indexed frame.
        plot_index(pixels, x0 + 1, y0, halo)
        plot_index(pixels, x0 - 1, y0, halo)
        plot_index(pixels, x0, y0 + 1, halo)
        plot_index(pixels, x0, y0 - 1, halo)
        plot_index(pixels, x0, y0, core if step % 3 == 0 else strand)
        if x0 == x1 and y0 == y1:
            break
        twice = 2 * error
        if twice >= dy:
            error += dy
            x0 += sx
        if twice <= dx:
            error += dx
            y0 += sy
        step += 1


def draw_filaments(pixels: bytearray, heights: list[int], camera,
                   loops: list[tuple[float, int, list[tuple[float, float, float]]]]) -> None:
    cam_x, cam_y, theta, eye, direction_x, direction_y, right_x, right_y = camera
    for phi, loop_index, points in loops:
        if abs(wrap_angle(phi - theta)) > 1.18:
            continue
        visible: list[tuple[int, int] | None] = []
        for world_x, world_y, world_z in points:
            rel_x, rel_y = world_x - cam_x, world_y - cam_y
            forward_depth = rel_x * direction_x + rel_y * direction_y
            if forward_depth <= 1.0 or forward_depth > MAX_DEPTH:
                visible.append(None)
                continue
            lateral = rel_x * right_x + rel_y * right_y
            sx = WIDTH / 2.0 + lateral * FOCAL / forward_depth
            sy = HORIZON + (eye - world_z) * FOCAL / forward_depth
            ix, iy = int(round(sx)), int(round(sy))
            if not (0 <= ix < WIDTH and 0 <= iy < HEIGHT):
                visible.append(None)
                continue
            if not occlusion_clear(heights, camera, world_x, world_y, world_z,
                                  forward_depth, lateral, sy):
                visible.append(None)
                continue
            visible.append((ix, iy))

        # The supplied WIP uses warm chromatic plasma arcs. Keep the main
        # strands orange/gold and reserve the hottest palette entries for a
        # crisp intermittent core; no cool accent competes with the Sun.
        if loop_index % 2 == 0:
            halo, strand, core = FILAMENT_FIRST, FILAMENT_FIRST + 1, FILAMENT_FIRST + 3
        else:
            halo, strand, core = FILAMENT_FIRST + 1, FILAMENT_FIRST + 2, FILAMENT_FIRST + 3
        for first, second in zip(visible, visible[1:]):
            if first is not None and second is not None:
                bresenham(pixels, first, second, halo, strand, core)


def render(frame: int, frames: int = 144,
           world: tuple[list[int], list[int], list[int]] | None = None,
           loops: list[tuple[float, int, list[tuple[float, float, float]]]] | None = None) -> Image.Image:
    if world is None:
        world = build_world()
    heights, _, _ = world
    if loops is None:
        loops = make_filaments(heights)
    pixels, camera = render_terrain(world, frame, frames)
    draw_filaments(pixels, heights, camera, loops)
    image = Image.frombytes("P", (WIDTH, HEIGHT), bytes(pixels))
    image.putpalette(PALETTE)
    return image.convert("RGB")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=int, default=144)
    parser.add_argument("--frame-ms", type=int, default=50)
    parser.add_argument("--outdir", type=Path, default=Path(__file__).resolve().parent)
    args = parser.parse_args()
    if not 1 <= args.frames <= 240:
        parser.error("--frames must be between 1 and 240")
    args.outdir.mkdir(parents=True, exist_ok=True)
    world = build_world()
    loops = make_filaments(world[0])
    frames = [render(index, args.frames, world, loops) for index in range(args.frames)]
    frames[0].save(args.outdir / "preview.png")
    frames[0].save(args.outdir / "motion.gif", save_all=True,
                   append_images=frames[1:], duration=args.frame_ms,
                   loop=0, disposal=2, optimize=False)
    print(f"Wrote native {WIDTH}x{HEIGHT} RGB565-quantized preview and {len(frames)} frames")


if __name__ == "__main__":
    main()
