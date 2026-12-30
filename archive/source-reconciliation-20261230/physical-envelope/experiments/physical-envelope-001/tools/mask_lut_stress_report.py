"""Validate and report repeated fresh-boot sustained mask-LUT comparisons."""
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path

from capture import MASK_COMMANDS, mask_blocks, validate_mask_records

ROOT = Path(__file__).resolve().parents[1]
METHODS = ('mask-fast', 'grouped-lut')


def quantile(values, q):
    ordered = sorted(values)
    return ordered[max(0, math.ceil(len(ordered) * q) - 1)]


def fields(line):
    return dict(cell.split('=', 1) for cell in line.split(',')[1:] if '=' in cell)


def load_capture(path, manifest):
    receipt = json.loads((path / 'receipt.json').read_text())
    commands = receipt.get('commands')
    if receipt.get('status') != 'complete' or commands != receipt.get('completed'):
        raise RuntimeError(f'{path}: incomplete capture receipt')
    stress_commands = [command for command in commands if command.split()[0].upper() == 'MASKLUTSTRESS']
    if len(stress_commands) != 2 or commands.count('MASKCHECK') != 2 or 'MASKLUTCHECK' not in commands:
        raise RuntimeError(f'{path}: missing repeated LUT qualification sequence')
    if not (commands.index('REBOOT') < commands.index('MODE 3') < commands.index('ROWS 8')
            < commands.index('MASKCHECK') < commands.index('MASKLUTCHECK')
            < commands.index(stress_commands[0]) < commands.index(stress_commands[1])
            < max(i for i, command in enumerate(commands) if command == 'MASKCHECK')):
        raise RuntimeError(f'{path}: qualification commands are out of order')
    raw = (path / 'serial-rx.bin').read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    if digest != receipt.get('serial_rx_sha256'):
        raise RuntimeError(f'{path}: raw serial SHA256 mismatch')
    lines = raw.decode('utf-8', errors='replace').splitlines()
    identities = {line for line in lines if line.startswith('IDENTITY,')}
    provenances = {line for line in lines if line.startswith('PROVENANCE,')}
    if identities != {receipt.get('identity')} or provenances != {receipt.get('provenance')}:
        raise RuntimeError(f'{path}: raw ID/provenance differs from receipt')
    identity = receipt.get('identity', '')
    provenance = receipt.get('provenance', '')
    if ('model=ESP32-D0WD-V3' not in identity or 'cpu_mhz=240' not in identity
            or 'flash_bytes=4194304' not in identity
            or 'source_digest=' + manifest.get('source_digest', '') not in provenance):
        raise RuntimeError(f'{path}: identity/source differs from the current lab build')
    build = next((item for item in manifest.get('builds', [])
                  if item.get('sha256', '').lower() == receipt.get('firmware_sha256', '').lower()), None)
    if not build:
        raise RuntimeError(f'{path}: firmware image is absent from the current build manifest')
    blocks = mask_blocks(lines)
    mask_commands = [command for command in commands if command.split()[0].upper() in MASK_COMMANDS]
    if [name for name, _ in blocks] != [command.split()[0].upper() for command in mask_commands]:
        raise RuntimeError(f'{path}: mask block list differs from the receipt')
    for command, (name, records) in zip(mask_commands, blocks):
        validate_mask_records(command, records)
        if name not in {'MASKCHECK', 'MASKLUTCHECK', 'MASKLUTSTRESS'}:
            raise RuntimeError(f'{path}: unexpected mask command {name}')

    phases = []
    for command, (name, records) in zip(mask_commands, blocks):
        if name != 'MASKLUTSTRESS':
            continue
        begin = fields(records[0])
        summary = fields(next(line for line in records if line.startswith('MASKLUTSTRESS_END,')))
        windows = [fields(line) for line in records if line.startswith('MASKLUTSTRESS_WINDOW,')]
        method = summary['method']
        table_rows = [fields(line) for line in records if line.startswith('MASK_LUT_MEMORY,')]
        setup_rows = [fields(line) for line in records if line.startswith('MASK_LUT_SETUP,')]
        phases.append({'command': command, 'method': method, 'begin': begin, 'summary': summary,
                       'windows': windows, 'table': table_rows[0] if table_rows else None,
                       'setup': setup_rows[0] if setup_rows else None})
    if [phase['method'] for phase in phases] not in (['mask-fast', 'grouped-lut'], ['grouped-lut', 'mask-fast']):
        raise RuntimeError(f'{path}: invalid method order')
    return {'path': path, 'receipt': receipt, 'raw_sha256': digest, 'identity': identity,
            'provenance': provenance, 'build': build, 'phases': phases}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', action='append', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    manifest = json.loads((ROOT / 'evidence/build-manifest.json').read_text())
    captures = [load_capture(path, manifest) for path in args.capture]
    if len(captures) < 2:
        raise RuntimeError('At least two fresh-boot paired captures are required')
    if (len({item['path'].resolve() for item in captures}) != len(captures)
            or len({item['raw_sha256'] for item in captures}) != len(captures)):
        raise RuntimeError('Duplicate capture path or raw serial SHA256')
    signature = (captures[0]['receipt'].get('firmware_sha256'), captures[0]['identity'], captures[0]['provenance'])
    if any((item['receipt'].get('firmware_sha256'), item['identity'], item['provenance']) != signature
           for item in captures[1:]):
        raise RuntimeError('Cannot pool different image, hardware identity or source provenance')
    durations = {int(phase['begin']['seconds']) for item in captures for phase in item['phases']}
    if len(durations) != 1:
        raise RuntimeError('Cannot pool mismatched stress durations')

    grouped_tables = [phase['table'] for item in captures for phase in item['phases']
                      if phase['method'] == 'grouped-lut']
    grouped_setups = [phase['setup'] for item in captures for phase in item['phases']
                      if phase['method'] == 'grouped-lut']
    table_hashes = {row['bytes'] for row in grouped_tables}
    setup_hashes = {row['hash'].lower() for row in grouped_setups}
    if table_hashes != {'4096'} or len(setup_hashes) != 1:
        raise RuntimeError('Grouped LUT allocation or table hash changed between boots')

    pooled = {method: [] for method in METHODS}
    windows = {method: [] for method in METHODS}
    run_rows, window_rows = [], []
    for cohort, item in enumerate(captures):
        for phase in item['phases']:
            method, summary = phase['method'], phase['summary']
            if int(summary['table_bytes']) != (4096 if method == 'grouped-lut' else 0):
                raise RuntimeError('Stress method allocated an unexpected table size')
            pooled[method].append(summary)
            pooled_windows = windows[method]
            for window in phase['windows']:
                pooled_windows.append(window)
                window_rows.append({'cohort': cohort, 'method': method, **window})
            run_rows.append({'cohort': cohort, 'capture': item['path'].as_posix(),
                             'method': method, 'elapsed_us': summary['elapsed_us'],
                             'frames': summary['frames'], 'interval_samples': summary['interval_samples'],
                             'mean_interval_us': summary['mean_interval_us'],
                             'fps': f"{1e6 / int(summary['mean_interval_us']):.4f}",
                             'min_interval_us': summary['min_interval_us'],
                             'max_interval_us': summary['max_interval_us'],
                             'free_before': summary['free_before'], 'free_after': summary['free_after'],
                             'largest_before': summary['largest_before'], 'largest_after': summary['largest_after'],
                             'table_bytes': summary['table_bytes'], 'setup_us': summary['setup_us'],
                             'final_tile_hash': summary['final_tile_hash'],
                             'raw_sha256': item['raw_sha256']})

    args.output.mkdir(parents=True, exist_ok=False)
    run_fields = list(run_rows[0])
    with (args.output / 'runs.csv').open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=run_fields); writer.writeheader(); writer.writerows(run_rows)
    window_fields = list(window_rows[0])
    with (args.output / 'windows.csv').open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=window_fields); writer.writeheader(); writer.writerows(window_rows)
    members = [{'capture': item['path'].as_posix(), 'raw_sha256': item['raw_sha256'],
                'receipt': item['receipt']} for item in captures]
    (args.output / 'captures.json').write_text(json.dumps(members, indent=2) + '\n')

    report = ['# Sustained 8-plane renderer vs grouped LUT', '',
              'Only complete repeated fresh-boot captures with exact image, board identity, source provenance, mask-equivalence pre/post checks, requested duration, interval/window coverage, and heap-integrity results are pooled.', '',
              f'- Firmware SHA-256: `{signature[0]}`', f'- Identity: `{signature[1]}`',
              f'- Provenance: `{signature[2]}`', f'- Fresh-boot paired cohorts: {len(captures)}',
              f'- Phase duration: {next(iter(durations))} s per method',
              f'- Grouped LUT table: 4096 B, deterministic hash `{next(iter(setup_hashes))}`', '',
              '## Sustained displayed-frame cadence', '',
              'The interval is the firmware software-completion interval between rendered and DMA-drained frames, including the one millisecond yield. It is not optical refresh or a direct CPU occupancy measurement. The first interval in each phase is discarded because it crosses a prior command boundary.', '',
              '| Method | Runs | Median mean interval µs | Median interval FPS | Median frames | Min observed interval µs | Max observed interval µs |',
              '| --- | ---: | ---: | ---: | ---: | ---: | ---: |']
    medians = {}
    for method in METHODS:
        rows = pooled[method]
        means = [int(row['mean_interval_us']) for row in rows]
        fps = [1e6 / value for value in means]
        medians[method] = quantile(means, .5)
        report.append(f"| {method} | {len(rows)} | {quantile(means,.5)} | {quantile(fps,.5):.3f} | "
                      f"{quantile([int(row['frames']) for row in rows],.5)} | "
                      f"{min(int(row['min_interval_us']) for row in rows)} | "
                      f"{max(int(row['max_interval_us']) for row in rows)} |")
    improvement = 100.0 * (medians['mask-fast'] - medians['grouped-lut']) / medians['mask-fast']
    report += ['', f'Median cadence improvement for the grouped LUT against fast: **{improvement:.2f}%** based on paired per-boot phases.', '',
               '## Per-boot paired results', '',
               '| Cohort | First method | Fast mean interval µs | Grouped mean interval µs | Grouped cadence change |',
               '| ---: | --- | ---: | ---: | ---: |']
    for cohort, item in enumerate(captures):
        by_method = {phase['method']: int(phase['summary']['mean_interval_us']) for phase in item['phases']}
        delta = 100.0 * (by_method['mask-fast'] - by_method['grouped-lut']) / by_method['mask-fast']
        report.append(f"| {cohort} | {item['phases'][0]['method']} | {by_method['mask-fast']} | "
                      f"{by_method['grouped-lut']} | {delta:+.2f}% |")
    report += ['', '## Heap and window evidence', '',
               'Each phase records internal free heap and largest block before allocation, after frame workload and after releasing the candidate table and mask planes. One-minute windows provide a drift check; the first and final windows may be shorter only when a phase is explicitly stopped.', '',
               '| Method | Median free before B | Median free after B | Median largest after B | Median table setup µs |',
               '| --- | ---: | ---: | ---: | ---: |']
    for method in METHODS:
        rows = pooled[method]
        setup = [int(row['setup_us']) for row in rows]
        report.append(f"| {method} | {quantile([int(row['free_before']) for row in rows],.5)} | "
                      f"{quantile([int(row['free_after']) for row in rows],.5)} | "
                      f"{quantile([int(row['largest_after']) for row in rows],.5)} | "
                      f"{quantile(setup,.5)} |")
    report += ['', '### Completion cadence by minute window', '',
               '| Method | Window samples | Median window mean µs | First window median µs | Last window median µs |',
               '| --- | ---: | ---: | ---: | ---: |']
    for method in METHODS:
        values = windows[method]
        first = [int(item['mean_interval_us']) for item in values if int(item['index']) == 0]
        # Each capture is independently indexed; collect its last window explicitly.
        last_values = []
        for item in captures:
            matching = next(phase for phase in item['phases'] if phase['method'] == method)
            last_values.append(int(matching['windows'][-1]['mean_interval_us']))
        report.append(f"| {method} | {len(values)} | {quantile([int(row['mean_interval_us']) for row in values],.5)} | "
                      f"{quantile(first,.5)} | {quantile(last_values,.5)} |")
    report += ['', '## Reproduction records', '']
    for index, item in enumerate(captures):
        report.append(f"- Cohort {index}: `{item['path'].as_posix()}`; serial SHA-256 `{item['raw_sha256']}`; order `{item['phases'][0]['method']}` then `{item['phases'][1]['method']}`.")
    report += ['', 'The measurements qualify software behavior for this image and board. They do not establish optical refresh, general application latency, or CPU occupancy.', '']
    (args.output / 'report.md').write_text('\n'.join(report))
    print('Pooled', len(captures), 'fresh-boot paired LUT stress captures into', args.output)


if __name__ == '__main__':
    main()
