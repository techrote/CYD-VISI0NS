"""Summarise a physical BENCHHQ / BENCHHQ30 / BENCHHQ16 / BENCHHQ32 capture of the HQ effect packs.

Reads a tools/capture.py directory (receipt.json + serial-rx.bin), validates the
receipt checksum and board identity, and writes summary.json, scenes.csv and
README.md with per-scene p50/p95 render and interval times, the p95 target
verdict and the transport configuration that was active. Never opens a port.

    python tools/retro_hq_report.py <capture-dir> --output <report-dir>
"""
import argparse
import csv
import hashlib
import json
import statistics
from pathlib import Path

HQ30_FIRST, HQ16_FIRST, HQ32_FIRST, COUNT = 140, 164, 188, 24


def fields(line):
    return dict(cell.split('=', 1) for cell in line.split(',')[1:] if '=' in cell)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    receipt = json.loads((args.capture / 'receipt.json').read_text(encoding='utf-8'))
    raw = (args.capture / 'serial-rx.bin').read_bytes()
    if receipt.get('status') != 'complete':
        raise SystemExit('capture is incomplete')
    if hashlib.sha256(raw).hexdigest() != receipt.get('serial_rx_sha256'):
        raise SystemExit('serial evidence checksum mismatch')
    identity = receipt.get('identity', '')
    if not all(v in identity for v in ('model=ESP32-D0WD-V3', 'cpu_mhz=240', 'flash_bytes=4194304')):
        raise SystemExit('capture identity is not the expected classic ESP32 CYD')

    lines = raw.decode('utf-8', errors='replace').splitlines()
    begins = [fields(line) for line in lines if line.startswith('BEGIN,BENCH')]
    setups = {(b.get('rows'), b.get('transfer', 'legacy'), b.get('pipe', '0')) for b in begins}
    if len(setups) != 1:
        raise SystemExit(f'benchmark groups used different transport settings: {setups}')
    rows, transfer, pipe = next(iter(setups))
    heaps = [fields(line) for line in lines if line.startswith('BENCH_HEAP,')]
    if not heaps or any(h.get('integrity') != '1' for h in heaps):
        raise SystemExit('missing benchmark heap integrity pass')

    results = []
    for line in lines:
        if not line.startswith('BENCH_RESULT,'):
            continue
        item = fields(line)
        scene = int(item['id'])
        if not HQ30_FIRST <= scene < HQ32_FIRST + COUNT:
            continue
        for key in ('target', 'render_p50_us', 'render_p95_us', 'interval_p50_us', 'interval_p95_us',
                    'fps_p50_x100', 'fps_p95_x100'):
            item[key] = int(item[key])
        item['id'] = scene
        expected = 30 if scene < HQ16_FIRST else (16 if scene < HQ32_FIRST else 32)
        if item['target'] != expected:
            raise SystemExit(f'target mismatch for scene {scene}')
        item['target_pass_p95'] = item['interval_p95_us'] * item['target'] <= 1_000_000
        if item['target_pass_p95'] != bool(int(line.rsplit('=', 1)[1])):
            raise SystemExit(f'inconsistent target status for scene {scene}')
        results.append(item)
    ids = [item['id'] for item in results]
    if len(ids) != len(set(ids)) or not ids:
        raise SystemExit('missing or duplicate HQ benchmark rows')
    results.sort(key=lambda item: item['id'])

    groups = {}
    for target, first in ((30, HQ30_FIRST), (16, HQ16_FIRST), (32, HQ32_FIRST)):
        group = [item for item in results if item['target'] == target]
        if not group:
            continue
        if len(group) != COUNT:
            raise SystemExit(f'incomplete {target} fps group: {len(group)} rows')
        groups[str(target)] = {
            'scenes': len(group),
            'p95_target_passes': sum(item['target_pass_p95'] for item in group),
            'median_p50_fps_x100': int(statistics.median(item['fps_p50_x100'] for item in group)),
            'slowest_p95_interval_us': max(item['interval_p95_us'] for item in group),
            'misses': [item['id'] for item in group if not item['target_pass_p95']],
        }
    summary = {
        'classification': 'Physical frame-service measurement of the HQ effect packs; interval includes a task yield, not optical scanout',
        'firmware_sha256': receipt.get('firmware_sha256'),
        'provenance': receipt.get('provenance'),
        'identity': identity,
        'serial_rx_sha256': hashlib.sha256(raw).hexdigest(),
        'transport': {'rows': int(rows), 'transfer': transfer, 'pipe': int(pipe)},
        'heap': heaps,
        'groups': groups,
        'scenes': results,
    }
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / 'summary.json').write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    columns = ['id', 'name', 'target', 'render_p50_us', 'render_p95_us', 'interval_p50_us',
               'interval_p95_us', 'fps_p50_x100', 'fps_p95_x100', 'target_pass_p95']
    with (args.output / 'scenes.csv').open('w', newline='', encoding='utf-8') as stream:
        writer = csv.DictWriter(stream, fieldnames=columns)
        writer.writeheader()
        writer.writerows({k: item.get(k) for k in columns} for item in results)
    out = ['# HQ effect packs: physical benchmark', '',
           f'Transport `{transfer}`, rows {rows}, pipe {pipe}. Firmware `{summary["firmware_sha256"]}`.', '',
           '| Target | p95 passes | Median p50 rate | Slowest p95 interval |', '| ---: | ---: | ---: | ---: |']
    for target, g in groups.items():
        out.append(f'| {target} fps | {g["p95_target_passes"]}/{g["scenes"]} | {g["median_p50_fps_x100"] / 100:.2f} fps | '
                   f'{g["slowest_p95_interval_us"]:,} µs |')
    out += ['', '| ID | Scene | Target | Render p50/p95 (µs) | Interval p50/p95 (µs) | p95 target |',
            '| ---: | --- | ---: | ---: | ---: | :---: |']
    for item in results:
        out.append(f'| {item["id"]} | {item["name"]} | {item["target"]} | {item["render_p50_us"]:,}/{item["render_p95_us"]:,} | '
                   f'{item["interval_p50_us"]:,}/{item["interval_p95_us"]:,} | {"PASS" if item["target_pass_p95"] else "MISS"} |')
    (args.output / 'README.md').write_text('\n'.join(out) + '\n', encoding='utf-8')
    print(args.output / 'README.md')


if __name__ == '__main__':
    main()
