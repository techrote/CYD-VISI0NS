"""Validate and summarize one physical 140-scene retro-catalog capture."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import statistics


GROUPS = {
    24: (0, 16),
    30: (16, 16),
    18: (32, 36),
    26: (68, 36),
    32: (104, 36),
}


def fields(line):
    return dict(cell.split('=', 1) for cell in line.split(',')[1:] if '=' in cell)


def expected_target(scene):
    if scene < 16:
        return 24
    if scene < 32:
        return 30
    if scene < 68:
        return 18
    if scene < 104:
        return 26
    return 32


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path, help='completed tools/capture.py directory')
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--target', type=int, choices=GROUPS,
                        help='report one BENCH target group instead of BENCH140')
    args = parser.parse_args()
    target_groups = ({args.target: GROUPS[args.target]} if args.target is not None else GROUPS)
    receipt = json.loads((args.capture / 'receipt.json').read_text(encoding='utf-8'))
    raw = (args.capture / 'serial-rx.bin').read_bytes()
    if receipt.get('status') != 'complete' or receipt.get('commands') != receipt.get('completed'):
        raise SystemExit('capture is incomplete')
    raw_sha = hashlib.sha256(raw).hexdigest()
    if raw_sha != receipt.get('serial_rx_sha256'):
        raise SystemExit('serial evidence checksum mismatch')
    identity = receipt.get('identity', '')
    if not all(value in identity for value in
               ('model=ESP32-D0WD-V3', 'cpu_mhz=240', 'flash_bytes=4194304', 'opt=O3')):
        raise SystemExit('capture identity is not the expected O3 classic ESP32 CYD')

    lines = raw.decode('utf-8', errors='replace').splitlines()
    begin_records = {}
    end_counts = {}
    for line in lines:
        cells = line.split(',')
        if len(cells) >= 2 and cells[0] == 'BEGIN' and cells[1].startswith('BENCH'):
            group = cells[1][5:]
            if group not in {str(value) for value in GROUPS} or group in begin_records:
                raise SystemExit(f'unexpected/duplicate benchmark group: {group}')
            begin_records[group] = fields(line)
        if len(cells) == 2 and cells[0] == 'END' and cells[1].startswith('BENCH'):
            group = cells[1][5:]
            if group in {str(value) for value in target_groups}:
                end_counts[group] = end_counts.get(group, 0) + 1
    expected_groups = {str(value) for value in target_groups}
    if begin_records.keys() != expected_groups or end_counts.keys() != expected_groups:
        raise SystemExit('capture benchmark groups differ from requested coverage')
    if any(count not in (1, 2) for count in end_counts.values()):
        raise SystemExit('benchmark end marker count must be one or two')
    for target, (first, count) in target_groups.items():
        f = begin_records[str(target)]
        if (int(f.get('scenes', -1)) != count or int(f.get('rows', -1)) not in (4, 8, 16) or
                int(f.get('samples', -1)) != 40 or int(f.get('repetitions', -1)) != 3 or
                f.get('interval_timing') != 'task_yield' or
                int(f.get('target_p95_us', -1)) != 1000000 // target):
            raise SystemExit(f'benchmark setup differs from the qualified protocol for {target} fps')

    # Transport configuration (candidate 002+). Older captures have no fields
    # and used the legacy transport. All five groups must share one setup.
    setups = {(f['rows'], f.get('transfer', 'legacy'), f.get('pipe', '0'), f.get('frame_timing'))
              for f in begin_records.values()}
    if len(setups) != 1:
        raise SystemExit('benchmark groups used different transport settings')
    rows_used, transfer, pipe, frame_timing = next(iter(setups))

    integrity_lines = [fields(line) for line in lines if line.startswith('BENCH_HEAP,')]
    if len(integrity_lines) != len(target_groups) or any(item.get('integrity') != '1' for item in integrity_lines):
        raise SystemExit('missing benchmark heap integrity pass')
    selftests = [line for line in lines if line.startswith('SELFTEST_RESULT,')]
    if selftests and selftests != ['SELFTEST_RESULT,PASS,scenes=140,heap_ok=1']:
        raise SystemExit('physical catalog self-test failed or had unexpected coverage')

    results = []
    for line in lines:
        if not line.startswith('BENCH_RESULT,'):
            continue
        item = fields(line)
        required = ('target', 'id', 'name', 'render_p50_us', 'render_p95_us',
                    'interval_p50_us', 'interval_p95_us', 'fps_p50_x100',
                    'fps_p95_x100', 'target_pass_p95')
        if any(key not in item for key in required):
            raise SystemExit('malformed benchmark row')
        for key in required[:-1]:
            if key != 'name':
                item[key] = int(item[key])
        item['target_pass_p95'] = bool(int(item['target_pass_p95']))
        scene = item['id']
        if item['target'] != expected_target(scene):
            raise SystemExit(f'target mismatch for scene {scene}')
        item['computed_target_pass_p95'] = item['interval_p95_us'] * item['target'] <= 1000000
        if item['target_pass_p95'] != item['computed_target_pass_p95']:
            raise SystemExit(f'inconsistent target status for scene {scene}')
        results.append(item)

    expected_count = sum(count for _, count in target_groups.values())
    if len(results) != expected_count or len({item['id'] for item in results}) != expected_count:
        raise SystemExit(f'expected {expected_count} unique result rows, found {len(results)}')
    results.sort(key=lambda item: item['id'])
    expected_ids = sorted(scene for first, count in target_groups.values()
                          for scene in range(first, first + count))
    if [item['id'] for item in results] != expected_ids:
        raise SystemExit('scene ids do not exactly cover the requested target groups')
    for target, (first, count) in target_groups.items():
        found = [item for item in results if item['target'] == target]
        if len(found) != count or any(item['id'] not in range(first, first + count) for item in found):
            raise SystemExit(f'incomplete or misassigned {target} fps scene group')

    summary = {
        'classification': 'Physical COM28 frame-service measurement; includes task yield, not optical panel scanout.',
        'firmware_sha256': receipt.get('firmware_sha256'),
        'source_digest': fields(receipt.get('provenance', 'PROVENANCE,')).get('source_digest'),
        'serial_rx_sha256': raw_sha,
        'identity': identity,
        'provenance': receipt.get('provenance'),
        'capture': args.capture.as_posix(),
        'scene_count': len(results),
        'transport': {'rows': int(rows_used), 'transfer': transfer, 'pipe': int(pipe),
                      'frame_timing': frame_timing},
        'groups': {},
        'scenes': results,
    }
    for target, (first, count) in target_groups.items():
        group = [item for item in results if item['target'] == target]
        passes = sum(item['target_pass_p95'] for item in group)
        summary['groups'][str(target)] = {
            'scenes': len(group),
            'p95_target_passes': passes,
            'target_pass': passes == count,
            'median_p50_fps_x100': int(statistics.median(item['fps_p50_x100'] for item in group)),
            'minimum_rate_at_p95_interval_fps_x100': min(item['fps_p95_x100'] for item in group),
            'max_p95_interval_us': max(item['interval_p95_us'] for item in group),
            'misses': [item['id'] for item in group if not item['target_pass_p95']],
        }

    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / 'summary.json').write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    columns = ['id', 'name', 'target', 'render_p50_us', 'render_p95_us',
               'interval_p50_us', 'interval_p95_us', 'fps_p50_x100',
               'fps_p95_x100', 'target_pass_p95']
    with (args.output / 'scenes.csv').open('w', newline='', encoding='utf-8') as stream:
        writer = csv.DictWriter(stream, fieldnames=columns)
        writer.writeheader()
        writer.writerows({key: item.get(key) for key in columns} for item in results)

    out = [
        '# Retro catalog physical benchmark', '',
        f'Native 320×240 RGB565, row-{rows_used} ping-pong DMA, transfer `{transfer}`, pipe {pipe}; three repetitions of 40 timed frames per scene.',
        ("With pipe 1, the next frame's first tile renders while the previous frame's final DMA drains; "
         '"render" then excludes that final drain, and the interval is the authoritative frame-service time.'
         if pipe == '1' else 'Render time includes the final DMA drain.'),
        'Frame interval includes a cooperative task yield, not a forced 1 ms sleep. It measures completed-frame service, not optical scanout.',
        '', f'Firmware SHA-256: `{summary["firmware_sha256"]}`  ',
        f'Source digest: `{summary["source_digest"]}`  ',
        f'Serial evidence SHA-256: `{raw_sha}`', '',
        '| Target cohort | p95 passes | Median p50 service rate | Lowest rate at p95 interval | Slowest p95 interval |',
        '| ---: | ---: | ---: | ---: | ---: |',
    ]
    for target, (first, count) in target_groups.items():
        group = summary['groups'][str(target)]
        out.append(f'| {target} fps | {group["p95_target_passes"]}/{count} | '
                   f'{group["median_p50_fps_x100"] / 100:.2f} fps | '
                   f'{group["minimum_rate_at_p95_interval_fps_x100"] / 100:.2f} fps | '
                   f'{group["max_p95_interval_us"]:,} µs |')
    out += ['', '| ID | Scene | Target | Render p50/p95 (µs) | Interval p50/p95 (µs) | p95 target |',
            '| ---: | --- | ---: | ---: | ---: | :---: |']
    for item in results:
        out.append(f'| {item["id"]} | {item["name"]} | {item["target"]} | '
                   f'{item["render_p50_us"]:,}/{item["render_p95_us"]:,} | '
                   f'{item["interval_p50_us"]:,}/{item["interval_p95_us"]:,} | '
                   f'{"PASS" if item["target_pass_p95"] else "MISS"} |')
    out += ['', 'Raw serial samples are in `serial-rx.bin` in the capture directory; `scenes.csv` and `summary.json` provide the per-scene and aggregate results.']
    (args.output / 'README.md').write_text('\n'.join(out) + '\n', encoding='utf-8')
    print(args.output / 'README.md')


if __name__ == '__main__':
    main()
