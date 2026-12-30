"""Validate and pool complete repeated COM28 ordered-mask LUT comparisons."""
import argparse
import csv
import hashlib
import json
import math
from collections import defaultdict
from pathlib import Path

from capture import MASK_COMMANDS, MASK_LAYERS, mask_blocks, raw_record, validate_mask_records

ROOT = Path(__file__).resolve().parents[1]
METHODS = ('mask-fast', 'grouped-lut', 'full-lut')
FRAME_TAGS = ('MLFR', 'MLFC', 'MLFU', 'MLFW', 'MLFI')


def quantile(values, q):
    ordered = sorted(values)
    return ordered[max(0, math.ceil(len(ordered) * q) - 1)]


def load_capture(path):
    receipt = json.loads((path / 'receipt.json').read_text())
    if receipt.get('status') != 'complete' or receipt.get('commands') != receipt.get('completed'):
        raise RuntimeError(f'{path}: incomplete capture receipt')
    required = {'REBOOT', 'MODE 3', 'ROWS 8', 'MASKCHECK', 'MASKLUTCHECK',
                'MASKLUTKERNELS', 'MASKLUTFRAMES'}
    if not required.issubset(set(receipt['commands'])):
        raise RuntimeError(f'{path}: missing qualification commands')
    commands = receipt['commands']
    if (commands.count('REBOOT') != 1 or commands.count('MODE 3') != 1 or commands.count('ROWS 8') != 1
            or commands.count('MASKCHECK') != 2
            or not (commands.index('REBOOT') < commands.index('MODE 3') < commands.index('ROWS 8')
                    < commands.index('MASKCHECK') < commands.index('MASKLUTCHECK')
                    < commands.index('MASKLUTKERNELS') < commands.index('MASKLUTFRAMES')
                    < max(i for i, value in enumerate(commands) if value == 'MASKCHECK'))):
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
    manifest = json.loads((ROOT / 'evidence/build-manifest.json').read_text())
    built = {item.get('sha256', '').lower() for item in manifest.get('builds', [])}
    if (receipt.get('firmware_sha256', '').lower() not in built
            or 'source_digest=' + manifest.get('source_digest', '') not in receipt.get('provenance', '')):
        raise RuntimeError(f'{path}: firmware/source differ from the current build manifest')
    blocks = mask_blocks(lines)
    mask_commands = [command for command in receipt['commands'] if command.split()[0].upper() in MASK_COMMANDS]
    if [name for name, _ in blocks] != [command.split()[0].upper() for command in mask_commands]:
        raise RuntimeError(f'{path}: mask block list differs from receipt')
    for command, (name, records) in zip(mask_commands, blocks):
        validate_mask_records(command, records)
        if name not in {'MASKCHECK', 'MASKLUTCHECK', 'MASKLUTKERNELS', 'MASKLUTFRAMES'}:
            raise RuntimeError(f'{path}: unexpected mask command {name}')

    raw_groups = defaultdict(list)
    for line in lines:
        parsed = raw_record(line)
        if parsed and parsed[0] in {'MLK', 'MLFR', 'MLFC', 'MLFU', 'MLFW', 'MLFI'}:
            tag, key, values = parsed
            raw_groups[(tag, *key[:3])].extend(values)

    hashes = {}
    for line in lines:
        if line.startswith(('MASK_LUT_KERNEL_HASH,', 'MASK_LUT_FRAME_HASH,')):
            fields = line.split(',')
            key = tuple(fields[:-1])
            if key in hashes:
                raise RuntimeError(f'{path}: duplicate output hash {key}')
            hashes[key] = fields[-1].lower()
    setups, memory = defaultdict(list), defaultdict(list)
    for line in lines:
        if line.startswith('MASK_LUT_SETUP,'):
            fields = dict(cell.split('=', 1) for cell in line.split(',')[1:])
            setups[(fields['mode'], fields['layers'])].append(fields)
        elif line.startswith('MASK_LUT_MEMORY,'):
            fields = dict(cell.split('=', 1) for cell in line.split(',')[1:])
            memory[(fields['mode'], fields['layers'])].append(fields)
    context = next(line for line in lines if line.startswith('MASK_LUT_FRAME_CONTEXT,'))
    context_fields = dict(cell.split('=', 1) for cell in context.split(',')[1:])
    if context_fields.get('mode') != '3' or context_fields.get('rows') != '8':
        raise RuntimeError(f'{path}: LUT frame context differs from MODE3/ROWS8 request')
    signature = (receipt.get('firmware_sha256'), receipt.get('identity'), receipt.get('provenance'), context)
    return {'path': path, 'receipt': receipt, 'raw_sha256': digest, 'signature': signature,
            'raw_groups': raw_groups, 'hashes': hashes, 'setups': setups, 'memory': memory}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', action='append', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    captures = [load_capture(path) for path in args.capture]
    if not captures:
        raise RuntimeError('No captures supplied')
    if (len({item['path'].resolve() for item in captures}) != len(captures)
            or len({item['raw_sha256'] for item in captures}) != len(captures)):
        raise RuntimeError('Duplicate capture path or raw serial SHA256')
    signature = captures[0]['signature']
    output_hashes = captures[0]['hashes']
    setup_hashes = {key: tuple(value['hash'] for value in values)
                    for key, values in captures[0]['setups'].items()}
    for (mode, layers), values in captures[0]['setups'].items():
        expected_count = 3 if layers == '8' else 2
        if len(values) != expected_count:
            raise RuntimeError(f'Unexpected number of {mode}/{layers} LUT setup measurements')
    for item in captures[1:]:
        if item['signature'] != signature:
            raise RuntimeError('Cannot pool different firmware, identity, provenance or display context')
        if item['hashes'] != output_hashes:
            raise RuntimeError('Deterministic LUT output hashes changed between fresh boots')
        if {key: tuple(value['hash'] for value in values)
                for key, values in item['setups'].items()} != setup_hashes:
            raise RuntimeError('LUT table contents changed between fresh boots')

    raw_groups = defaultdict(list)
    for item in captures:
        for (tag, method, layers, index), values in item['raw_groups'].items():
            raw_groups[(tag, method, layers, index)].extend(values)

    rows = []
    for (tag, method, layers, index), values in sorted(raw_groups.items()):
        mean = sum(values) / len(values)
        rows.append({'tag': tag, 'method': method, 'layers': layers, 'rows_or_strategy': index,
                     'n': len(values), 'min_us': min(values), 'median_us': quantile(values, .5),
                     'p95_us': quantile(values, .95),
                     'p99_us': quantile(values, .99) if len(values) >= 100 else '',
                     'max_us': max(values), 'mean_us': round(mean, 3),
                     'fps_from_interval': round(1e6 / mean, 3) if tag == 'MLFI' and mean else ''})
    if not rows:
        raise RuntimeError('No accepted LUT timing rows')

    args.output.mkdir(parents=True, exist_ok=False)
    with (args.output / 'summary.csv').open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    members = [{'capture': item['path'].as_posix(), 'raw_sha256': item['raw_sha256'],
                'receipt': item['receipt']} for item in captures]
    (args.output / 'captures.json').write_text(json.dumps(members, indent=2) + '\n')

    index = {(row['tag'], row['method'], row['layers'], row['rows_or_strategy']): row for row in rows}
    report = ['# 1bpp modifier LUT comparison', '',
              'Only complete fresh-boot captures with exact image, identity, provenance and display context, raw serial SHA256, full logical LUT checks, exact timing grids, matching output hashes and matching LUT table hashes are pooled.', '',
              f'- Firmware SHA-256: `{signature[0]}`', f'- Identity: `{signature[1]}`',
              f'- Provenance: `{signature[2]}`', f'- Matched fresh boots: {len(captures)}',
              f'- Frame context: `{signature[3]}`', '',
              '## Setup and retained memory', '',
              '`setup_us` includes internal heap allocation and table construction. Memory rows record free internal byte heap and largest block immediately after the grouped table and again after the full table. Both candidates coexist for A/B comparisons, so the full-table row is the combined working set; the individual payload size is reported separately.', '',
              '| Layers | LUT | Bytes | Setup median µs | Free heap median after allocation | Largest block median |',
              '| ---: | --- | ---: | ---: | ---: | ---: |']
    for layers in MASK_LAYERS:
        for mode in ('grouped', 'full'):
            setup = [int(fields['setup_us']) for item in captures
                     for fields in item['setups'][(mode, layers)]]
            memories = [fields for item in captures for fields in item['memory'][(mode, layers)]]
            byte_count = int(memories[0]['bytes'])
            free = quantile([int(fields['free']) for fields in memories], .5)
            largest = quantile([int(fields['largest']) for fields in memories], .5)
            report.append(f'| {layers} | {mode} | {byte_count} | {quantile(setup, .5)} | {free} | {largest} |')

    report += ['', '## Isolated apply kernels', '',
               '`MLK` times application only over a precomputed plasma tile and full precomputed mask planes. Each pooled cell has 256 samples per repetition, for 3 repetitions per fresh boot. Method order rotates cyclically by repetition.', '',
               '| Layers | Rows | Fast median µs | Grouped median µs | Fast/grouped | Full median µs | Fast/full |',
               '| ---: | ---: | ---: | ---: | ---: | ---: | ---: |']
    for layers in MASK_LAYERS:
        for size, row_count in (('0', 8), ('1', 16)):
            fast = index[('MLK', 'mask-fast', layers, size)]['median_us']
            grouped = index[('MLK', 'grouped-lut', layers, size)]['median_us']
            full = index[('MLK', 'full-lut', layers, size)]['median_us']
            report.append(f'| {layers} | {row_count} | {fast} | {grouped} | {round(fast/grouped,3) if grouped else "undefined"} | {full} | {round(fast/full,3) if full else "undefined"} |')

    report += ['', '## Complete displayed frame paths', '',
               '`MLFR` includes full mask generation, tile rendering/composition and LCD transfer. `MLFC` and `MLFW` are overlapping elapsed boundaries; `MLFU` is a generation subspan already included in `MLFC` and `MLFR`. `MLFI` is the software completion interval including yield, not optical refresh. Output hashes cover the final tile after DMA drain and native byte-order normalization; `MASKLUTCHECK` separately compares every logical row at five phases through direct and split worker/wire paths.', '',
               '| Method | Schedule | n | Median frame µs | Median compute µs | Median fill µs | Median submit+wait µs | Mean interval µs | Mean FPS |',
               '| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |']
    for method in METHODS:
        for strategy in ('0', '1'):
            interval = index[('MLFI', method, '8', strategy)]
            metrics = [index[(tag, method, '8', strategy)]['median_us'] for tag in FRAME_TAGS[:4]]
            report.append(f"| {method} | {'pipeline' if strategy == '1' else 'wait-each'} | {interval['n']} | "
                          + ' | '.join(map(str, metrics))
                          + f" | {interval['mean_us']} | {interval['fps_from_interval']} |")
    report += ['', 'The target calculations do not establish optical scanout or processor utilization. The table candidates coexist during the A/B run; deployment should allocate only the selected table and compare its own heap headroom. SPI transfer and compute spans overlap.', '']
    (args.output / 'report.md').write_text('\n'.join(report))
    print('Pooled', len(captures), 'fresh LUT captures into', args.output)


if __name__ == '__main__':
    main()
