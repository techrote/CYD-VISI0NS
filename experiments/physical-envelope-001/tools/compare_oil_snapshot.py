"""Validate an oil frame-17 LCD capture against the exact native RGB565 reference."""
import argparse
import hashlib
import json
import zipfile
from pathlib import Path
from capture import validate_snapshot_records


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('snapshot', type=Path)
    parser.add_argument('--reference', type=Path, default=Path('evidence/preview-oil-4.rgb565le'))
    parser.add_argument('--manifest', type=Path, default=Path('evidence/oil-physical-image/build-manifest.json'))
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    metadata = json.loads(args.snapshot.with_suffix('.json').read_text())
    capture = Path(metadata['capture'])
    receipt = json.loads((capture / 'receipt.json').read_text())
    serial = (capture / 'serial-rx.bin').read_bytes()
    if (receipt['status'] != 'complete' or receipt['commands'] != receipt['completed']
            or sha(serial) != receipt['serial_rx_sha256'] or sha(serial) != metadata['serial_rx_sha256']):
        raise ValueError('Incomplete or modified LCD capture')
    snaps = [s for s in receipt['commands'] if s.startswith('SNAP ')]
    if snaps != ['SNAP oil 17']:
        raise ValueError('Expected one four-plane oil snapshot at frame 17')
    _, actual = validate_snapshot_records(snaps[0], serial.decode('ascii').splitlines())
    stored = args.snapshot.with_suffix('.rgb565le').read_bytes()
    if actual != stored or sha(stored) != metadata['rgb565le_sha256'] or sha(args.snapshot.read_bytes()) != metadata['png_sha256']:
        raise ValueError('Snapshot artifact hashes changed')
    manifest = json.loads(args.manifest.read_text())
    image = next(b for b in manifest['builds'] if b['environment'] == 'cyd-oil-o3')
    if (receipt['firmware_sha256'] != image['sha256'] or metadata['firmware_sha256'] != image['sha256']
            or 'source_digest=' + manifest['source_digest'] not in receipt['provenance']
            or 'sketch_md5=' + image['md5'] not in receipt['provenance']):
        raise ValueError('Image/source provenance differs from reviewed oil build')
    with zipfile.ZipFile(args.manifest.parent / 'firmware-sources.zip') as sources:
        for path, digest in manifest['source_sha256'].items():
            if sha(sources.read(path)) != digest:
                raise ValueError('Archived source changed since native/build qualification: ' + path)
    reference = args.reference.read_bytes()
    if len(actual) != 153600 or len(reference) != len(actual):
        raise ValueError('Full 320x240 RGB565 frame required')
    different = sum(actual[i:i+2] != reference[i:i+2] for i in range(0, len(actual), 2))
    result = dict(status='PASS' if not different else 'FAIL',
                  classification='LCD controller GRAM compared with native RGB565; optical appearance requires owner review',
                  scene='oil', frame=17, planes=4, pixels=76800, different_pixels=different,
                  firmware_sha256=image['sha256'], source_digest=manifest['source_digest'],
                  reference_sha256=sha(reference), lcd_rgb565_sha256=sha(actual),
                  serial_rx_sha256=sha(serial), capture=capture.as_posix())
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result, indent=2))
    if different:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
