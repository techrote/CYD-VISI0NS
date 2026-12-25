"""Compose verified native references without resizing or altering their pixels."""
import argparse
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageDraw


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--oracles', type=Path, required=True)
    args = parser.parse_args()
    manifest = json.loads((args.oracles/'manifest.json').read_text(encoding='utf-8'))
    assert manifest['profile'] == 'fixed' and len(manifest['records']) == 12
    index = {(row['scene'], row['steps']): row for row in manifest['records']}
    scenes = ('stormglass-v2l', 'stormglass-v2m', 'stormglass-v2n-interleaved')
    sheet = Image.new('RGB', (1280, 824), '#17191c')
    draw = ImageDraw.Draw(sheet)
    draw.text((8, 7), 'Native 320x240 software references | no scaling | not photographs or LCD GRAM', fill='white')
    draw.text((8, 23), 'Source '+manifest['package_source_commit'][:12]+' | same-image fixed-work comparison', fill='#bdc4cc')
    for y, scene in enumerate(scenes):
        for x, steps in enumerate((126, 252, 378, 504)):
            row = index[scene, steps]
            path = args.oracles/row['png']
            assert hashlib.sha256(path.read_bytes()).hexdigest() == row['png_sha256']
            with Image.open(path) as frame:
                assert frame.size == (320, 240)
                sheet.paste(frame.convert('RGB'), (x*320, 64+y*256))
            draw.text((x*320+6, 48+y*256), scene+' | App step '+str(steps), fill='white')
    sheet.save(args.oracles/'fixed-contact-sheet.png')
    print('PASS: 12 hash-verified native frames, unchanged 320x240 pixels')


if __name__ == '__main__':
    main()
