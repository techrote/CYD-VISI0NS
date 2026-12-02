"""Build a review GIF and before/after card from material_fluids_check PPMs."""
import argparse
import hashlib
import json
from pathlib import Path

from PIL import Image, ImageDraw


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--input', type=Path, required=True,
                        help='directory containing sequence-acid-tNNN.ppm frames')
    parser.add_argument('--baseline', type=Path, required=True,
                        help='accepted baseline tick 17 PNG or PPM')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()

    paths = sorted(args.input.glob('sequence-acid-t*.ppm'),
                   key=lambda path: int(path.stem.rsplit('t', 1)[1]))
    if len(paths) != 24:
        raise ValueError(f'expected 24 acid frames, found {len(paths)}')
    ticks = [int(path.stem.rsplit('t', 1)[1]) for path in paths]
    if ticks != [17 + sample * 4 for sample in range(24)]:
        raise ValueError(f'unexpected acid sequence ticks: {ticks}')

    images = [Image.open(path).convert('RGB') for path in paths]
    if any(image.size != (320, 240) for image in images):
        raise ValueError('all acid frames must be 320x240')
    baseline = Image.open(args.baseline).convert('RGB')
    if baseline.size != (320, 240):
        raise ValueError('baseline must be 320x240')

    args.output.mkdir(parents=True, exist_ok=True)
    wide = Image.new('RGB', (320 * len(images), 240))
    for index, image in enumerate(images):
        wide.paste(image, (320 * index, 0))
    palette = wide.quantize(colors=256, method=Image.Quantize.MEDIANCUT)
    frames = [image.quantize(palette=palette, dither=Image.Dither.NONE)
              for image in images]
    gif_path = args.output / 'acid-motion.gif'
    frames[0].save(gif_path, save_all=True, append_images=frames[1:],
                   duration=133, loop=0, optimize=False)
    images[0].save(args.output / 'acid-frame17.png')

    comparison = Image.new('RGB', (640, 270), '#08120a')
    comparison.paste(baseline, (0, 30))
    comparison.paste(images[0], (320, 30))
    draw = ImageDraw.Draw(comparison)
    draw.text((8, 8), 'Accepted baseline', fill='#f4f4f4')
    draw.text((328, 8), 'Field-modulated eddies', fill='#f4f4f4')
    comparison.save(args.output / 'acid-before-after.png')

    manifest = {
        'classification': 'isolated native host candidate preview; not physical qualification',
        'effect': 'acid', 'size': [320, 240], 'ticks': ticks,
        'gif_duration_ms': 133,
        'baseline_sha256': sha256(args.baseline),
        'candidate_ppm_sha256': {str(tick): sha256(path)
                                 for tick, path in zip(ticks, paths)},
        'gif_sha256': sha256(gif_path),
    }
    (args.output / 'preview-manifest.json').write_text(
        json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    print(gif_path)
    print(args.output / 'acid-before-after.png')


if __name__ == '__main__':
    main()
