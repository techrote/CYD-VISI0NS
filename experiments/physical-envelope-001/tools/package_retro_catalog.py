"""Package the reproducible 140-scene classic ESP32 CYD catalog images."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import zipfile


ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parents[1]
APP_PARTITION_BYTES = 3_145_728
SOURCE_INPUTS = [ROOT / 'platformio.ini', *sorted((ROOT / 'src').glob('*')),
                 ROOT / 'tools/identity.py']
QUALIFICATION_INPUTS = [ROOT / 'tools/retro_catalog_check.cpp',
                        ROOT / 'tools/gen_hq_tables.py',
                        ROOT / 'tools/retro_hq_report.py',
                        ROOT / 'tools/retro_oracle.cpp',
                        ROOT / 'tools/compare_retro_ab.py',
                        ROOT / 'tools/retro_catalog_report.py',
                        ROOT / 'tools/package_retro_catalog.py']


def digest_inputs(paths):
    digest = hashlib.sha256()
    for path in paths:
        digest.update(path.relative_to(ROOT).as_posix().encode('utf-8') + b'\0' + path.read_bytes())
    return digest.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidate', default='retro-catalog-candidate-001')
    parser.add_argument('--env-prefix', default='cyd-retro-catalog')
    parser.add_argument('--usage-o2', type=int, default=403_489)
    parser.add_argument('--usage-o3', type=int, default=403_693)
    parser.add_argument('--static-ram', type=int, default=29_584)
    parser.add_argument('--rendering', default='native 320x240; no scaling, overlay, audio or network; row-4 double-buffered DMA')
    args = parser.parse_args()
    output = ROOT / 'evidence' / args.candidate
    if output.exists() and any(output.iterdir()):
        raise SystemExit(f'refusing to overwrite non-empty candidate directory: {output}')
    output.mkdir(parents=True, exist_ok=True)

    images = {}
    for profile in ('o2', 'o3'):
        source = ROOT / '.pio/build' / f'{args.env_prefix}-{profile}' / 'firmware.bin'
        if not source.is_file():
            raise SystemExit(f'missing {profile.upper()} target image: {source}')
        target = output / f'firmware-{profile}.bin'
        shutil.copyfile(source, target)
        data = target.read_bytes()
        images[profile.upper()] = {
            'file': target.name,
            'bytes': len(data),
            'sha256': hashlib.sha256(data).hexdigest(),
            'md5': hashlib.md5(data).hexdigest(),
            'app_partition_occupancy_percent': round(100 * len(data) / APP_PARTITION_BYTES, 3),
        }

    snapshot = output / 'source-snapshot.zip'
    with zipfile.ZipFile(snapshot, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for path in [*SOURCE_INPUTS, *QUALIFICATION_INPUTS]:
            archive.write(path, path.relative_to(ROOT).as_posix())

    try:
        branch = subprocess.check_output(['git', '-C', str(REPO), 'branch', '--show-current'], text=True).strip()
        commit = subprocess.check_output(['git', '-C', str(REPO), 'rev-parse', 'HEAD'], text=True).strip()
    except (OSError, subprocess.CalledProcessError):
        branch, commit = 'unknown', 'unknown'

    manifest = {
        'schema': 1,
        'candidate': output.name,
        'repository': 'https://github.com/techrote/CYD-VISI0NS',
        'branch': branch,
        'base_commit': commit,
        'source_digest': digest_inputs(SOURCE_INPUTS),
        'source_digest_inputs': [path.relative_to(ROOT).as_posix() for path in SOURCE_INPUTS],
        'supplemental_qualification_files': [path.relative_to(ROOT).as_posix()
                                             for path in QUALIFICATION_INPUTS],
        'target': {
            'mcu': 'ESP32-D0WD-V3 rev3, dual-core LX6 at 240 MHz',
            'flash_bytes': 4_194_304,
            'psram_bytes': 0,
            'display': 'ILI9341 320x240 RGB565, SPI2, write 40 MHz, read 4 MHz',
        },
        'rendering': args.rendering,
        'scene_ranges': {
            '24_fps_target': [0, 15],
            '30_fps_target': [16, 31],
            '18_fps_target': [32, 67],
            '26_fps_target': [68, 103],
            '32_fps_target': [104, 139],
        },
        'qualification_protocol': {
            'measurement': 'p95 completed-frame interval, render plus DMA completion and cooperative task yield',
            'samples_per_scene': 120,
            'repetitions': 3,
            'warmups_per_repetition': 3,
            'thresholds_us': {str(rate): 1_000_000 // rate for rate in (18, 24, 26, 30, 32)},
            'physical_required': True,
        },
        'toolchain': 'PlatformIO espressif32 7.1.3, Arduino ESP32 2.0.17, Xtensa GCC 8.4, LovyanGFX 1.2.32',
        'build_usage_bytes': {'O2': args.usage_o2, 'O3': args.usage_o3},
        'application_partition_bytes': APP_PARTITION_BYTES,
        'static_ram_bytes': {'O2': args.static_ram, 'O3': args.static_ram},
        'images': images,
        'source_snapshot': {'file': snapshot.name,
                            'sha256': hashlib.sha256(snapshot.read_bytes()).hexdigest()},
        'status': 'built and host-validated; physical performance qualification pending',
    }
    (output / 'build-manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({'manifest': str(output / 'build-manifest.json'),
                      'source_digest': manifest['source_digest'], 'images': images}, indent=2))


if __name__ == '__main__':
    main()
