"""Pool only complete, matching, fresh-boot compositing captures."""
import argparse
from collections import defaultdict
import csv
import hashlib
import json
import math
from pathlib import Path
from capture import (BLEND_NAMES, COMPOSITE_COMMANDS, COMPOSITE_RAW_TAGS, SCENE_NAMES, composite_blocks,
                     raw_record, validate_composite_records)

BENCHMARKS = {'COMPBLEND', 'COMPKERNELS', 'COMPOSITE'}


def validate_order(commands):
    names = [command.split()[0].upper() for command in commands]
    if names.count('REBOOT') != 1 or any(names.count(n) != 1 for n in BENCHMARKS):
        raise RuntimeError('Need one REBOOT and one of each compositing benchmark')
    reboot = names.index('REBOOT')
    first, last = min(names.index(n) for n in BENCHMARKS), max(names.index(n) for n in BENCHMARKS)
    if any(i <= reboot for i, n in enumerate(names) if n in COMPOSITE_COMMANDS):
        raise RuntimeError('REBOOT must precede every compositing check/benchmark')
    if 'COMPCHECK' not in names[reboot + 1:first]:
        raise RuntimeError('Need COMPCHECK between REBOOT and measurements')
    if any(n in {'STRESS', 'COMPSTRESS', 'MASKSTRESS'} for n in names[:last]):
        raise RuntimeError('Do not pool benchmarks after a stress command')
    if any(n in {'MODE', 'ROWS', 'REBOOT'} for n in names[first + 1:last]):
        raise RuntimeError('Configuration changed between benchmarks')
    return names


def load_capture(path, *, include_hashes=False):
    """Validate one cohort; retain the four-item API unless hashes are requested."""
    receipt = json.loads((path / 'receipt.json').read_text())
    if receipt['status'] != 'complete' or receipt['commands'] != receipt['completed']:
        raise RuntimeError(f'{path}: incomplete capture')
    names = validate_order(receipt['commands'])
    raw = (path / 'serial-rx.bin').read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    if digest != receipt['serial_rx_sha256']:
        raise RuntimeError(f'{path}: raw SHA256 mismatch')
    lines = raw.decode('utf-8').splitlines()
    contexts = [line for line in lines if line.startswith('COMP_CONTEXT,')]
    if len(contexts) != 1:
        raise RuntimeError(f'{path}: need exactly one COMP_CONTEXT')
    cells = contexts[0].split(',')[1:]
    fields = dict(cell.split('=', 1) for cell in cells)
    expected = {'width': '320', 'height': '240', 'bytes': '153600', 'scenes': str(len(SCENE_NAMES)),
                'samples': '40', 'repetitions': '3', 'warmups': '3',
                'worker_policy': 'split-wire' if fields.get('mode') == '3' else 'parked',
                'variants': 'scalar_native:packed_native:packed_wire'}
    if (len(fields) != len(cells) or any(fields.get(k) != v for k, v in expected.items())
            or fields.get('rows') not in {'4', '8', '16'} or fields.get('mode') not in set('012345')
            or fields.get('foreground_core') not in {'0', '1'}
            or fields.get('worker_stack_bytes') != ('3072' if fields.get('mode') in {'3', '5'} else '0')):
        raise RuntimeError(f'{path}: unexpected/incomplete compositing configuration')
    blocks = composite_blocks(lines)
    commands = [command for command in receipt['commands'] if command.split()[0].upper() in COMPOSITE_COMMANDS]
    if [n for n, _ in blocks] != [command.split()[0].upper() for command in commands]:
        raise RuntimeError(f'{path}: raw command blocks disagree with receipt')
    for command, (_, records) in zip(commands, blocks):
        validate_composite_records(command, records)
    groups, hashes = defaultdict(list), {}
    for line in lines:
        parsed = raw_record(line)
        if parsed is not None and parsed[0] in COMPOSITE_RAW_TAGS:
            tag, key, values = parsed
            groups[(tag, *key[:3])].extend(values)
        if line.startswith(('COMP_BLEND_HASH,', 'COMP_KERNEL_HASH,', 'COMP_FRAME_HASH,')):
            cells = line.split(',')
            hashes[tuple(cells[:-1])] = cells[-1].lower()
    config = (receipt['firmware_sha256'], receipt['provenance'], receipt['identity'], contexts[0])
    result = (config, digest, receipt, groups)
    return (*result, hashes) if include_hashes else result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', action='append', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    groups, members, seen, signature, reference_hashes = defaultdict(list), [], set(), None, None
    for path in args.capture:
        config, digest, receipt, capture_groups, hashes = load_capture(path, include_hashes=True)
        if digest in seen:
            raise RuntimeError(f'{path}: duplicate capture')
        if signature is not None and signature != config:
            raise RuntimeError('Cannot pool different image/source/identity/configuration')
        if reference_hashes is not None and hashes != reference_hashes:
            raise RuntimeError('Deterministic compositing output changed between cohorts')
        signature, reference_hashes = config, hashes
        seen.add(digest)
        for key, values in capture_groups.items():
            groups[key].extend(values)
        members.append({'capture': path.as_posix(), 'serial_rx_sha256': digest, 'receipt': receipt})
    rows = []
    for key, values in sorted(groups.items()):
        values.sort()
        n, mean = len(values), sum(values) / len(values)
        rank = lambda q: values[math.ceil(n * q) - 1]
        if key[0] == 'CFI' and mean <= 0:
            raise RuntimeError('Invalid zero completion interval')
        rows.append({'tag': key[0], 'scene': key[1], 'size_or_variant': key[2], 'method_or_strategy': key[3],
                     'n': n, 'min_us': values[0], 'median_us': rank(.5), 'p95_us': rank(.95),
                     'p99_us': rank(.99) if n >= 100 else '', 'max_us': values[-1], 'mean_us': round(mean, 3),
                     'fps': round(1e6 / mean, 3) if key[0] == 'CFI' else ''})
    args.output.mkdir(parents=True, exist_ok=True)
    with (args.output / 'summary.csv').open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    (args.output / 'captures.json').write_text(json.dumps(members, indent=2) + '\n')
    text = ['# Physical compositing report', '',
            'Only complete, raw-hash-verified matching fresh-boot captures are pooled. Identity, source, firmware, configuration and membership are in captures.json. Exact raw/hash grids, all paired outputs and deterministic hash equality across cohorts are validated.', '',
            'CBR: precomputed blending, size0=8 rows,size1=16 rows; names distinguish constant, per-pixel mask, ARGB1555 alpha1, RGB222 coverage/control and full RGBA2222, each scalar/packed. CKR: x=0,y=112 procedural tile; size0=8 rows,size1=16 rows; method0=scalar,1=packed. Each case has 256 samples/repetition and 3 repetitions.', '',
            'CFR/CFC/CFW/CFI: frame call/foreground compute/submission+wait/completion interval including yield. Variants0=scalar-native,1=packed-native,2=packed-wire; strategy0=wait-each,1=pipeline; 40 samples/repetition,3 repetitions. Frame hashes cover only the final tile after DMA drain and byte-order normalization. COMPCHECK covers full logical frames at five phases. Spans are not CPU occupancy or optical scanout. Nearest-rank p99 requires n>=100.', '',
            '| Scene | Variant | Strategy | n | Frame median,us | Compute median,us | Mean completion interval,us | FPS |',
            '| --- | --- | --- | ---: | ---: | ---: | ---: | ---: |']
    index = {tuple(r[k] for k in ('tag', 'scene', 'size_or_variant', 'method_or_strategy')): r for r in rows}
    for row in rows:
        if row['tag'] != 'CFI':
            continue
        key = (row['scene'], row['size_or_variant'], row['method_or_strategy'])
        frame, compute = index[('CFR', *key)], index[('CFC', *key)]
        text.append(f"| {key[0]} | {key[1]} | {key[2]} | {row['n']} | {frame['median_us']} | {compute['median_us']} | {row['mean_us']} | {row['fps']} |")
    text.extend(['', '## Precomputed blending', '',
                 '| Operation | Rows | n per path | Scalar median,us | Packed median,us | Scalar/packed |',
                 '| --- | ---: | ---: | ---: | ---: | ---: |'])
    for scalar, packed in zip(BLEND_NAMES[::2], BLEND_NAMES[1::2]):
        for size in ('0', '1'):
            reference, fast = index[('CBR', scalar, size, '0')], index[('CBR', packed, size, '0')]
            ratio = round(reference['median_us'] / fast['median_us'], 3) if fast['median_us'] else 'undefined'
            text.append(f"| {scalar.removesuffix('-scalar')} | {8 if size == '0' else 16} | {reference['n']} | {reference['median_us']} | {fast['median_us']} | {ratio} |")
    text.extend(['', '## Procedural compositor tiles', '',
                 '| Scene | Rows | n per path | Scalar median,us | Packed median,us |',
                 '| --- | ---: | ---: | ---: | ---: |'])
    for scene in SCENE_NAMES:
        for size in ('0', '1'):
            reference, fast = index[('CKR', scene, size, '0')], index[('CKR', scene, size, '1')]
            text.append(f"| {scene} | {8 if size == '0' else 16} | {reference['n']} | {reference['median_us']} | {fast['median_us']} |")
    (args.output / 'report.md').write_text('\n'.join(text) + '\n', encoding='utf-8')
    print(f'Wrote {len(rows)} scopes from {len(members)} captures to {args.output}')


if __name__ == '__main__':
    main()
