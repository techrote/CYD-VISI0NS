"""Archive reviewed oil builds and exact sources without replacing lab manifests."""
import hashlib
import argparse
import json
from pathlib import Path
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'evidence/oil-physical-image')
    args=parser.parse_args()
    paths = [ROOT / 'platformio.ini', *sorted((ROOT / 'src').glob('*')), ROOT / 'tools/identity.py']
    digest = hashlib.sha256()
    for path in paths:
        digest.update(path.relative_to(ROOT).as_posix().encode() + b'\0' + path.read_bytes())
    destination = args.output
    destination.mkdir(exist_ok=False)
    builds = []
    for environment in ('cyd-oil-o2', 'cyd-oil-o3', 'cyd-lab-o2', 'cyd-lab-o3'):
        build = ROOT / '.pio/build' / environment
        data = (build / 'firmware.bin').read_bytes()
        entry = dict(environment=environment, firmware_bytes=len(data),
                     sha256=hashlib.sha256(data).hexdigest(), md5=hashlib.md5(data).hexdigest())
        builds.append(entry)
        if environment.startswith('cyd-oil'):
            (destination / (environment + '.bin')).write_bytes(data)
            with zipfile.ZipFile(destination / (environment + '.zip'), 'w', zipfile.ZIP_DEFLATED) as archive:
                for name in ('firmware.bin', 'firmware.elf', 'firmware.map', 'bootloader.bin', 'partitions.bin'):
                    archive.write(build / name, name)
                archive.writestr('FLASH-OFFSETS.txt', 'COM28 mission MAC b8:bb:11:82:b2:24 only. Application-only write at 0x10000. Manual BOOT/reset. No bootloader/partition changes authorized by this test.\n')
    with zipfile.ZipFile(destination / 'firmware-sources.zip', 'w', zipfile.ZIP_DEFLATED) as archive:
        for path in paths:
            archive.write(path, path.relative_to(ROOT).as_posix())
    manifest = dict(schema=1, repository='https://github.com/techrote/CYD-VISI0NS',
                    upstream_pr=11, upstream_head='3079136664aaa84b2d5f665c975796fd4e1c0bc6',
                    source_commit=subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip(),
                    source_digest=digest.hexdigest(), builds=builds,
                    source_sha256={p.relative_to(ROOT).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in paths},
                    sdk='Arduino ESP32 2.0.17 / IDF v4.4.7-dirty',
                    toolchain='Xtensa GCC 8.4.0+2021r2-patch5', platform='espressif32@7.1.3',
                    library='LovyanGFX@1.2.32', optimization='O2; application-only O3 with O2 framework/library',
                    status='Built; installation is established by flash log and runtime receipts')
    (destination / 'build-manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    print(json.dumps(manifest, indent=2))


if __name__ == '__main__':
    main()
