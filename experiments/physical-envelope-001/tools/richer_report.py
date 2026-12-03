"""Revalidate richer-effects serial evidence and regenerate physical reports offline."""
import argparse
from collections import defaultdict
import csv
import hashlib
import json
from pathlib import Path
import re

from richer_campaign import MAC, fields, unique_record, validate_smooth
from compare_lcd_snapshots import parse_blocks

ROOT = Path(__file__).resolve().parents[1]


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read_json(path):
    return json.loads(path.read_text(encoding='utf-8'))


def rows(path):
    with path.open(newline='', encoding='utf-8') as stream:
        return list(csv.DictReader(stream))


def cell(value):
    text = str(value)
    return text.lower() if text.lower() in ('true', 'false') else text


def equivalent(actual, expected, label):
    require(set(actual) == set(expected), f'{label}: columns differ')
    for key in expected:
        require(cell(actual[key]) == cell(expected[key]), f'{label}: {key} differs')


def verify_snapshots(directory, receipt, rx):
    verified = []
    items = receipt.get('snapshots', [])
    require(sum(line.startswith('BEGIN,SNAP,') for line in rx) == len(items),
            'raw SNAP transaction count differs from receipt')
    blocks = parse_blocks(rx) if items else []
    require(len(blocks) == len(items), 'SNAP block count differs from snapshot receipt')
    for item, (context, packed, fnv) in zip(items, blocks):
        base = directory / 'snapshots'
        raw = base / item['rgb565le']
        png = base / item['png']
        require(raw.parent == base and png.parent == base, 'snapshot path escapes capture')
        require(raw.stat().st_size == 320 * 240 * 2, 'snapshot coverage differs from native resolution')
        require(sha(raw) == item['rgb565le_sha256'] and sha(png) == item['png_sha256'],
                'snapshot file hash mismatch')
        require(raw.read_bytes() == packed and context == item['context'] and
                f'{fnv:08x}' == item['fnv32'], 'snapshot disagrees with raw serial GRAM capture')
        require(item['firmware_sha256'] == receipt['firmware_sha256'], 'snapshot firmware hash mismatch')
        verified.append({'raw': raw.name, 'rgb565le_sha256': item['rgb565le_sha256'],
                         'png': png.name, 'png_sha256': item['png_sha256']})
    return verified


def verify_capture(directory):
    receipt = read_json(directory / 'receipt.json')
    require(receipt.get('status') == 'complete', 'receipt is incomplete')
    require(receipt.get('port') == 'COM28', 'unexpected serial port')
    raw_path = directory / 'serial-rx.bin'
    raw = raw_path.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == receipt['serial_rx_sha256'], 'raw serial SHA-256 mismatch')
    require(len(raw) == receipt['serial_rx_bytes'], 'raw serial length mismatch')
    events = [json.loads(line) for line in (directory / 'events.jsonl').read_text(encoding='utf-8').splitlines()]
    rx = [event['rx'] for event in events if 'rx' in event]
    require(rx == [line.strip() for line in raw.decode('utf-8', errors='replace').splitlines()],
            'event RX stream differs from raw serial evidence')
    require(not any(line.startswith('ERROR') or 'Guru Meditation' in line for line in rx),
            'device error in completed capture')
    mission = fields(receipt['richer_id'], 'RICHER_ID')
    require(mission.get('mac') == MAC and mission.get('mission') == 'RICHER-EFFECTS-001',
            'mission identity mismatch')
    identity = fields(receipt['identity'], 'IDENTITY')
    require(identity.get('model') == 'ESP32-D0WD-V3' and identity.get('cpu_mhz') == '240' and
            identity.get('write_hz') == '40000000', 'unexpected operating point')
    require(fields(receipt['provenance'], 'PROVENANCE').get('sketch_md5') == receipt['firmware_md5'],
            'firmware runtime MD5 mismatch')
    require(all(rx.count(receipt[key]) >= 2 for key in ('identity', 'provenance', 'richer_id')),
            'receipt identities are not present in both raw read-only identity queries')
    image = Path(receipt['firmware_path'])
    require(image.is_file() and sha(image) == receipt['firmware_sha256'], 'retained firmware image missing or changed')
    require(hashlib.md5(image.read_bytes()).hexdigest() == receipt['firmware_md5'],
            'retained image MD5 disagrees with runtime guard')
    plan = receipt['plan']
    expected_order = [(scene, kernel, repeat) for scene in plan['scenes']
                      for kernel in (plan['kernels'] if scene == 'pfx' else [plan['kernels'][-1]])
                      for repeat in range(plan['repeats'])]
    csv_results = rows(directory / 'results.csv')
    csv_samples = rows(directory / 'samples.csv')
    require(len(expected_order) == len(csv_results) == len(receipt['results']) == receipt['completed_measurements'],
            'completed measurement counts disagree with plan')
    transactions, pending = [], None
    for event in events:
        if 'tx' in event:
            if pending is not None:
                raise ValueError('new command precedes SMOOTH completion')
            match = re.fullmatch(r'(SMOOTH|KERNBENCH) (pfx|\d+) (\d+) (\d+)', event['tx'])
            if match:
                pending = {'command': match.groups(), 'lines': []}
        elif pending is not None and 'rx' in event:
            pending['lines'].append(event['rx'])
            if event['rx'] == 'END,SMOOTH':
                transactions.append(pending)
                pending = None
    require(pending is None and len(transactions) == len(expected_order), 'missing or truncated measurement transaction')
    verified, sample_offset = [], 0
    for index, (transaction, (scene, kernel, repeat)) in enumerate(zip(transactions, expected_order)):
        command, token, frames, tick = transaction['command']
        require(token == str(scene) and int(frames) == plan['frames'] and int(tick) == plan['tick'],
                'measurement command disagrees with plan')
        kind = 'kernel' if command == 'KERNBENCH' else 'service'
        require(kind == plan['kind'], 'measurement kind disagrees with plan')
        summary, samples, begin = validate_smooth(transaction['lines'], int(frames), int(tick), kind,
                                                0xffffffff if scene == 'pfx' else scene)
        require(int(begin['kernel']) == kernel, 'runtime kernel disagrees with plan')
        require({name: begin[name] for name in ('transfer', 'rows', 'pipe')} ==
                {name: str(receipt['transport'][name]) for name in ('transfer', 'rows', 'pipe')},
                'runtime transfer disagrees with receipt')
        runtime = unique_record(transaction['lines'], 'RICH_STATUS')
        require(all(runtime.get(name) == str(value) for name, value in plan['settings'].items()),
                'runtime richer parameters disagree with plan')
        if plan.get('lut') is not None:
            require(runtime.get('polar_sram') == str(plan['lut']), 'runtime polar storage disagrees with plan')
        if scene == 'pfx':
            tuples = [line for line in transaction['lines'] if line.startswith('phase=')]
            require(len(tuples) == 1, 'PFX runtime tuple absent')
            pfx = dict(item.split('=', 1) for item in tuples[0].split(','))
            require(all(pfx.get(name) == str(value) for name, value in plan['pfx'].items()),
                    'PFX runtime tuple disagrees with plan')
        record = {'scene_id': scene, 'kernel': kernel, 'repeat': repeat, **summary}
        equivalent(csv_results[index], record, f'result CSV row {index}')
        equivalent(receipt['results'][index], record, f'receipt result {index}')
        for sample in samples:
            sample_record = {'scene_id': scene, 'kernel': kernel, 'repeat': repeat, **sample}
            require(sample_offset < len(csv_samples), 'truncated sample CSV')
            equivalent(csv_samples[sample_offset], sample_record, f'sample CSV row {sample_offset}')
            sample_offset += 1
        config = {'firmware_sha256': receipt['firmware_sha256'], 'profile': receipt['profile'],
                  'identity': receipt['identity'], 'transport': receipt['transport'],
                  'parameters': plan['pfx'] if scene == 'pfx' else plan['settings'],
                  'runtime_renderer_controls': {key: value for key, value in runtime.items()
                      if key not in ('active', 'gallery', 'scene', 'tick', 'kernel', 'transfer', 'rows', 'pipe')},
                  'kind': kind, 'kernel': kernel, 'frames_per_run': int(frames),
                  'first_tick': int(tick), 'target_fps': summary['target_fps']}
        record.update(configuration=config, capture=directory.name)
        verified.append(record)
    require(sample_offset == len(csv_samples), 'unexpected extra sample CSV rows')
    recorded_summary = read_json(directory / 'summary.json')
    require(recorded_summary.get('status') == 'complete' and
            recorded_summary.get('firmware_sha256') == receipt['firmware_sha256'] and
            recorded_summary.get('serial_rx_sha256') == receipt['serial_rx_sha256'] and
            recorded_summary.get('raw_sample_count') == sample_offset and
            recorded_summary.get('results') == receipt['results'], 'summary JSON differs from verified evidence')
    return {'capture': directory.name, 'status': 'VERIFIED', 'measurements': len(verified),
            'raw_samples': sample_offset, 'firmware_sha256': receipt['firmware_sha256'],
            'serial_rx_sha256': receipt['serial_rx_sha256'], 'events_sha256': sha(directory / 'events.jsonl'),
            'results_csv_sha256': sha(directory / 'results.csv'), 'samples_csv_sha256': sha(directory / 'samples.csv'),
            'snapshots': verify_snapshots(directory, receipt, rx), 'runs': verified}


def group_name(scene):
    if scene == 'pfx':
        return 'PFX'
    return ('New fields' if scene < 18 else 'New surfaces' if scene < 36 else
            'Claude HQ30' if scene < 60 else 'Claude HQ16' if scene < 84 else
            'Claude HQ32' if scene < 108 else 'Claude HQ30 derivative' if scene < 110 else
            'Claude HQ16 derivative' if scene < 112 else 'Claude HQ32 derivative')


def aggregate(verified):
    buckets = defaultdict(list)
    for capture in verified:
        for run in capture.get('runs', []):
            key = (json.dumps(run['configuration'], sort_keys=True), str(run['scene_id']))
            buckets[key].append(run)
    output = []
    for (config_text, scene_id), runs in buckets.items():
        config = json.loads(config_text)
        identifier = hashlib.sha256(config_text.encode()).hexdigest()[:12]
        output.append({'configuration_id': identifier, 'configuration': config,
                       'scene_id': runs[0]['scene_id'], 'scene': runs[0]['scene'],
                       'group': group_name(runs[0]['scene_id']), 'runs': len(runs),
                       'samples': sum(run['frames'] for run in runs),
                       'captures': sorted(set(run['capture'] for run in runs)),
                       **{key: [min(int(run[key]) for run in runs), max(int(run[key]) for run in runs)]
                          for key in ('p50_us', 'p95_us', 'p99_us', 'render_p95_us')},
                       'max_us': max(run['max_us'] for run in runs),
                       'over30': sum(run['over30'] for run in runs),
                       'over24': sum(run['over24'] for run in runs),
                       'over_target': sum(run['over_target'] for run in runs),
                       'max_consecutive_over30': max(run['max_consecutive_over30'] for run in runs),
                       'target_p95_passes': sum(run['target_p95_pass'] for run in runs),
                       'target_p99_passes': sum(run['target_p99_pass'] for run in runs),
                       'frame_hashes': sorted(set(run['frame_hash'] for run in runs)),
                       'heap_before': sorted(set(int(run['heap_before']) for run in runs)),
                       'heap_after': sorted(set(int(run['heap_after']) for run in runs)),
                       'heap_largest': sorted(set(int(run['heap_largest']) for run in runs))})
    return sorted(output, key=lambda item: (item['configuration_id'], str(item['scene_id']).zfill(3)))


def duration_range(values):
    return f'{values[0]/1000:.3f}' if values[0] == values[1] else f'{values[0]/1000:.3f}–{values[1]/1000:.3f}'


def aggregate_groups(aggregates):
    groups = defaultdict(list)
    for item in aggregates:
        groups[(item['configuration_id'], item['group'])].append(item)
    result = []
    for (config_id, name), items in groups.items():
        result.append({'configuration_id': config_id, 'group': name,
                       'scenes': len(items), 'runs': sum(item['runs'] for item in items),
                       'samples': sum(item['samples'] for item in items),
                       'target_p95_passes': sum(item['target_p95_passes'] for item in items),
                       'target_p99_passes': sum(item['target_p99_passes'] for item in items),
                       'over_target': sum(item['over_target'] for item in items),
                       'max_us': max(item['max_us'] for item in items),
                       'per_run_p99_range_us': [min(item['p99_us'][0] for item in items),
                                                max(item['p99_us'][1] for item in items)]})
    return result


def markdown(report):
    complete = [item for item in report['captures'] if item['status'] == 'VERIFIED']
    lines = ['# Richer-effects physical results', '',
             'Measurements are native 320×240 RGB565 **frame-service intervals**, or isolated CPU kernel times where labelled. They do not measure optical LCD cadence.', '',
             f"Verified {len(complete)} completed captures, {sum(item['measurements'] for item in complete):,} measurements, and {sum(item['raw_samples'] for item in complete):,} raw timing samples. Incomplete and invalid captures are excluded from performance tables.", '',
             '## Capture status and evidence hashes', '',
             '| Capture | Status | Measurements | Raw samples | Serial SHA-256 |',
             '| --- | --- | ---: | ---: | --- |']
    for item in report['captures']:
        lines.append(f"| [{item['capture']}]({item['capture']}/receipt.json) | {item['status']} | {item.get('measurements','—')} | {item.get('raw_samples','—')} | `{item.get('serial_rx_sha256','—')}` |")
    for item in report['captures']:
        if item.get('error'):
            lines.append(f"\n{item['capture']}: {item['error']}\n")
    groups = defaultdict(list)
    for item in report['aggregates']:
        groups[item['configuration_id']].append(item)
    for config_id, items in groups.items():
        config = items[0]['configuration']
        lines += ['', f'## Configuration {config_id} — {config["kind"]}', '',
                  f"Firmware SHA-256: `{config['firmware_sha256']}`. Profile `{config['profile']}`. Transport `{json.dumps(config['transport'], sort_keys=True)}`. Kernel `{config['kernel']}`. Each run has {config['frames_per_run']} measured frames following eight warmups, first requested tick {config['first_tick']}; declared target {config['target_fps']} fps.", '',
                  f"Parameters: `{json.dumps(config['parameters'], sort_keys=True)}`. Runtime renderer controls: `{json.dumps(config['runtime_renderer_controls'], sort_keys=True)}`.", '',
                  '| Group | Scenes | Runs / samples | Per-run p99 range ms | Worst ms | >target samples | Target p95 / p99 passes |',
                  '| --- | ---: | ---: | ---: | ---: | ---: | ---: |']
        for group in report['group_aggregates']:
            if group['configuration_id'] == config_id:
                lines.append(f"| {group['group']} | {group['scenes']} | {group['runs']} / {group['samples']:,} | {duration_range(group['per_run_p99_range_us'])} | {group['max_us']/1000:.3f} | {group['over_target']} | {group['target_p95_passes']}/{group['runs']} / {group['target_p99_passes']}/{group['runs']} |")
        lines += ['',
                  '| ID | Scene | Group | Runs / samples | p50 ms | p95 ms | p99 ms | Worst ms | >target / >30 / >24 | Max consecutive >30 | Target p95 / p99 passes |',
                  '| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |']
        for item in items:
            lines.append(f"| {item['scene_id']} | {item['scene']} | {item['group']} | {item['runs']} / {item['samples']:,} | {duration_range(item['p50_us'])} | {duration_range(item['p95_us'])} | {duration_range(item['p99_us'])} | {item['max_us']/1000:.3f} | {item['over_target']} / {item['over30']} / {item['over24']} | {item['max_consecutive_over30']} | {item['target_p95_passes']}/{item['runs']} / {item['target_p99_passes']}/{item['runs']} |")
    lines += ['', '## Interpretation and reproduction', '',
              'Percentiles shown as ranges are the minimum and maximum per-run values; samples from different runs are not concatenated to manufacture a new percentile. Worst time is the maximum observed sample. Deadline counts are summed within the exact configuration, while consecutive misses are the longest observed within any one measured sequence. Different firmware, timing kinds, tuples, kernels, transport settings, run lengths, first ticks, and targets receive separate tables.', '',
              'The reporter verifies retained firmware and serial SHA-256, matches timestamped event RX content to raw serial, reconstructs every timed transaction, recomputes nearest-rank statistics and deadline counters from raw samples, checks result/receipt/sample CSV agreement, and checks native GRAM/PNG hashes. Runtime image MD5 and mission MAC are checked against the receipt. A valid capture can contain a target miss; that remains valid negative evidence.', '',
              'Hashes establish retained evidence consistency and reproducibility; software image hashes alone do not establish panel appearance or optical presentation rate. Readback images are LCD controller GRAM captures, not photographs. Owner visual acceptance is separate.', '',
              'Regenerate offline:', '', '```powershell',
              'python experiments/physical-envelope-001/tools/richer_report.py', '```', '',
              'Machine-readable configurations, aggregates, hashes, and status are retained in `physical-results-summary.json`.']
    return '\n'.join(lines) + '\n'


def generate(evidence):
    captures = []
    for path in sorted(evidence.glob('*/receipt.json')):
        try:
            receipt = read_json(path)
            if receipt.get('port') != 'COM28' and not path.parent.name.startswith('physical-'):
                continue
            if receipt.get('status') != 'complete':
                captures.append({'capture': path.parent.name, 'status': 'INCOMPLETE',
                                 'measurements': receipt.get('completed_measurements', 0),
                                 'error': receipt.get('error', 'capture has not completed')})
            else:
                captures.append(verify_capture(path.parent))
        except (ValueError, KeyError, OSError, TypeError) as exc:
            captures.append({'capture': path.parent.name, 'status': 'INVALID', 'error': str(exc)})
    aggregates = aggregate(captures)
    report = {'classification': 'physical frame-service intervals; not optical panel cadence',
              'captures': captures, 'aggregates': aggregates, 'group_aggregates': aggregate_groups(aggregates),
              'result': 'FAIL' if any(item['status'] == 'INVALID' for item in captures) else 'PASS'}
    (evidence / 'physical-results-summary.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    (evidence / 'PHYSICAL-RESULTS-001.md').write_text(markdown(report), encoding='utf-8')
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--evidence', type=Path, default=ROOT / 'evidence' / 'richer-effects-001')
    args = parser.parse_args()
    report = generate(args.evidence)
    print(json.dumps({'captures': [{key: value for key, value in item.items() if key != 'runs'}
                                   for item in report['captures']],
                      'configurations': len(set(item['configuration_id'] for item in report['aggregates'])),
                      'scene_configurations': len(report['aggregates']), 'result': report['result']}, indent=2))
    if report['result'] == 'FAIL':
        raise SystemExit(1)


if __name__ == '__main__':
    main()
