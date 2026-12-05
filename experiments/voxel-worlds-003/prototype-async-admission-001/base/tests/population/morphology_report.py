#!/usr/bin/env python3
"""Collect actual morphology-laboratory images and numerical comparison receipts."""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--images', type=Path, required=True)
    parser.add_argument('--logs', type=Path, nargs='+', required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    cohorts = []
    for path in args.logs:
        rows = [json.loads(line) for line in path.read_text().splitlines() if line.strip()]
        assert rows[0]['grid'] == [112, 84]
        mode = next(row['kernel'] for row in rows if 'kernel' in row)
        records = [row for row in rows if 'frame' in row]
        cohorts.append({'kernel': mode, 'configuration': rows[0], 'records': records,
                        'host_diagnostics': [row for row in rows if row.get('host_only_timing')],
                        'log_sha256': hashlib.sha256(path.read_bytes()).hexdigest()})
    names = ['Coral labyrinth', 'Mitosis', 'Fingerprint']
    modes = [('q12', 'Legacy Q12'), ('q15-rounded', 'Selected Q15, nearest'),
             ('rolling-float', 'FP32, rolling rows'), ('double', 'Double reference')]
    try:
        title = ImageFont.truetype('DejaVuSans.ttf', 22)
        label = ImageFont.truetype('DejaVuSans.ttf', 14)
    except OSError:
        title = label = ImageFont.load_default()
    sheet = Image.new('RGB', (1360, 956), '#0a101a')
    draw = ImageDraw.Draw(sheet)
    draw.text((16, 12), 'MORPHOGEN / precision at equal spatial resolution', fill='#dbf5f1', font=title)
    draw.text((16, 44), '112 x 84 chemistry / 320 x 240 output / 4,980 microsteps / same seed and coefficients / native host', fill='#9eafb8', font=label)
    for row, name in enumerate(names):
        y = 88 + row * 288
        draw.text((16, y), name, fill='#bfe8c8', font=label)
        for column, (mode, caption) in enumerate(modes):
            x = 16 + column * 336
            draw.text((x, y + 22), caption, fill='#c4d5df', font=label)
            sheet.paste(Image.open(args.images / f'morphology-{row}-1200-{mode}.ppm').convert('RGB'), (x, y + 44))
    image_path = args.out / 'morphology-1200.png'
    sheet.save(image_path)
    report = {'schema': 'visions.morphology.report.v1', 'physical_qualification': 'NOT-RUN',
              'cohorts': cohorts, 'comparison_image': image_path.name,
              'comparison_image_sha256': hashlib.sha256(image_path.read_bytes()).hexdigest(),
              'scope': ['Actual deterministic renderer images, not physical LCD captures.',
                        'RMS includes both normalized concentrations; components use periodic four-neighbour adjacency at V > 0.1.',
                        'The selected integer path checks exact state and raster equality against the live Scene implementation.',
                        'Native timing diagnostics came from a shared host and are not target throughput or a controlled cross-cohort speed ranking.',
                        'Finite default-seed/preset cohorts do not establish general long-trajectory equivalence.']}
    (args.out / 'morphology-comparison.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'report': str(args.out / 'morphology-comparison.json'), 'cohorts': len(cohorts)}))


if __name__ == '__main__':
    main()
