"""Compare four verified mask LCD-GRAM captures against a native oracle and each other."""
import argparse
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LAYERS = (1, 2, 4, 8)
EFFECTS = tuple(f'mask-{n}' for n in LAYERS)
FRAME_BYTES = 320 * 240 * 2


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def read_set(directory):
    directory = directory if directory.is_absolute() else ROOT / directory
    index = json.loads((directory / 'index.json').read_text())
    if len(index) != len(EFFECTS):
        raise ValueError(f'{directory}: need exactly four captures')
    found = {}
    for expected_effect, item in zip(EFFECTS, index):
        effect = item['context'].get('scene')
        if effect != expected_effect or effect in found:
            raise ValueError(f'{directory}: unexpected/duplicate effect order')
        if item['context'] != {'scene': effect, 'frame': '17', 'width': '320', 'height': '240',
                               'format': 'rgb565', 'source': 'lcd-gram'}:
            raise ValueError(f'{directory}/{effect}: wrong frame/readback context')
        raw_path, png_path = directory / (effect + '.rgb565le'), directory / (effect + '.png')
        raw, png = raw_path.read_bytes(), png_path.read_bytes()
        if (len(raw) != FRAME_BYTES or sha256(raw) != item.get('rgb565le_sha256')
                or sha256(png) != item.get('png_sha256')):
            raise ValueError(f'{directory}/{effect}: changed/malformed screenshot artifact')
        if item.get('classification') != 'LCD controller GRAM readback; not a camera photograph':
            raise ValueError(f'{directory}/{effect}: unexpected evidence classification')
        found[effect] = (item, raw)
    return found


def differing_pixels(left, right):
    if len(left) != FRAME_BYTES or len(right) != FRAME_BYTES:
        raise ValueError('RGB565 frame size differs from 320x240')
    return sum(left[index:index + 2] != right[index:index + 2]
               for index in range(0, FRAME_BYTES, 2))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode2', required=True, type=Path)
    parser.add_argument('--mode3', required=True, type=Path)
    parser.add_argument('--reference-dir', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    manifest = json.loads((ROOT / 'evidence/build-manifest.json').read_text())
    build = next(item for item in manifest['builds'] if item['environment'] == 'cyd-lab-o3')
    ref_dir = args.reference_dir if args.reference_dir.is_absolute() else ROOT / args.reference_dir
    sidecar = json.loads((ref_dir / 'native-mask-preview.json').read_text())
    if sidecar.get('firmware_source_digest') != manifest.get('source_digest'):
        raise ValueError('Native references do not match the current firmware source digest')
    for source, digest in sidecar.get('source_sha256', {}).items():
        if sha256((ROOT / source).read_bytes()) != digest:
            raise ValueError('Native-reference source changed: ' + source)
    native = {}
    for artifact in sidecar['artifacts']:
        effect = 'mask-' + str(artifact['layers'])
        raw = (ROOT / artifact['rgb565le']).read_bytes()
        if len(raw) != FRAME_BYTES or sha256(raw) != artifact['rgb565le_sha256']:
            raise ValueError('Native raw reference changed: ' + effect)
        native[effect] = raw
    if set(native) != set(EFFECTS):
        raise ValueError('Native reference set differs from 1/2/4/8 layers')

    mode2, mode3 = read_set(args.mode2), read_set(args.mode3)
    signatures = set()
    results = []
    for effect in EFFECTS:
        meta2, data2 = mode2[effect]
        meta3, data3 = mode3[effect]
        for item in (meta2, meta3):
            signatures.add((item.get('firmware_sha256'), item.get('identity'), item.get('provenance')))
        if meta2.get('firmware_sha256') != build['sha256'] or meta3.get('firmware_sha256') != build['sha256']:
            raise ValueError('Capture image differs from current O3 build: ' + effect)
        results.append({'effect': effect, 'pixels': 76800,
                        'mode2_vs_native_differences': differing_pixels(native[effect], data2),
                        'mode3_vs_native_differences': differing_pixels(native[effect], data3),
                        'mode2_vs_mode3_differences': differing_pixels(data2, data3),
                        'native_sha256': sha256(native[effect]),
                        'mode2_sha256': sha256(data2), 'mode3_sha256': sha256(data3)})
    if len(signatures) != 1:
        raise ValueError('The two capture sets differ in image, identity or source provenance')
    firmware_sha, identity, provenance = next(iter(signatures))
    differences = sum(item[key] for item in results for key in
                      ('mode2_vs_native_differences', 'mode3_vs_native_differences', 'mode2_vs_mode3_differences'))
    report = {'status': 'PASS' if differences == 0 else 'FAIL',
              'classification': 'LCD controller GRAM vs native RGB565 reference; not an optical scanout measurement',
              'source_digest': manifest['source_digest'], 'firmware_sha256': firmware_sha,
              'identity': identity, 'provenance': provenance,
              'mode2_directory': str(args.mode2), 'mode3_directory': str(args.mode3),
              'native_reference_directory': str(args.reference_dir),
              'total_frame_comparisons': len(results) * 3,
              'total_different_pixels': differences, 'results': results}
    output = args.output if args.output.is_absolute() else ROOT / args.output
    if output.exists():
        raise FileExistsError('Refusing to overwrite comparison report: ' + str(output))
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(report, indent=2) + '\n')
    print(report['status'], '12 full-frame RGB565 comparisons,', differences, 'different pixels ->', output)
    if differences:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
