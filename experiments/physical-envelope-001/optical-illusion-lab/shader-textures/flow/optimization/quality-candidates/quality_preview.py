#!/usr/bin/env python3
"""Write native-resolution RGB565 preview sheets for owner visual review."""

from __future__ import annotations
import argparse
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
FLOW = HERE.parents[1]
sys.path.insert(0, str(FLOW))
import host_oracle as base  # noqa: E402
import quality_oracle  # noqa: E402


def rgb(pixels: list[int]):
    out = bytearray(len(pixels) * 3)
    for i, color in enumerate(pixels):
        r5, g6, b5 = (color >> 11) & 31, (color >> 5) & 63, color & 31
        out[i * 3] = (r5 << 3) | (r5 >> 2)
        out[i * 3 + 1] = (g6 << 2) | (g6 >> 4)
        out[i * 3 + 2] = (b5 << 3) | (b5 >> 2)
    return bytes(out)


def image(pixels: list[int]):
    from PIL import Image
    return Image.frombytes('RGB', (base.WIDTH, base.HEIGHT), rgb(pixels))


def main() -> int:
    from PIL import Image

    parser = argparse.ArgumentParser()
    parser.add_argument('--out', type=Path, default=HERE / 'previews')
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    controls = base.Controls(220, 7, 1)
    frame = 37
    images = [
        image(base.render_frame(base.SILK, controls, frame)),
        image(quality_oracle.render_frame(0, controls, frame)),
        image(quality_oracle.render_frame(1, controls, frame)),
        image(quality_oracle.render_frame(2, controls, frame)),
    ]
    contact = Image.new('RGB', (1280, 240))
    for i, item in enumerate(images):
        contact.paste(item, (320 * i, 0))
    contact.save(args.out / 'silk_reference_woven_soft_fast_f037.png')

    braid_images = [
        image(base.render_frame(base.BRAID, controls, frame)),
        image(quality_oracle.render_frame(3, controls, frame)),
        image(quality_oracle.render_frame(4, controls, frame)),
    ]
    braid_contact = Image.new('RGB', (960, 240))
    for i, item in enumerate(braid_images):
        braid_contact.paste(item, (320 * i, 0))
    braid_contact.save(args.out / 'braid_reference_soft_fast_f037.png')

    # Consecutive animation states at speed 1, not hand-picked keyframes.
    phases = (0, 1, 2, 3)
    for preset, name, original in (
        (0, 'silk_woven', base.SILK), (1, 'silk_soft', base.SILK),
        (2, 'silk_fast', base.SILK), (3, 'braid_soft', base.BRAID),
        (4, 'braid_fast', base.BRAID),
    ):
        sheet = Image.new('RGB', (1280, 480))
        for col, tick in enumerate(phases):
            ref = image(base.render_frame(original, controls, tick))
            candidate = image(quality_oracle.render_frame(preset, controls, tick))
            sheet.paste(ref, (col * 320, 0))
            sheet.paste(candidate, (col * 320, 240))
        sheet.save(args.out / f'{name}_temporal_grid.png')
    print(f'Wrote native pixels only (no overlays/scaling): {args.out.resolve()}')
    print('Silk columns: reference, woven, soft, fast; braid columns: reference, soft, fast.')
    print('Temporal sheets: consecutive frame numbers 0,1,2,3 across; reference top, candidate bottom.')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
