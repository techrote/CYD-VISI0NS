"""Host-only oil appearance audition: isolated donor math or native RGB565 frames."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import numpy as np
from PIL import Image, ImageDraw

DONOR_BLOB = 'e6e44669ac248b103623d934497ab2a4756cb113'
DONOR_SHA256 = 'f686ca416b5b011751ddd5d38a24824742d01cb8d489b46710ee1f1fbb2a09c1'


def fract(x):
    return x - np.floor(x)


def hash2(p):
    v = fract(np.stack((p[..., 0], p[..., 1], p[..., 0]), axis=-1) * np.float32(.1031))
    v += np.sum(v * (v[..., (1, 2, 0)] + np.float32(33.33)), axis=-1)[..., None]
    return fract((v[..., 0] + v[..., 1]) * v[..., 2])


def noise(p):
    i, f = np.floor(p), fract(p)
    f = f * f * (3 - 2 * f)
    a, b = hash2(i), hash2(i + np.array([1, 0], dtype=np.float32))
    c, d = hash2(i + np.array([0, 1], dtype=np.float32)), hash2(i + np.array([1, 1], dtype=np.float32))
    return (a + (b - a) * f[..., 0]) * (1 - f[..., 1]) + (c + (d - c) * f[..., 0]) * f[..., 1]


def fbm(p):
    return noise(p) * .55 + noise(p * 2.03 + np.array([17.1, 3.7], dtype=np.float32)) * .30 + noise(p * 4.11 + np.array([5.3, 29.9], dtype=np.float32)) * .15


def swirl(p, t, speed):
    q = np.float32(t * speed)
    a = noise(p * .55 + np.array([q, -q * .6], dtype=np.float32))
    b = noise(p * .55 + np.array([5.2 - q * .7, 1.3 + q * .45], dtype=np.float32))
    return fbm(p + np.stack((a - .5, b - .5), axis=-1) * 3.2 + np.array([q * .30, -q * .18], dtype=np.float32))


def smooth(a, b, value):
    q = np.clip((value - a) / (b - a), 0, 1)
    return q * q * (3 - 2 * q)


def reference(t, scale):
    y, x = np.mgrid[:240, :320]
    p = np.stack((x, y), axis=-1).astype(np.float32) / np.float32(scale)
    s = swirl(p / 9, t, .057 * 2.2)
    e = swirl(p / 4 + np.array([7.7, 2.9], dtype=np.float32), t, .057 * 3.6)
    f = fract(s * 3)
    lines = 1 - smooth(0, .16, np.minimum(f, 1 - f))
    colour = np.array([0x4b, 0x43, 0x48], dtype=np.float32) / 255 * .45 + np.array([.20, .18, .21], dtype=np.float32) * .55
    rgb = colour * (.72 + s[..., None] * .42 + e[..., None] * .10)
    rainbow = .5 + .5 * np.cos(np.float32(6.2832) * ((s * 1.9 + e * .6)[..., None] + np.array([0, .33, .67], dtype=np.float32)))
    rgb += rainbow * (.03 + lines[..., None] * .26 + smooth(.58, .80, e)[..., None] * .10)
    seed = hash2(p)
    sparkle = (seed >= .975) * smooth(.70, .86, e) * (.5 + .5 * np.sin(t * 3 + seed * 40))
    rgb += np.array([.58, .72, .82], dtype=np.float32) * sparkle[..., None]
    q = np.rint(np.clip(rgb, 0, 1) * np.array([31, 63, 31], dtype=np.float32)).astype(np.uint16)
    return Image.fromarray((q * 255 // np.array([31, 63, 31], dtype=np.uint16)).astype(np.uint8))


def raw_image(path):
    data = np.frombuffer(path.read_bytes(), dtype='<u2')
    if data.size != 76800:
        raise ValueError('Expected full RGB565 frame: ' + str(path))
    rgb = np.stack(((data >> 11) * 255 // 31, ((data >> 5) & 63) * 255 // 63, (data & 31) * 255 // 31), axis=-1)
    return Image.fromarray(rgb.astype(np.uint8).reshape((240, 320, 3)))


def save(images, samples, output, name, duration, metadata):
    output.mkdir(parents=True, exist_ok=True)
    for i, image in enumerate(images):
        image.save(output / f'{name}-{i:03d}.png')
    palette_source = Image.new('RGB', (320 * len(images), 240))
    for i, image in enumerate(images):
        palette_source.paste(image, (320 * i, 0))
    palette = palette_source.quantize(colors=256)
    frames = [im.quantize(palette=palette, dither=Image.Dither.NONE) for im in images]
    gif = output / (name + '.gif')
    frames[0].save(gif, save_all=True, append_images=frames[1:], duration=duration, loop=0, optimize=False)
    sheet = Image.new('RGB', (1280, 524), '#111319')
    draw = ImageDraw.Draw(sheet)
    for cell, index in enumerate(np.linspace(0, len(images)-1, min(8, len(images))).astype(int)):
        x, y = cell % 4 * 320, cell // 4 * 262
        sheet.paste(images[index], (x, y))
        draw.text((x+5, y+243), f'{name} | sample {samples[index]}', fill='#d6dbe3')
    sheet.save(output / (name + '-contact.png'))
    metadata.update(classification='Host appearance audition; no target timing or physical qualification',
                    samples=samples, duration_ms=duration, gif_sha256=hashlib.sha256(gif.read_bytes()).hexdigest())
    (output / (name + '.json')).write_text(json.dumps(metadata, indent=2) + '\n')
    print(gif)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    modes = p.add_subparsers(dest='mode', required=True)
    r = modes.add_parser('reference')
    r.add_argument('--output', type=Path, required=True)
    r.add_argument('--count', type=int, default=32)
    r.add_argument('--seconds-step', type=float, default=.2)
    r.add_argument('--spatial-scale', type=float, default=1)
    n = modes.add_parser('native')
    n.add_argument('--input-dir', type=Path, required=True)
    n.add_argument('--output', type=Path, required=True)
    n.add_argument('--glob', default='*-p?-f[0-9][0-9][0-9].rgb565le')
    n.add_argument('--frame-step', type=int, default=16)
    n.add_argument('--fps', type=float, default=30)
    a = p.parse_args()
    if a.mode == 'reference':
        if not 1 <= a.count <= 240 or a.seconds_step <= 0 or a.spatial_scale <= 0:
            raise ValueError('Invalid preview request')
        samples = [round(i*a.seconds_step, 6) for i in range(a.count)]
        save([reference(t, a.spatial_scale) for t in samples], samples, a.output, 'cybersand-oil-reference', round(a.seconds_step*1000),
             dict(donor_blob_sha=DONOR_BLOB, local_donor_sha256=DONOR_SHA256, spatial_scale=a.spatial_scale,
                  caveat='Isolated bulk-colour equations in NumPy float32; surrounding material/lighting and burning omitted'))
    else:
        groups = {}
        for path in a.input_dir.glob(a.glob):
            m = re.search(r'-p(\d+)-f(\d+)', path.stem)
            if not m:
                raise ValueError('Native filename must contain -p<preset>-f<sample>')
            preset, frame = map(int, m.groups())
            groups.setdefault(preset, []).append((frame, path))
        if not groups or a.frame_step < 1 or a.fps <= 0:
            raise ValueError('Missing frames or invalid playback timing')
        for preset, pairs in sorted(groups.items()):
            pairs.sort()
            if len({f for f, _ in pairs}) != len(pairs):
                raise ValueError('Duplicate native frame')
            save([raw_image(path) if path.suffix == '.rgb565le' else Image.open(path).convert('RGB') for _, path in pairs],
                 [f*a.frame_step for f, _ in pairs], a.output, f'oil-flow-p{preset}', round(1000*a.frame_step/a.fps),
                 dict(native_inputs=[dict(path=str(path), sha256=hashlib.sha256(path.read_bytes()).hexdigest()) for _, path in pairs]))


if __name__ == '__main__':
    main()
