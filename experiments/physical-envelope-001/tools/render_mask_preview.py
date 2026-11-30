"""Convert native MASK references from RGB565LE to PNG and bind their provenance."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
LAYERS = (1, 2, 4, 8)
WIDTH, HEIGHT, FRAME = 320, 240, 17
SOURCES = (
    'src/lab_kernels.cpp', 'src/lab_kernels.h',
    'src/life_bits.cpp', 'src/life_bits.h',
    'src/mask_kernels.cpp', 'src/mask_kernels.h',
    'tools/render_mask_preview.cpp', 'tools/render_mask_preview.py',
)


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def decode_rgb565le(data):
    if len(data) != WIDTH * HEIGHT * 2:
        raise ValueError('Expected exactly 153600 RGB565LE bytes')
    rgb = bytearray(WIDTH * HEIGHT * 3)
    for pixel_index in range(WIDTH * HEIGHT):
        offset = pixel_index * 2
        pixel = data[offset] | (data[offset + 1] << 8)
        red = (pixel >> 11) & 31
        green = (pixel >> 5) & 63
        blue = pixel & 31
        target = pixel_index * 3
        rgb[target] = red * 255 // 31
        rgb[target + 1] = green * 255 // 63
        rgb[target + 2] = blue * 255 // 31
    return bytes(rgb)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output-dir', type=Path, default=ROOT / 'evidence')
    parser.add_argument('--manifest', type=Path, default=ROOT / 'evidence' / 'build-manifest.json')
    parser.add_argument('--build-command', required=True)
    parser.add_argument('--compiler-version', required=True)
    args = parser.parse_args()
    output_dir = args.output_dir if args.output_dir.is_absolute() else ROOT / args.output_dir
    manifest_path = args.manifest if args.manifest.is_absolute() else ROOT / args.manifest
    manifest = json.loads(manifest_path.read_text(encoding='utf-8'))

    artifacts = []
    for layers in LAYERS:
        raw_path = output_dir / ('native-mask-preview-' + str(layers) + '.rgb565le')
        png_path = output_dir / ('native-mask-preview-' + str(layers) + '.png')
        raw = raw_path.read_bytes()
        image = Image.frombytes('RGB', (WIDTH, HEIGHT), decode_rgb565le(raw))
        image.save(png_path)
        artifacts.append({
            'layers': layers,
            'frame': FRAME,
            'rgb565le': raw_path.relative_to(ROOT).as_posix(),
            'rgb565le_bytes': len(raw),
            'rgb565le_sha256': hashlib.sha256(raw).hexdigest(),
            'png': png_path.relative_to(ROOT).as_posix(),
            'png_sha256': sha256(png_path),
        })

    try:
        git_commit = subprocess.check_output(
            ['git', 'rev-parse', 'HEAD'], cwd=str(ROOT), text=True
        ).strip()
    except (OSError, subprocess.CalledProcessError):
        git_commit = None
    metadata = {
        'classification': 'native host reference; not LCD GRAM readback or camera image',
        'pipeline': [
            'vl::initTables()',
            'vl::renderFast(frame,0,0,320,240,vl::Scene::Plasma,nullptr,17,false)',
            'vl::fillMaskPlanes(active_planes,layers,17)',
            'vl::applyMaskPlanesReference(frame,frame,planes,0,76800,layers)',
        ],
        'dimensions': {'width': WIDTH, 'height': HEIGHT, 'format': 'rgb565', 'raw_byte_order': 'little-endian'},
        'host_allocation_note': 'Host renderer uses a full 76800-pixel RGB565 buffer and complete packed mask planes; this is not a firmware memory requirement.',
        'firmware_source_manifest': manifest_path.relative_to(ROOT).as_posix(),
        'firmware_source_digest': manifest.get('source_digest'),
        'native_renderer_commit': git_commit,
        'native_compiler': args.compiler_version,
        'native_build_command': args.build_command,
        'source_sha256': {relative: sha256(ROOT / relative) for relative in SOURCES},
        'artifacts': artifacts,
    }
    sidecar = output_dir / 'native-mask-preview.json'
    sidecar.write_text(json.dumps(metadata, indent=2) + '\n', encoding='utf-8')
    print('PASS,native-mask-previews,count=4,frame=17,sidecar=' + sidecar.relative_to(ROOT).as_posix())


if __name__ == '__main__':
    main()
