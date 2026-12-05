#!/usr/bin/env python3
"""Native 320x240 indexed-colour jungle flythrough study."""

from __future__ import annotations

import argparse
import math
from pathlib import Path

from PIL import Image, ImageDraw

WIDTH, HEIGHT = 320, 240
HORIZON = 101
FOCAL = 174.0
EYE_ABOVE_GROUND = 1.58
PALETTE = [
    (4, 14, 19), (6, 21, 27), (8, 30, 35), (12, 42, 45),
    (18, 55, 55), (29, 70, 64), (54, 86, 70), (101, 122, 91),
    (16, 25, 24), (23, 34, 29), (30, 45, 33), (40, 55, 36),
    (54, 66, 39), (72, 78, 43), (95, 94, 51), (127, 116, 67),
    (24, 20, 17), (42, 29, 21), (66, 42, 27), (105, 70, 39),
    (8, 27, 23), (11, 39, 30), (16, 52, 35), (25, 68, 40),
    (39, 84, 46), (61, 103, 54), (89, 119, 65), (128, 139, 81),
    (26, 42, 30), (47, 68, 37), (173, 153, 92), (129, 167, 134),
]


def smooth(t: float) -> float:
    return t * t * (3.0 - 2.0 * t)


def hash01(x: int, z: int, salt: int = 0) -> float:
    n = (x * 0x1F123BB5 + z * 0x5F356495 + salt * 0x6C8E9CF5) & 0xFFFFFFFF
    n ^= n >> 15
    n = (n * 0x2C1B3C6D) & 0xFFFFFFFF
    n ^= n >> 12
    n = (n * 0x297A2D39) & 0xFFFFFFFF
    n ^= n >> 15
    return n / 4294967295.0


def value_noise(x: float, z: float, scale: float, salt: int = 0) -> float:
    x /= scale
    z /= scale
    ix, iz = math.floor(x), math.floor(z)
    fx, fz = smooth(x - ix), smooth(z - iz)
    a = hash01(ix, iz, salt)
    b = hash01(ix + 1, iz, salt)
    c = hash01(ix, iz + 1, salt)
    d = hash01(ix + 1, iz + 1, salt)
    return (a + (b - a) * fx) * (1.0 - fz) + (c + (d - c) * fx) * fz


def path_center(z: float) -> float:
    return 1.18 * math.sin(z * 0.076) + 0.56 * math.sin(z * 0.031 + 1.7)


def path_yaw(z: float) -> float:
    slope = 1.18 * 0.076 * math.cos(z * 0.076) + 0.56 * 0.031 * math.cos(z * 0.031 + 1.7)
    return math.atan(slope)


def terrain_height(x: float, z: float) -> float:
    broad = value_noise(x, z, 17.0, 11) - 0.5
    small = value_noise(x, z, 6.0, 19) - 0.5
    mound = max(0.0, value_noise(x, z, 10.0, 33) - 0.72) * 1.5
    return 0.22 + broad * 0.72 + small * 0.24 + mound


def make_palette() -> list[int]:
    flat = [component for rgb in PALETTE for component in rgb]
    flat.extend([0] * (768 - len(flat)))
    return flat


def project(wx: float, wy: float, wz: float, camera_x: float, camera_z: float,
            yaw: float, eye_y: float) -> tuple[float, float, float] | None:
    dx, dz = wx - camera_x, wz - camera_z
    c, s = math.cos(yaw), math.sin(yaw)
    side = dx * c - dz * s
    forward = dz * c + dx * s
    if forward < 1.1:
        return None
    sx = WIDTH * 0.5 + FOCAL * side / forward
    sy = HORIZON - FOCAL * (wy - eye_y) / forward
    return sx, sy, forward


def ground_colour(wx: float, wz: float, depth: float) -> int:
    lateral = abs(wx - path_center(wz))
    patch = value_noise(wx, wz, 2.6, 41)
    leaf = value_noise(wx, wz, 7.0, 47)
    damp = value_noise(wx, wz, 1.15, 59)

    if lateral < 1.65:
        band = 2 if damp > 0.68 else (3 if damp > 0.40 else 4)
    elif lateral < 3.0:
        band = 3 if patch < 0.58 else 4
    elif leaf > 0.68:
        band = 5 if patch < 0.65 else 6
    elif leaf < 0.37:
        band = 2 if patch > 0.53 else 3
    else:
        band = 3 if patch < 0.55 else 4

    # Distance haze reduces harsh near/far texture jumps while retaining the
    # dark green corridor visible between trunks.
    if depth > 48.0:
        return 10 if band < 4 else 11
    if depth > 28.0:
        return min(13, 9 + band // 2)
    if depth < 7.0 and damp > 0.82:
        return 12
    return 8 + band


def render_ground(image: Image.Image, camera_x: float, camera_z: float,
                  yaw: float, eye_y: float) -> None:
    pix = image.load()
    c, s = math.cos(yaw), math.sin(yaw)
    for sy in range(HORIZON + 1, HEIGHT):
        delta = sy - HORIZON
        depth = FOCAL * EYE_ABOVE_GROUND / delta
        for sx in range(WIDTH):
            ray_side = (sx - WIDTH * 0.5) / FOCAL
            wx = camera_x + depth * (ray_side * c + s)
            wz = camera_z + depth * (c - ray_side * s)
            h = terrain_height(wx, wz)
            corrected = FOCAL * max(0.32, eye_y - h) / delta
            wx = camera_x + corrected * (ray_side * c + s)
            wz = camera_z + corrected * (c - ray_side * s)
            pix[sx, sy] = ground_colour(wx, wz, corrected)


def make_sky(image: Image.Image, camera_z: float) -> None:
    draw = ImageDraw.Draw(image)
    # A softly lit, irregular horizon peeks between the canopy layers.
    breath = int(2 * math.sin(camera_z * 0.08))
    stops = [
        (0, 0), (28, 1), (56, 2), (78, 3), (91 + breath, 4),
        (HORIZON, 5),
    ]
    for (y0, a), (y1, b) in zip(stops, stops[1:]):
        for y in range(y0, min(y1 + 1, HORIZON + 1)):
            t = (y - y0) / max(1, y1 - y0)
            idx = a if t < 0.5 else b
            draw.line((0, y, WIDTH, y), fill=idx)

    # A couple of pale, broken light paths through a canopy opening. They are
    # drawn into the sky layer so trunks and leaves occlude them correctly.
    base_x = int(156 + 20 * math.sin(camera_z * 0.06))
    for k, width in enumerate((3, 2)):
        x0 = base_x + (k * 2 - 1) * 8
        draw.polygon([(x0, 39 + k * 9), (x0 + width, 39 + k * 9),
                      (x0 + 16 + k * 5, HORIZON),
                      (x0 + 10 + k * 4, HORIZON)], fill=4 if k == 0 else 5)
    # Warm mist in the distant opening supplies a visible vanishing point.
    pix = image.load()
    for y in range(70, HORIZON + 1):
        for x in range(96, 225):
            dx = (x - 160.0) / 64.0
            dy = (y - 92.0) / 27.0
            r2 = dx * dx + dy * dy
            if r2 < 1.0:
                pix[x, y] = 7 if r2 < 0.26 else (6 if r2 < 0.58 else 5)


def instance_list(camera_x: float, camera_z: float) -> list[dict]:
    items: list[dict] = []
    first_row = math.floor((camera_z + 3.0) / 5.2)
    last_row = math.floor((camera_z + 83.0) / 5.2)
    for row in range(first_row, last_row + 1):
        z = row * 5.2 + (hash01(row, 0, 101) - 0.5) * 1.5
        center = path_center(z)
        row_shift = (hash01(row, 0, 105) - 0.5) * 3.2
        for col in range(-5, 6):
            if hash01(row, col, 103) < 0.12:
                continue
            x = col * 4.35 + row_shift + (hash01(row, col, 107) - 0.5) * 2.2 + center * 0.18
            local_z = z - camera_z
            if local_z < 24.0 and abs(x - center) < 2.7:
                continue
            species = int(hash01(row, col, 109) * 4.0)
            if species == 0:  # emergent, narrow-crowned trees
                height, radius, crown_h = 13.0 + hash01(row, col, 1091) * 4.0, 2.7 + hash01(row, col, 113) * 1.4, 2.7 + hash01(row, col, 127) * 1.5
            elif species == 1:  # broad, low crowns
                height, radius, crown_h = 8.5 + hash01(row, col, 1091) * 3.2, 4.0 + hash01(row, col, 113) * 2.1, 3.0 + hash01(row, col, 127) * 1.9
            elif species == 2:  # heavy buttress trees
                height, radius, crown_h = 10.0 + hash01(row, col, 1091) * 4.3, 3.2 + hash01(row, col, 113) * 2.2, 3.6 + hash01(row, col, 127) * 2.3
            else:  # tall, open palm-like crowns
                height, radius, crown_h = 12.0 + hash01(row, col, 1091) * 4.5, 3.1 + hash01(row, col, 113) * 1.8, 2.2 + hash01(row, col, 127) * 1.1
            items.append({
                "kind": "tree", "x": x, "z": z,
                "height": height, "radius": radius, "crown_h": crown_h,
                "species": species,
                "lean": (hash01(row, col, 131) - 0.5) * 2.4,
                "seed": row * 31 + col * 17,
            })

    # Broad-leaf understory frames the path, with gaps so that the ground and
    # forward movement remain visible.
    fern_row = math.floor((camera_z + 1.5) / 3.8)
    fern_last = math.floor((camera_z + 25.0) / 3.8)
    for row in range(fern_row, fern_last + 1):
        z = row * 3.8 + (hash01(row, 0, 211) - 0.5) * 0.8
        center = path_center(z)
        for side in (-1, 1):
            if hash01(row, side, 223) < 0.18:
                continue
            x = center + side * (2.0 + hash01(row, side, 227) * 4.6)
            items.append({"kind": "fern", "x": x, "z": z,
                          "height": 1.4 + hash01(row, side, 229) * 1.2,
                          "radius": 1.0 + hash01(row, side, 233) * 0.9,
                          "seed": row * 13 + side})
    return items


def canopy_poly(draw: ImageDraw.ImageDraw, tree: dict, camera_x: float,
                camera_z: float, yaw: float, eye_y: float, depth: float) -> None:
    x, z = tree["x"], tree["z"]
    ground = terrain_height(x, z)
    base_y = ground
    h, radius, crown_h = tree["height"], tree["radius"], tree["crown_h"]
    crown_y = base_y + h * 0.72
    crown_x = x + tree.get("lean", 0.0) * 1.08
    seed = tree["seed"]

    def color_band(offset: int = 0) -> int:
        if depth > 43:
            return 20 + (seed % 2)
        if depth > 25:
            return 21 + (seed % 3)
        if depth > 13:
            return 22 + ((seed + offset) % 4)
        return 23 + ((seed + offset) % 5)

    def blob(cx: float, cy: float, cz: float, rx: float, ry: float,
             shade: int, phase: float) -> None:
        points = []
        for i in range(14):
            a = i * (2.0 * math.pi / 14.0) + phase
            wobble = 0.78 + 0.28 * hash01(seed + i, shade, 307)
            p = project(cx + math.cos(a) * rx * wobble,
                        cy + math.sin(a) * ry * wobble,
                        cz + math.sin(a * 1.7) * rx * 0.10,
                        camera_x, camera_z, yaw, eye_y)
            if p:
                points.append((int(p[0]), int(p[1])))
        if len(points) >= 3:
            draw.polygon(points, fill=shade)

    # Several uneven crowns merge into one irregular canopy, rather than a
    # row of identical balls or cones.
    blob(crown_x, crown_y, z, radius, crown_h, color_band(0), hash01(seed, 0, 313) * 6.28)
    species = tree.get("species", 1)
    if species == 3:
        # Palm-like crown: unequal, long blades radiating from a high crown.
        for i in range(7):
            a = i * (math.tau / 7.0) + hash01(seed, i, 311) * 0.35
            tip_r = radius * (0.82 + 0.26 * hash01(seed, i, 315))
            tip_y = crown_y + crown_h * (0.22 + 0.44 * math.sin(a + 0.75))
            points = []
            for t, sign in ((0.06, -1), (0.43, -1), (0.72, -1), (1.0, 0),
                            (0.72, 1), (0.43, 1), (0.06, 1)):
                px = crown_x + math.cos(a) * tip_r * t + sign * radius * 0.09 * math.sin(t * math.pi)
                pz = z + math.sin(a) * tip_r * 0.47 * t
                py = crown_y + (tip_y - crown_y) * t + crown_h * 0.14 * math.sin(t * math.pi)
                pp = project(px, py, pz, camera_x, camera_z, yaw, eye_y)
                if pp:
                    points.append((int(pp[0]), int(pp[1])))
            if len(points) >= 3:
                draw.polygon(points, fill=24 + (seed + i) % 3)
        blob(crown_x, crown_y + crown_h * 0.12, z, radius * 0.35, crown_h * 0.30,
             color_band(1), 0.6)
    else:
        lobe_count = 2 if species != 0 else 1
        if lobe_count:
            blob(crown_x - radius * 0.42, crown_y + crown_h * 0.10, z + radius * 0.10,
                 radius * 0.57, crown_h * 0.67, color_band(1), 0.7)
        if species != 0 and seed % 3 != 0:
            blob(crown_x + radius * 0.38, crown_y - crown_h * 0.04, z - radius * 0.14,
                 radius * 0.61, crown_h * 0.72, color_band(2), 2.1)
    # Sunlit outer lobes provide leaf texture in the near canopy.
    if depth < 27:
        for k in range(3):
            a = k * 2.11 + (seed % 11) * 0.13
            lx = crown_x + math.cos(a) * radius * 0.61
            lz = z + math.sin(a) * radius * 0.28
            ly = crown_y + crown_h * (0.25 + 0.11 * math.sin(a))
            blob(lx, ly, lz, radius * 0.22, crown_h * 0.18,
                 25 + (seed + k) % 3, a)
    if depth < 38:
        for k in range(5):
            a = k * 1.37 + (seed % 7) * 0.21
            lx = crown_x + math.cos(a) * radius * (0.26 + 0.36 * (k % 2))
            lz = z + math.sin(a) * radius * 0.31
            ly = crown_y + crown_h * (0.02 + 0.27 * hash01(seed, k, 319))
            blob(lx, ly, lz, radius * (0.12 + 0.04 * (k % 3)),
                 crown_h * 0.15, color_band(k + 3), a * 0.8)


def draw_tree(draw: ImageDraw.ImageDraw, tree: dict, camera_x: float,
              camera_z: float, yaw: float, eye_y: float, depth: float) -> None:
    x, z = tree["x"], tree["z"]
    ground = terrain_height(x, z)
    h, radius = tree["height"], tree["radius"]
    trunk_top = ground + h * 0.75
    lean = tree.get("lean", 0.0)
    top_x = x + lean
    width = max(0.18, 0.30 + (h - 8.2) * 0.064 + (0.24 if tree.get("species") == 2 else 0.0))

    p0 = project(x - width, ground, z, camera_x, camera_z, yaw, eye_y)
    p1 = project(x + width, ground, z, camera_x, camera_z, yaw, eye_y)
    p2 = project(top_x + width * 0.43, trunk_top, z, camera_x, camera_z, yaw, eye_y)
    p3 = project(top_x - width * 0.43, trunk_top, z, camera_x, camera_z, yaw, eye_y)
    if all((p0, p1, p2, p3)):
        shade = 16 if depth > 28 else 17 + (tree["seed"] % 3)
        draw.polygon([(int(p[0]), int(p[1])) for p in (p0, p1, p2, p3)], fill=shade)
        if depth < 24:
            bark_top = project(top_x + width * 0.14, trunk_top * 0.70 + ground * 0.30,
                               z - 0.015, camera_x, camera_z, yaw, eye_y)
            bark_base = project(x + width * 0.26, ground + 0.05,
                                z - 0.015, camera_x, camera_z, yaw, eye_y)
            if bark_top and bark_base:
                draw.line((int(bark_top[0]), int(bark_top[1]), int(bark_base[0]),
                           int(bark_base[1])), fill=19, width=max(1, int(FOCAL * 0.018 / depth)))
        # Forking limbs break the cylindrical silhouette and tie the trunk to
        # the broad crown.
        if depth < 31:
            for side in (-1, 1):
                branch = project(x + side * radius * 0.66, ground + h * 0.69,
                                 z + side * radius * 0.12,
                                 camera_x, camera_z, yaw, eye_y)
                joint = project(x, ground + h * 0.54, z,
                                camera_x, camera_z, yaw, eye_y)
                if branch and joint:
                    draw.line((int(joint[0]), int(joint[1]), int(branch[0]), int(branch[1])),
                              fill=18 if depth < 15 else 17, width=max(1, int(FOCAL * 0.045 / depth)))
    if depth < 15 and p0 is not None and p1 is not None:
            # A couple of buttress roots ground the nearest trunks.
            for side in (-1, 1):
                root = project(x + side * radius * 0.54, ground + 0.05, z + 0.15,
                               camera_x, camera_z, yaw, eye_y)
                if root:
                    draw.polygon([(int(p0[0]), int(p0[1])), (int(p1[0]), int(p1[1])),
                                  (int(root[0]), int(root[1]))], fill=18)

    canopy_poly(draw, tree, camera_x, camera_z, yaw, eye_y, depth)

    # Sparse hanging lianas give the near canopy a jungle signature.
    if depth < 22 and tree["seed"] % 2 == 0:
        for vine in range(2):
            vx = x + (vine - 0.5) * radius * 0.52
            vz = z + (0.18 if vine else -0.14) * radius
            top = project(vx, ground + h * 0.79, vz, camera_x, camera_z, yaw, eye_y)
            bottom = project(vx + 0.10 * (vine * 2 - 1), ground + h * (0.33 + 0.11 * vine),
                             vz + 0.12, camera_x, camera_z, yaw, eye_y)
            if top and bottom:
                midx = (top[0] + bottom[0]) * 0.5 + (vine - 0.5) * 1.2
                draw.line((int(top[0]), int(top[1]), int(midx), int((top[1] + bottom[1]) * 0.5),
                           int(bottom[0]), int(bottom[1])), fill=28, width=1)


def draw_fern(draw: ImageDraw.ImageDraw, fern: dict, camera_x: float,
              camera_z: float, yaw: float, eye_y: float, depth: float) -> None:
    x, z, height, radius = fern["x"], fern["z"], fern["height"], fern["radius"]
    ground = terrain_height(x, z)
    base = project(x, ground, z, camera_x, camera_z, yaw, eye_y)
    if base is None:
        return
    shade = 22 if depth > 17 else 24 + fern["seed"] % 3
    blades = 6
    for i in range(blades):
        a = i * (2 * math.pi / blades) + (fern["seed"] % 9) * 0.16
        spread = radius * (0.62 + hash01(fern["seed"], i, 401) * 0.45)
        tip = project(x + math.cos(a) * spread,
                      ground + height * (0.68 + 0.23 * math.sin(a + 0.8)),
                      z + math.sin(a) * spread * 0.52,
                      camera_x, camera_z, yaw, eye_y)
        if tip is None:
            continue
        midx = (base[0] + tip[0]) * 0.5
        midy = (base[1] + tip[1]) * 0.5 - max(1.0, 13.0 / depth)
        points = [(int(base[0]), int(base[1])), (int(midx - 1), int(midy)),
                  (int(tip[0]), int(tip[1])), (int(midx + 1), int(midy))]
        draw.polygon(points, fill=shade)
        # A few paired leaflets make close fronds read as foliage, not spokes.
        if depth < 15:
            for k in (0.37, 0.60, 0.80):
                px = base[0] + (tip[0] - base[0]) * k
                py = base[1] + (tip[1] - base[1]) * k
                leaf_w = max(1.0, (1.0 - k) * 5.0 / depth * 8.0)
                for sign in (-1, 1):
                    draw.polygon([(int(px), int(py)),
                                  (int(px + sign * leaf_w), int(py - leaf_w * 0.42)),
                                  (int(px + sign * leaf_w * 0.6), int(py + leaf_w * 0.58))],
                                 fill=25 if sign == -1 else 23)


def render(frame: int) -> Image.Image:
    camera_z = 13.0 + frame * 0.68
    camera_x = path_center(camera_z)
    yaw = path_yaw(camera_z)
    eye_y = terrain_height(camera_x, camera_z) + EYE_ABOVE_GROUND
    image = Image.new("P", (WIDTH, HEIGHT), 0)
    image.putpalette(make_palette())
    make_sky(image, camera_z)
    render_ground(image, camera_x, camera_z, yaw, eye_y)

    draw = ImageDraw.Draw(image)
    objects = []
    for item in instance_list(camera_x, camera_z):
        p = project(item["x"], terrain_height(item["x"], item["z"]), item["z"],
                    camera_x, camera_z, yaw, eye_y)
        if p is None or p[2] > 90:
            continue
        item["depth"] = p[2]
        objects.append(item)
    objects.sort(key=lambda item: item["depth"], reverse=True)
    for item in objects:
        if item["kind"] == "tree":
            draw_tree(draw, item, camera_x, camera_z, yaw, eye_y, item["depth"])
        else:
            draw_fern(draw, item, camera_x, camera_z, yaw, eye_y, item["depth"])

    return image


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=int, default=36)
    parser.add_argument("--frame-ms", type=int, default=90)
    parser.add_argument("--outdir", type=Path, default=Path(__file__).parent)
    args = parser.parse_args()
    if not 1 <= args.frames <= 240:
        raise SystemExit("--frames must be in 1..240")
    if args.frame_ms < 20:
        raise SystemExit("--frame-ms must be at least 20")
    args.outdir.mkdir(parents=True, exist_ok=True)
    frames = [render(i) for i in range(args.frames)]
    frames[0].save(args.outdir / "preview.png", optimize=False)
    frames[0].save(args.outdir / "motion.gif", save_all=True,
                   append_images=frames[1:], duration=args.frame_ms, loop=0,
                   optimize=False, disposal=2)
    print(f"Wrote {args.frames} native {WIDTH}x{HEIGHT} frames to {args.outdir}")


if __name__ == "__main__":
    main()
