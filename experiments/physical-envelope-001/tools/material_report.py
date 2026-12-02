"""Validate and summarize a MATERIALFRAMES serial receipt without opening a port."""
import argparse
import hashlib
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import capture


def percentile(values, pct):
    ordered = sorted(values)
    rank = max(1, (pct * len(ordered) + 99) // 100)
    return ordered[rank - 1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    receipt_path = args.capture / 'receipt.json'
    raw_path = args.capture / 'serial-rx.bin'
    receipt = json.loads(receipt_path.read_text())
    raw = raw_path.read_bytes()
    if (receipt.get('status') != 'complete'
            or hashlib.sha256(raw).hexdigest() != receipt.get('serial_rx_sha256')
            or 'MATERIALFRAMES' not in receipt.get('completed', [])):
        raise ValueError('Capture is incomplete, changed, or lacks MATERIALFRAMES')
    lines = raw.decode('utf-8', errors='replace').splitlines()
    capture.validate_material_records('MATERIALFRAMES', lines)
    context_line = next(line for line in lines if line.startswith('MATERIAL_FRAMES_CONTEXT,'))
    context_fields = dict(item.split('=', 1) for item in context_line.split(',')[1:])
    height = int(context_fields['height'])
    rows_per_tile = int(context_fields['rows'])
    tile_count = (height + rows_per_tile - 1) // rows_per_tile

    data = {tag: {} for tag in capture.MATERIAL_RAW_TAGS}
    for line in lines:
        parsed = capture.raw_record(line)
        if parsed and parsed[0] in data:
            tag, key, values = parsed
            data[tag][key] = values

    effects = []
    rows = []
    for effect in capture.MATERIAL_NAMES:
        metric = {}
        for tag, label in (('MFP', 'prepare'), ('MFR', 'raster'),
                           ('MFW', 'submit_wait'), ('MFT', 'total'), ('MFI', 'interval')):
            values = [v for rep in range(3) for v in data[tag][(effect, '0', '0', str(rep))]]
            summary = {'samples': len(values), 'min_us': min(values),
                       'median_us': percentile(values, 50), 'p95_us': percentile(values, 95),
                       'p99_us': percentile(values, 99), 'max_us': max(values)}
            metric[label] = summary
        metric['completion_interval_hz_equivalent'] = round(
            1000000.0 / metric['interval']['median_us'], 3)
        effects.append({'effect': effect, **metric})
        rows.append('| {effect} | {raster[median_us]:,} / {raster[p95_us]:,} | '
                    '{total[median_us]:,} / {total[p95_us]:,} | '
                    '{interval[median_us]:,} / {interval[p95_us]:,} | {hz:.3f} |'.format(
                        effect=effect, raster=metric['raster'], total=metric['total'],
                        interval=metric['interval'], hz=metric['completion_interval_hz_equivalent']))

    identity = receipt.get('identity', '')
    provenance = receipt.get('provenance', '')
    report = {
        'schema': 1,
        'classification': 'Physical COM28 material kernel and full-frame DMA measurements; completion interval is not optical panel cadence',
        'capture': str(args.capture.resolve()),
        'firmware_sha256': receipt['firmware_sha256'],
        'serial_rx_sha256': hashlib.sha256(raw).hexdigest(),
        'identity': identity,
        'provenance': provenance,
        'context': context_line,
        'effects': effects,
        'heap': next(line for line in lines if line.startswith('MATERIAL_HEAP,')),
        'timing_scope': {
            'prepare': 'material cache/grid update before tile raster',
            'raster': f'summed CPU time in renderMaterialFx calls across {tile_count} tiles of up to {rows_per_tile} rows',
            'submit_wait': 'DMA submission and waits including final drain; may overlap compute between tiles',
            'total': 'full frame from prepare start through final DMA drain',
            'interval': 'completion interval including an explicit 1ms yield; not a panel refresh measurement',
        },
    }
    args.output.mkdir(parents=True, exist_ok=False)
    (args.output / 'summary.json').write_text(json.dumps(report, indent=2) + '\n')
    (args.output / 'timings.csv').write_text(
        'effect,metric,samples,min_us,median_us,p95_us,p99_us,max_us\n' +
        ''.join(f"{effect['effect']},{name},{values['samples']},{values['min_us']},{values['median_us']},{values['p95_us']},{values['p99_us']},{values['max_us']}\n"
                for effect in effects for name, values in effect.items()
                if isinstance(values, dict)))
    table = '\n'.join(rows)
    markdown = f'''# Material timing report

This report is derived from one complete COM28 `MATERIALFRAMES` capture.
Firmware SHA-256: `{receipt['firmware_sha256']}`<br>
Serial evidence SHA-256: `{report['serial_rx_sha256']}`<br>
{identity}<br>
{provenance}

Median / p95 values are microseconds pooled across three repetitions of 40
samples per effect. CPU raster cost, completion time, and completion interval
have distinct scopes. `completion Hz` is only the reciprocal of the observed
interval (which includes the 1 ms yield); it is not measured LCD scanout/FPS.

| Effect | Raster median / p95 (µs) | Full frame median / p95 (µs) | Completion interval median / p95 (µs) | Interval reciprocal (Hz) |
| --- | ---: | ---: | ---: | ---: |
{table}

Heap/integrity and raw per-sample values are in `summary.json`, `timings.csv`,
and the source capture directory. No values are extrapolated to a different
row count, clock, board, or image.
'''
    (args.output / 'README.md').write_text(markdown, encoding='utf-8')
    print(args.output / 'README.md')


if __name__ == '__main__':
    main()
