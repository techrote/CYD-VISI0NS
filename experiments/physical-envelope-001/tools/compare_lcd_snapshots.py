"""Decode and compare one or more verified LCD-GRAM snapshots from a capture."""
import argparse
import hashlib
import json
from pathlib import Path
import re

from PIL import Image


def parse_blocks(lines):
    snapshots = []
    active = None
    for line in lines:
        if line.startswith('BEGIN,SNAP,'):
            if active is not None:
                raise ValueError('Nested SNAP block')
            active = {
                'context': dict(cell.split('=', 1) for cell in line.split(',')[2:]),
                'rows': {}, 'result': None,
            }
        elif active is not None and line.startswith('LCDROW,'):
            _, row_text, payload = line.split(',')
            row = int(row_text)
            if row in active['rows'] or not 0 <= row < 240 or not re.fullmatch(r'[0-9a-fA-F]{1280}', payload):
                raise ValueError('Duplicate or malformed LCD row')
            active['rows'][row] = [int(payload[i:i + 4], 16) for i in range(0, 1280, 4)]
        elif active is not None and line.startswith('SNAP_RESULT,'):
            cells = line.split(',')
            if active['result'] is not None or cells[1] != 'PASS':
                raise ValueError('Invalid SNAP result')
            active['result'] = dict(cell.split('=', 1) for cell in cells[2:])
        elif line == 'END,SNAP':
            if active is None or active['result'] is None or set(active['rows']) != set(range(240)):
                raise ValueError('Incomplete SNAP block')
            pixels = [pixel for y in range(240) for pixel in active['rows'][y]]
            packed = b''.join(pixel.to_bytes(2, 'little') for pixel in pixels)
            fnv = 2166136261
            for byte in packed:
                fnv = ((fnv ^ byte) * 16777619) & 0xffffffff
            if active['result'].get('rows') != '240' or active['result'].get('pixels') != '76800':
                raise ValueError('Unexpected SNAP coverage')
            if active['result'].get('fnv32') != f'{fnv:08x}':
                raise ValueError('SNAP checksum mismatch')
            context = active['context']
            if any(context.get(key) != value for key, value in {
                'width': '320', 'height': '240', 'format': 'rgb565', 'source': 'lcd-gram',
            }.items()):
                raise ValueError('Unexpected SNAP context')
            snapshots.append((context, packed, fnv))
            active = None
    if active is not None or not snapshots:
        raise ValueError('No complete LCD-GRAM snapshots found')
    return snapshots


def rgb888(packed):
    out = bytearray()
    for i in range(0, len(packed), 2):
        value = packed[i] | packed[i + 1] << 8
        out.extend(((value >> 11 & 31) * 255 // 31,
                    (value >> 5 & 63) * 255 // 63,
                    (value & 31) * 255 // 31))
    return bytes(out)


def packed_reference(image):
    out = bytearray()
    rgb = image.convert('RGB').tobytes()
    for i in range(0, len(rgb), 3):
        r, g, b = rgb[i:i + 3]
        value = (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)
        out.extend(value.to_bytes(2, 'little'))
    return bytes(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--references', type=Path, help='directory containing retro-<id>-<scene>.ppm host renders')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    receipt = json.loads((args.capture / 'receipt.json').read_text(encoding='utf-8'))
    raw = (args.capture / 'serial-rx.bin').read_bytes()
    if (receipt.get('status') != 'complete' or receipt.get('commands') != receipt.get('completed')
            or hashlib.sha256(raw).hexdigest() != receipt.get('serial_rx_sha256')):
        raise ValueError('Capture is incomplete or its serial evidence changed')
    snapshots = parse_blocks(raw.decode('ascii').splitlines())
    args.output.mkdir(parents=True, exist_ok=True)
    reports = []
    for index, (context, packed, fnv) in enumerate(snapshots):
        scene = context.get('scene', f'snapshot-{index:02d}')
        if not re.fullmatch(r'[A-Za-z0-9_-]+', scene):
            raise ValueError('Unsafe scene name in SNAP context')
        base = args.output / scene
        Image.frombytes('RGB', (320, 240), rgb888(packed)).save(base.with_suffix('.png'))
        base.with_suffix('.rgb565le').write_bytes(packed)
        reference_files = []
        if args.references:
            reference_files = sorted(args.references.glob(f'retro-*-{scene}.ppm'))
            reference_files += sorted(args.references.glob(f'retro-*-{scene}.png'))
        match = None
        if len(reference_files) > 1:
            raise ValueError(f'Ambiguous host reference for {scene}')
        if reference_files:
            reference = Image.open(reference_files[0]).convert('RGB')
            expected = packed_reference(reference)
            match = len(expected) == len(packed) and expected == packed
        report = {
            'scene': scene,
            'frame': int(context['frame']),
            'classification': 'LCD controller GRAM readback; not a camera photograph',
            'capture': args.capture.as_posix(),
            'firmware_sha256': receipt['firmware_sha256'],
            'identity': receipt['identity'],
            'provenance': receipt['provenance'],
            'serial_rx_sha256': receipt['serial_rx_sha256'],
            'lcd_fnv32': f'{fnv:08x}',
            'rgb565le_sha256': hashlib.sha256(packed).hexdigest(),
            'png_sha256': hashlib.sha256(base.with_suffix('.png').read_bytes()).hexdigest(),
            'host_reference': reference_files[0].as_posix() if reference_files else None,
            'host_rgb565_exact_match': match,
        }
        base.with_suffix('.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
        reports.append(report)
        print(f"{scene}: " + ('exact RGB565 match' if match is True else 'MISMATCH' if match is False else 'no host reference'))
    (args.output / 'index.json').write_text(json.dumps(reports, indent=2) + '\n', encoding='utf-8')
    if any(report['host_rgb565_exact_match'] is False for report in reports):
        raise SystemExit(1)


if __name__ == '__main__':
    main()
