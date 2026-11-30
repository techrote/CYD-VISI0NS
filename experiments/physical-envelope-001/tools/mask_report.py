"""Pool complete matching fresh-boot mask captures; never opens a serial port."""
import argparse
from collections import defaultdict
import csv
import hashlib
import json
import math
from pathlib import Path
from capture import (MASK_COMMANDS, MASK_RAW_TAGS, MASK_LAYERS, MASK_METHODS,
                     mask_blocks, mask_memory, raw_record, validate_mask_records, _fields)

BENCHMARKS = {'MASKKERNELS', 'MASKFRAMES'}


def validate_order(commands):
    names = [command.split()[0].upper() for command in commands]
    if names.count('REBOOT') != 1 or any(names.count(n) != 1 for n in BENCHMARKS):
        raise RuntimeError('Need one REBOOT and each mask benchmark')
    reboot = names.index('REBOOT')
    first, last = min(names.index(n) for n in BENCHMARKS), max(names.index(n) for n in BENCHMARKS)
    if any(i <= reboot for i, n in enumerate(names) if n in MASK_COMMANDS):
        raise RuntimeError('REBOOT must precede every mask command')
    if 'MASKCHECK' not in names[reboot+1:first]:
        raise RuntimeError('Need MASKCHECK between REBOOT and measurements')
    if any(n in {'STRESS', 'COMPSTRESS', 'MASKSTRESS'} for n in names[:last]):
        raise RuntimeError('Do not pool benchmarks after stress')
    if any(n in {'MODE', 'ROWS', 'REBOOT'} for n in names[first+1:last]):
        raise RuntimeError('Configuration changed between benchmarks')
    return names


def load_capture(path):
    receipt = json.loads((path / 'receipt.json').read_text())
    if receipt['status'] != 'complete' or receipt['commands'] != receipt['completed']:
        raise RuntimeError(f'{path}: incomplete capture')
    validate_order(receipt['commands'])
    raw = (path / 'serial-rx.bin').read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    if digest != receipt['serial_rx_sha256']:
        raise RuntimeError(f'{path}: raw SHA256 mismatch')
    lines = raw.decode('utf-8').splitlines()
    contexts = [line for line in lines if line.startswith('MASK_CONTEXT,')]
    kernel_contexts = [line for line in lines if line.startswith('MASK_KERNEL_CONTEXT,')]
    if len(contexts) != 1 or len(kernel_contexts) != 1:
        raise RuntimeError('Need one mask frame and kernel context')
    fields = _fields(contexts[0])
    expected = {'width': '320', 'height': '240', 'bytes': '153600', 'mask_frame_bytes': '9600',
                'layer_counts': '1:2:4:8', 'methods': 'reference_wire:fast_wire', 'fill': 'included',
                'samples': '40', 'repetitions': '3', 'warmups': '3',
                'worker_policy': 'split-fastwire' if fields.get('mode') == '3' else 'parked'}
    if (any(fields.get(k) != v for k, v in expected.items()) or fields.get('rows') not in {'4', '8', '16'}
            or fields.get('mode') not in set('012345') or fields.get('foreground_core') not in {'0', '1'}
            or fields.get('worker_stack_bytes') != ('3072' if fields.get('mode') in {'3', '5'} else '0')):
        raise RuntimeError('Unexpected/incomplete mask frame configuration')
    expected_kernel = ('MASK_KERNEL_CONTEXT,tile_x=0,tile_y=112,sizes=8:16,mask_frame_bytes=9600,'
                       'generation=full_planes,apply=precomputed_base_and_planes,samples=256,repetitions=3,warmups=3')
    if kernel_contexts != [expected_kernel]:
        raise RuntimeError('Unexpected mask kernel configuration')
    blocks = mask_blocks(lines)
    commands = [command for command in receipt['commands'] if command.split()[0].upper() in MASK_COMMANDS]
    if [n for n, _ in blocks] != [c.split()[0].upper() for c in commands]:
        raise RuntimeError('Raw mask blocks disagree with receipt')
    for command, (_, records) in zip(commands, blocks):
        validate_mask_records(command, records)
    groups, hashes = defaultdict(list), {}
    for line in lines:
        parsed = raw_record(line)
        if parsed is not None and parsed[0] in MASK_RAW_TAGS:
            tag, key, values = parsed
            groups[(tag, *key[:3])].extend(values)
        if line.startswith(('MASK_KERNEL_HASH,', 'MASK_GEN_HASH,', 'MASK_FRAME_HASH,')):
            cells = line.split(',')
            hashes[tuple(cells[:-1])] = cells[-1].lower()
    memory = mask_memory(next(records for name, records in blocks if name == 'MASKFRAMES'), MASK_LAYERS)
    signature = (receipt['firmware_sha256'], receipt['provenance'], receipt['identity'], contexts[0], kernel_contexts[0])
    return signature, digest, receipt, groups, hashes, memory


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', action='append', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    groups, members, seen, signature, reference_hashes = defaultdict(list), [], set(), None, None
    for path in args.capture:
        config, digest, receipt, values, hashes, memory = load_capture(path)
        if digest in seen:
            raise RuntimeError('Duplicate capture')
        if signature is not None and config != signature:
            raise RuntimeError('Cannot pool different firmware/source/identity/configuration')
        if reference_hashes is not None and hashes != reference_hashes:
            raise RuntimeError('Deterministic mask output changed between cohorts')
        signature, reference_hashes = config, hashes
        seen.add(digest)
        for key, samples in values.items():
            groups[key].extend(samples)
        members.append({'capture': path.as_posix(), 'serial_rx_sha256': digest, 'receipt': receipt, 'mask_allocations': memory})
    rows = []
    for key, values in sorted(groups.items()):
        values.sort()
        n, mean = len(values), sum(values)/len(values)
        rank = lambda q: values[math.ceil(n*q)-1]
        if key[0] == 'MFI' and mean <= 0:
            raise RuntimeError('Zero completion interval')
        rows.append({'tag': key[0], 'method': key[1], 'layers': key[2], 'size_or_strategy': key[3],
                     'n': n, 'min_us': values[0], 'median_us': rank(.5), 'p95_us': rank(.95),
                     'p99_us': rank(.99) if n >= 100 else '', 'max_us': values[-1], 'mean_us': round(mean, 3),
                     'fps': round(1e6/mean, 3) if key[0] == 'MFI' else ''})
    args.output.mkdir(parents=True, exist_ok=True)
    with (args.output/'summary.csv').open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0])); writer.writeheader(); writer.writerows(rows)
    (args.output/'captures.json').write_text(json.dumps(members, indent=2)+'\n')
    index = {(r['tag'], r['method'], r['layers'], r['size_or_strategy']): r for r in rows}
    text = ['# Physical 1bpp modifier report', '',
            'Only complete matching fresh-boot captures with verified raw SHA256, exact unique grids, paired output hashes and full mask check are pooled. captures.json records image/source/identity/configuration and allocation evidence.', '',
            'Each full 320x240 LSB-first mask plane is 9600 bytes. Active counts 1/2/4/8 reserve 9600/19200/38400/76800 bytes in addition to the fixed 20480-byte two-tile reservation. Allocation/release is outside finite kernel/frame timers; no full RGB framebuffer is used.', '',
            'MKR: precomputed plasma base plus immutable precomputed planes, rows8/16, scalar versus fast apply, 256 samples x 3 repetitions. MGR: generation of all full planes, 256 samples x 3 repetitions. MFR/MFC/MFU/MFW/MFI: complete frame/compute including full plane fill/fill subset/submission+wait/completion interval including yield, 40 samples x 3 repetitions. MFU is included in MFC and MFR; these spans are not additive CPU occupancy. Completion intervals are not optical scanout.', '',
            'Full-frame MASKCHECK compares native scalar, fast and actual wire/worker paths at five phases. Timed frame hashes cover only the final tile after DMA drain and native byte-order normalization. All methods and schedules must match. Ordered active mask bits apply invert, channel-floor halfshade, half tint, green XOR, repeating for additional layers.', '',
            '| Layers | Method | Strategy | n | Frame median us | Compute median us | Fill median us | Submit+wait median us | Mean interval us | FPS |',
            '| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |']
    for row in rows:
        if row['tag'] != 'MFI': continue
        key=(row['method'],row['layers'],row['size_or_strategy'])
        metrics=[index[(tag,*key)]['median_us'] for tag in ('MFR','MFC','MFU','MFW')]
        text.append(f"| {key[1]} | {key[0]} | {'pipeline' if key[2]=='1' else 'wait-each'} | {row['n']} | " + ' | '.join(map(str,metrics)) + f" | {row['mean_us']} | {row['fps']} |")
    text += ['', '## Apply kernels', '', '| Layers | Rows | n/path | Reference median us | Fast median us | Reference/fast |', '| ---: | ---: | ---: | ---: | ---: | ---: |']
    for layers in MASK_LAYERS:
        for size in ('0','1'):
            ref, fast = (index[('MKR',method,layers,size)] for method in MASK_METHODS)
            ratio=round(ref['median_us']/fast['median_us'],3) if fast['median_us'] else 'undefined'
            text.append(f"| {layers} | {8 if size=='0' else 16} | {ref['n']} | {ref['median_us']} | {fast['median_us']} | {ratio} |")
    text += ['', '## Plane generation', '', '| Layers | Payload bytes | n | Median us | p95 us |', '| ---: | ---: | ---: | ---: | ---: |']
    for layers in MASK_LAYERS:
        row=index[('MGR','mask-fill',layers,'0')]
        text.append(f"| {layers} | {int(layers)*9600} | {row['n']} | {row['median_us']} | {row['p95_us']} |")
    text += ['', '## Measured allocation views', '', '| Capture | Layers | Payload bytes | Free internal 8bit bytes | Largest internal 8bit block |', '| --- | ---: | ---: | ---: | ---: |']
    for member in members:
        for allocation in member['mask_allocations']:
            text.append(f"| {Path(member['capture']).name} | {allocation['layers']} | {allocation['payload_bytes']} | {allocation['free']} | {allocation['largest']} |")
    (args.output/'report.md').write_text('\n'.join(text)+'\n', encoding='utf-8')
    print(f'Wrote {len(rows)} scopes from {len(members)} mask captures to {args.output}')


if __name__ == '__main__':
    main()
