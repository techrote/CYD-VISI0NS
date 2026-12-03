"""Generate src/hq_tables.cpp: constant lookup tables for the HQ effect packs.

All tables are integers computed here once and compiled as flash constants, so
host references and the ESP32 build read identical values (no libm at runtime).
Re-running this script must reproduce the committed file byte-for-byte.

    python tools/gen_hq_tables.py            # writes src/hq_tables.cpp
    python tools/gen_hq_tables.py --check    # fails if the committed file differs
"""
import argparse
import math
import random
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'src' / 'hq_tables.cpp'

# ---------------------------------------------------------------- palettes
# Each palette is 256 RGB888 entries. Cosine palettes are a + b*cos(2pi(c*t+d))
# (cyclic when c is an integer); stop palettes interpolate in linear light.
COSINE = {
    'aurora':     ((0.5, 0.5, 0.5), (0.5, 0.5, 0.5), (1.0, 1.0, 1.0), (0.30, 0.20, 0.20)),
    'prism':      ((0.5, 0.5, 0.5), (0.5, 0.5, 0.5), (1.0, 1.0, 1.0), (0.00, 0.33, 0.67)),
    'ocean':      ((0.5, 0.5, 0.5), (0.5, 0.5, 0.5), (1.0, 1.0, 1.0), (0.00, 0.10, 0.20)),
    'candy':      ((0.8, 0.5, 0.4), (0.2, 0.4, 0.2), (2.0, 1.0, 1.0), (0.00, 0.25, 0.25)),
    'mint':       ((0.5, 0.5, 0.5), (0.5, 0.5, 0.5), (1.0, 1.0, 0.5), (0.80, 0.90, 0.30)),
    'ultraviolet': ((0.5, 0.5, 0.5), (0.5, 0.5, 0.5), (2.0, 1.0, 0.0), (0.50, 0.20, 0.25)),
    'opal':       ((0.5, 0.5, 0.5), (0.5, 0.5, 0.5), (1.0, 0.7, 0.4), (0.00, 0.15, 0.20)),
    'sherbet':    ((0.5, 0.5, 0.5), (0.5, 0.5, 0.5), (1.0, 1.0, 1.0), (0.80, 0.90, 0.30)),
}
STOPS = {
    'fire':      [(0, (0, 0, 0)), (60, (90, 8, 4)), (120, (210, 50, 8)), (180, (255, 150, 30)), (230, (255, 230, 120)), (255, (255, 255, 240))],
    'ice':       [(0, (2, 4, 14)), (80, (12, 40, 90)), (150, (40, 130, 200)), (210, (150, 220, 250)), (255, (245, 252, 255))],
    'sunset':    [(0, (10, 4, 30)), (70, (70, 14, 80)), (130, (200, 40, 70)), (180, (250, 110, 50)), (225, (255, 190, 90)), (255, (255, 240, 200))],
    'neon':      [(0, (4, 0, 16)), (64, (40, 0, 90)), (128, (200, 0, 160)), (176, (255, 60, 120)), (216, (40, 220, 255)), (255, (230, 255, 255))],
    'emerald':   [(0, (0, 6, 4)), (90, (0, 60, 40)), (170, (20, 170, 100)), (225, (150, 240, 170)), (255, (240, 255, 235))],
    'gold':      [(0, (8, 4, 0)), (80, (70, 36, 4)), (150, (180, 110, 20)), (210, (250, 200, 80)), (255, (255, 250, 220))],
    'magma':     [(0, (0, 0, 4)), (60, (40, 6, 70)), (120, (140, 20, 90)), (180, (240, 80, 50)), (225, (253, 180, 60)), (255, (252, 250, 190))],
    'steel':     [(0, (2, 3, 6)), (100, (40, 48, 62)), (180, (120, 135, 160)), (230, (200, 215, 235)), (255, (250, 252, 255))],
    'nebula':    [(0, (0, 0, 6)), (60, (20, 6, 50)), (120, (90, 20, 120)), (170, (40, 110, 200)), (215, (200, 120, 230)), (255, (255, 235, 255))],
    'copper':    [(0, (4, 2, 2)), (90, (80, 30, 14)), (160, (190, 90, 50)), (215, (240, 170, 120)), (255, (255, 235, 215))],
    'synthwave': [(0, (8, 0, 24)), (70, (60, 0, 90)), (130, (190, 20, 150)), (180, (255, 90, 120)), (220, (255, 180, 80)), (255, (255, 245, 170))],
    'deepsea':   [(0, (0, 2, 8)), (90, (0, 30, 60)), (160, (0, 100, 130)), (215, (60, 200, 200)), (255, (210, 255, 245))],
    'earth':     [(0, (6, 20, 70)), (90, (20, 70, 150)), (118, (40, 120, 190)), (128, (210, 200, 150)), (150, (60, 130, 50)), (200, (40, 90, 30)), (230, (130, 110, 80)), (255, (250, 250, 250))],
    'twilight':  [(0, (4, 6, 22)), (100, (30, 40, 110)), (170, (120, 90, 170)), (220, (240, 150, 160)), (255, (255, 225, 200))],
}
PALETTE_ORDER = ['aurora', 'prism', 'ocean', 'candy', 'mint', 'ultraviolet', 'opal', 'sherbet',
                 'fire', 'ice', 'sunset', 'neon', 'emerald', 'gold', 'magma', 'steel',
                 'nebula', 'copper', 'synthwave', 'deepsea', 'earth', 'twilight']


def srgb_to_lin(c):
    c /= 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def lin_to_srgb(c):
    c = max(0.0, min(1.0, c))
    return 255.0 * (12.92 * c if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055)


def palette(name):
    out = []
    if name in COSINE:
        a, b, c, d = COSINE[name]
        for i in range(256):
            t = i / 256.0
            out.append(tuple(255.0 * (a[k] + b[k] * math.cos(2 * math.pi * (c[k] * t + d[k]))) for k in range(3)))
    else:
        stops = STOPS[name]
        for i in range(256):
            for (p0, c0), (p1, c1) in zip(stops, stops[1:]):
                if p0 <= i <= p1:
                    f = 0.0 if p1 == p0 else (i - p0) / (p1 - p0)
                    out.append(tuple(lin_to_srgb(srgb_to_lin(c0[k]) * (1 - f) + srgb_to_lin(c1[k]) * f) for k in range(3)))
                    break
    return out


def spaced(rgb):
    # Pre-clamp so an ordered-dither offset (<= 7 / 3 / 7) never carries out of a field.
    r, g, b = (int(round(max(0.0, min(255.0, v)))) for v in rgb)
    r, g, b = min(r, 248), min(g, 252), min(b, 248)
    return (r << 21) | (g << 10) | b


def emit_array(lines, decl, values, per_line=12, fmt='{}'):
    lines.append(decl + ' = {')
    for i in range(0, len(values), per_line):
        lines.append('    ' + ', '.join(fmt.format(v) for v in values[i:i + per_line]) + ',')
    lines.append('};')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    L = ['// Generated by tools/gen_hq_tables.py. Do not edit.', '#include "hq_kit.h"', '',
         'namespace vl {', 'namespace hq {', '']

    sine = [int(round(4096 * math.sin(2 * math.pi * i / 1024))) for i in range(1024)]
    emit_array(L, 'const int16_t kSin1024[1024]', sine, 16)
    L.append('')

    L.append('const uint32_t kPalette[kPaletteCount][256] = {')
    for name in PALETTE_ORDER:
        values = [spaced(c) for c in palette(name)]
        L.append(f'  {{ // {name}')
        for i in range(0, 256, 8):
            L.append('    ' + ', '.join(f'0x{v:08x}u' for v in values[i:i + 8]) + ',')
        L.append('  },')
    L.append('};')
    L.append('')

    bayer = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
    L.append('const uint32_t kDither[4][4] = {')
    for row in bayer:
        L.append('    {' + ', '.join(f'0x{((b >> 1) << 21) | ((b >> 2) << 10) | (b >> 1):08x}u' for b in row) + '},')
    L.append('};')
    L.append('')

    # Polar quadrant about the screen centre (between pixels 159/160 and 119/120).
    L.append('const Polar kPolar[kPolarRows][kPolarCols] = {')
    for qy in range(120):
        cells = []
        for qx in range(160):
            fx, fy = qx + 0.5, qy + 0.5
            r = math.hypot(fx, fy)
            angle = min(255, int(math.atan2(fy, fx) / (math.pi / 2) * 256))
            depth = min(255, int(round(2048.0 / r)))
            cells.append(f'{{{int(round(r * 16))},{angle},{depth}}}')
        L.append('  {' + ','.join(cells) + '},')
    L.append('};')
    L.append('')

    # Smooth falloff 4095 * (64/(64+i) - tail) normalised to reach 0 at i = 1023.
    tail = 64.0 / (64 + 1023)
    fall = [int(round(4095 * (64.0 / (64 + i) - tail) / (1 - tail))) for i in range(1024)]
    emit_array(L, 'const uint16_t kFalloff[1024]', fall, 16)
    L.append('')

    # Sphere quadrant for a radius-kSphereRadius planet: longitude and normal z.
    R = 100
    L.append('const SphereCell kSphere[kSphereRadius][kSphereRadius] = {')
    for qy in range(R):
        cells = []
        for qx in range(R):
            fx, fy = qx + 0.5, qy + 0.5
            rr = (fx * fx + fy * fy) / (R * R)
            if rr >= 1.0:
                cells.append('{0,0}')
                continue
            z = math.sqrt(1.0 - rr)
            lon = math.atan2(fx, z * R) / (math.pi / 2)  # 0..1 over the visible quarter
            cells.append(f'{{{min(255, int(lon * 256))},{max(1, min(255, int(round(z * 255))))}}}')
        L.append('  {' + ','.join(cells) + '},')
    L.append('};')
    L.append('')
    lat = [min(255, int(math.asin(min(1.0, (q + 0.5) / R)) / (math.pi / 2) * 256)) for q in range(R)]
    emit_array(L, 'const uint8_t kSphereLatitude[kSphereRadius]', lat, 20)
    L.append('')

    # Tileable 64x64 smooth value noise (blurred white noise), uint8.
    rng = random.Random(0x5EED16)
    N = 64
    raw = [[rng.random() for _ in range(N)] for _ in range(N)]
    kernel = [1, 4, 6, 4, 1]
    blur = [[0.0] * N for _ in range(N)]
    for y in range(N):
        for x in range(N):
            acc = 0.0
            for j, kj in enumerate(kernel):
                for i, ki in enumerate(kernel):
                    acc += kj * ki * raw[(y + j - 2) % N][(x + i - 2) % N]
            blur[y][x] = acc / 256.0
    lo = min(min(r) for r in blur)
    hi = max(max(r) for r in blur)
    noise = [int(round(255 * (blur[y][x] - lo) / (hi - lo))) for y in range(N) for x in range(N)]
    emit_array(L, 'const uint8_t kNoise64[64 * 64]', noise, 32)
    L += ['', '}  // namespace hq', '}  // namespace vl', '']

    text = '\n'.join(L)
    if args.check:
        if OUT.read_text(encoding='utf-8') != text:
            raise SystemExit('src/hq_tables.cpp differs from generator output')
        print('HQ_TABLES_CHECK PASS')
        return
    OUT.write_text(text, encoding='utf-8', newline='\n')
    print(f'wrote {OUT} ({len(text)} bytes)')


if __name__ == '__main__':
    main()
