"""Package built CYD applications with actual source, ELF and compiler evidence.
No serial, device enumeration, flashing or network operations are performed.
"""
import argparse
import hashlib
import json
from pathlib import Path
import platform
import re
import subprocess
import zipfile
from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[1]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def source_inventory(root):
    paths = [root / 'platformio.ini', *sorted((root / 'src').glob('*')), root / 'tools/identity.py']
    sha = hashlib.sha256()
    hashes = {}
    for path in paths:
        name, data = path.relative_to(root).as_posix(), path.read_bytes()
        sha.update(name.encode() + b'\0' + data)
        hashes[name] = digest(data)
    return sha.hexdigest(), hashes

def sections(path):
    with path.open('rb') as stream:
        elf = ELFFile(stream)
        if elf.header.e_machine != 'EM_XTENSA':
            raise ValueError('Expected target Xtensa ELF')
        return {s.name: {'bytes': s.header.sh_size, 'address': s.header.sh_addr,
                         'flags': s.header.sh_flags} for s in elf.iter_sections() if s.header.sh_flags & 2}

def section_deltas(current, baseline):
    # Include removed sections: iterating only current sections loses their
    # negative delta and makes the retained memory comparison incomplete.
    return {name: current.get(name, {}).get('bytes', 0) - baseline.get(name, {}).get('bytes', 0)
            for name in sorted(set(current) | set(baseline))}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--environment', required=True, choices=('cyd-materials-o2', 'cyd-materials-o3'))
    parser.add_argument('--label', required=True, choices=('candidate', 'instrumented-control'))
    parser.add_argument('--source-ref', required=True)
    parser.add_argument('--base-ref', default='32c947c5e2af850839770aad5ac444c78c8ebe0a')
    parser.add_argument('--source-overlay', default='none')
    parser.add_argument('--build-log', type=Path, required=True)
    parser.add_argument('--baseline-elf', type=Path)
    parser.add_argument('--pio-core', type=Path, default=Path.home() / '.platformio')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    root, output = args.root.resolve(), args.output.resolve()
    build = root / '.pio/build' / args.environment
    source_digest, hashes = source_inventory(root)
    image = (build / 'firmware.bin').read_bytes()
    if source_digest.encode() not in image:
        raise ValueError('Firmware lacks current source digest; rebuild before packaging')
    log_data = args.build_log.read_bytes()
    log = log_data.decode('utf-8', errors='strict')
    start = log.find('Processing ' + args.environment + ' ')
    if start < 0:
        raise ValueError('Verbose log lacks this environment')
    end = log.find('\nProcessing ', start + 1)
    environment_log = log[start:] if end < 0 else log[start:end]
    if '[SUCCESS]' not in environment_log:
        raise ValueError('Verbose log does not prove success')
    commands = [line for line in environment_log.splitlines()
                if re.match(r'(?:\S*/)?xtensa-esp32-elf-(?:g\+\+|gcc)\s', line)]
    project_commands = [line for line in commands
                        if f' -o .pio/build/{args.environment}/src/' in line and ' -c ' in line]
    links = [line for line in commands if 'firmware.elf' in line and ' -c ' not in line]
    if not project_commands or not links:
        raise ValueError('Need clean verbose compile/link commands, not up-to-date build output')
    if any('-flto' in line for line in commands):
        raise ValueError('Unexpected LTO; candidate preserves baseline compiler policy')
    opt = '-O3' if args.environment.endswith('o3') else '-O2'
    for line in project_commands:
        opts = re.findall(r'(?<!\S)-O(?:0|1|2|3|s|g|fast)(?!\S)', line)
        if not opts or opts[-1] != opt or '-DARDUINO_ARCH_ESP32' not in line:
            raise ValueError('Unexpected optimization or target flags')
        if '-DF_CPU=240000000L' not in line:
            raise ValueError('Expected F_CPU 240 MHz')
    target_sections = sections(build / 'firmware.elf')
    prior = sections(args.baseline_elf) if args.baseline_elf else {}
    baseline_elf_bytes = args.baseline_elf.read_bytes() if args.baseline_elf else None
    delta = section_deltas(target_sections, prior) if args.baseline_elf else None
    ram = re.search(r'RAM:\s+.*?used (\d+) bytes from (\d+) bytes', environment_log)
    flash = re.search(r'Flash:\s+.*?used (\d+) bytes from (\d+) bytes', environment_log)
    if not ram or not flash:
        raise ValueError('Missing actual PlatformIO RAM/flash size report')
    compiler_path = args.pio_core / 'packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-g++'
    compiler = subprocess.check_output([str(compiler_path), '--version'], text=True).splitlines()[0]
    packages = {}
    for directory in ('platforms/espressif32', 'packages/framework-arduinoespressif32',
                      'packages/toolchain-xtensa-esp32', 'packages/tool-esptoolpy', 'packages/tool-scons'):
        entry = args.pio_core / directory / 'package.json'
        if not entry.exists():
            entry = args.pio_core / directory / 'platform.json'
        if entry.exists():
            metadata = json.loads(entry.read_text())
            packages[directory] = {'version': metadata.get('version'), 'sha256': digest(entry.read_bytes())}
    board_path = args.pio_core / 'platforms/espressif32/boards/esp32dev.json'
    board = json.loads(board_path.read_text())
    if board['build']['mcu'] != 'esp32' or board['build']['f_cpu'] != '240000000L':
        raise ValueError('Expected classic ESP32 at 240 MHz')
    output.mkdir(parents=True, exist_ok=False)
    filename = f'{args.label}-{args.environment}.bin'
    (output / filename).write_bytes(image)
    artifacts = {}
    with zipfile.ZipFile(output / f'{args.label}-{args.environment}-build.zip', 'w', zipfile.ZIP_DEFLATED) as archive:
        for name in ('firmware.bin', 'firmware.elf', 'firmware.map'):
            data = (build / name).read_bytes()
            archive.writestr(name, data)
            artifacts[name] = {'sha256': digest(data), 'bytes': len(data)}
        if baseline_elf_bytes is not None:
            name = 'baseline-firmware.elf'
            archive.writestr(name, baseline_elf_bytes)
            artifacts[name] = {'sha256': digest(baseline_elf_bytes), 'bytes': len(baseline_elf_bytes)}
        archive.writestr('build-verbose.log', environment_log)
        archive.writestr('APPLICATION-ONLY.txt', 'Luna owns physical qualification. Application address: 0x10000.\n')
    with zipfile.ZipFile(output / 'firmware-sources.zip', 'w', zipfile.ZIP_DEFLATED) as archive:
        for name in hashes:
            archive.write(root / name, name)
    (output / 'compile-link-commands.txt').write_text('\n'.join(commands) + '\n')
    manifest = {
        'schema': 1, 'classification': 'TARGET_BUILD_ONLY_PHYSICAL_NOT_RUN',
        'label': args.label, 'environment': args.environment,
        'source_ref': args.source_ref, 'base_ref': args.base_ref,
        'source_overlay': args.source_overlay, 'source_digest': source_digest,
        'source_sha256': hashes, 'firmware_sha256': digest(image), 'firmware_bytes': len(image),
        'firmware_filename': filename, 'artifact_hashes': artifacts,
        'compiler': compiler, 'packages': packages, 'build_host': platform.platform(),
        'board_definition': board, 'board_definition_sha256': digest(board_path.read_bytes()),
        'cpu_mhz': 240, 'lcd_write_hz': 40000000, 'psram_required': False,
        'source_optimization': opt, 'lto': False,
        'pio_ram_used_bytes': int(ram[1]), 'pio_ram_capacity_bytes': int(ram[2]),
        'pio_flash_used_bytes': int(flash[1]), 'pio_app_capacity_bytes': int(flash[2]),
        'elf_alloc_sections': target_sections, 'baseline_elf_alloc_sections': prior or None,
        'baseline_elf_sha256': digest(baseline_elf_bytes) if baseline_elf_bytes is not None else None,
        'baseline_elf_section_delta_bytes': delta,
        'build_log_sha256': digest(log_data),
        'compile_link_commands_sha256': digest((output / 'compile-link-commands.txt').read_bytes()),
        'full_quality_default': True, 'optional_quality_variant': 'block2', 'physical_status': 'NOT_RUN',
    }
    (output / 'build-manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    print(json.dumps({'output': str(output), 'firmware_sha256': digest(image),
                      'firmware_bytes': len(image), 'source_digest': source_digest,
                      'source_ref': args.source_ref, 'label': args.label,
                      'environment': args.environment,
                      'pio_ram_used_bytes': int(ram[1]), 'pio_flash_used_bytes': int(flash[1]),
                      'baseline_elf_section_delta_bytes': delta}, indent=2))

if __name__ == '__main__':
    main()
