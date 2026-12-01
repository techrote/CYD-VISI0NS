"""Archive the exact classic-CYD materials firmware, sources, and provenance."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import zipfile


ROOT = Path(__file__).resolve().parents[1]
BOARD = {
    'model': 'ESP32-D0WD-V3 revision 3.1',
    'mac': 'b8:bb:11:82:b2:24',
    'cpu_mhz': 240,
    'flash_bytes': 4194304,
    'psram': False,
    'display': '320x240 ILI9341 RGB565, 40MHz SPI writes, 4MHz reads',
}


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'evidence/material-image-001')
    args = parser.parse_args()

    paths = [ROOT / 'platformio.ini', *sorted((ROOT / 'src').glob('*')),
             ROOT / 'tools/identity.py']
    source_hash = hashlib.sha256()
    for path in paths:
        source_hash.update(path.relative_to(ROOT).as_posix().encode() + b'\0' + path.read_bytes())

    destination = args.output
    destination.mkdir(parents=True, exist_ok=False)
    builds = []
    boot_app0 = Path('C:/Users/_/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin')
    for profile in ('O2', 'O3'):
        environment = 'cyd-materials-' + profile.lower()
        build_dir = ROOT / '.pio/build' / environment
        image = (build_dir / 'firmware.bin').read_bytes()
        entry = {
            'environment': environment,
            'optimization': profile,
            'firmware_bytes': len(image),
            'sha256': sha256(image),
            'md5': hashlib.md5(image).hexdigest(),
            'pio_reported_ram_bytes': 118128,
            'pio_reported_flash_bytes': 500745 if profile == 'O2' else 514645,
        }
        builds.append(entry)
        (destination / (environment + '.bin')).write_bytes(image)
        with zipfile.ZipFile(destination / (environment + '.zip'), 'w', zipfile.ZIP_DEFLATED) as archive:
            for name in ('firmware.bin', 'firmware.elf', 'firmware.map', 'bootloader.bin', 'partitions.bin'):
                archive.write(build_dir / name, name)
            archive.writestr('boot_app0.bin', boot_app0.read_bytes())
            archive.writestr(
                'FLASH-OFFSETS.txt',
                'COM28 mission CYD only; MAC b8:bb:11:82:b2:24. Application-only write at 0x10000. '
                'Manual BOOT/reset is required. Bootloader/partition table are archived for provenance '
                'but are not flashed. ESP32 4MB DIO 40MHz; CPU 240MHz.\n')

    source_files = [*paths,
                    ROOT / 'MATERIALS-001.md', ROOT / 'README.md', ROOT / 'HANDOVER.md',
                    ROOT / 'research/shader-reference/INDEX.md',
                    ROOT / 'research/shader-reference/index.json',
                    ROOT / 'research/shader-reference/cybersand-materials.parameters.json',
                    *sorted((ROOT / 'research/shader-reference').glob('cybersand-*.md')),
                    *[ROOT / 'tools' / name for name in (
                        'capture.py', 'compare_screenshots.py', 'material_gallery.cpp',
                        'material_gallery.py', 'material_report.py', 'package_materials.py',
                        'screenshots.py', 'test_material_validation.py')]]
    with zipfile.ZipFile(destination / 'firmware-sources.zip', 'w', zipfile.ZIP_DEFLATED) as archive:
        for path in source_files:
            archive.write(path, path.relative_to(ROOT).as_posix())

    manifest = {
        'schema': 1,
        'repository': 'https://github.com/techrote/CYD-VISI0NS',
        'branch': 'lab/cyd-materials-001',
        'source_commit': subprocess.check_output(
            ['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip(),
        'source_digest': source_hash.hexdigest(),
        'source_sha256': {p.relative_to(ROOT).as_posix(): sha256(p.read_bytes()) for p in paths},
        'board': BOARD,
        'platform': 'Espressif32 7.1.3 / PlatformIO 6.2.0',
        'framework': 'Arduino ESP32 2.0.17 / ESP-IDF 4.4.7',
        'toolchain': 'Xtensa ESP32 GCC 8.4.0+2021r2-patch5',
        'display_library': 'LovyanGFX 1.2.32',
        'builds': builds,
        'status': 'Built and native-qualified; installation and physical qualification are recorded by COM28 receipts.',
        'flash_policy': 'Flash application image only at 0x10000 after positively checking the COM28 MAC; no bootloader/partition write.',
    }
    (destination / 'build-manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    print(json.dumps(manifest, indent=2))


if __name__ == '__main__':
    main()
