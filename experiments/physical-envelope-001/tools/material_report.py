"""Analyze retained MATERIALFRAMES captures without opening any port.

Each input must contain one complete MATERIALFRAMES command. Repeated inputs
retain run boundaries; pooling requires the same image, identity and workload.
"""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import capture

GATE_US = 41667
METRICS = (('MFP', 'prepare'), ('MFR', 'raster'), ('MFW', 'submit_wait'),
           ('MFT', 'total'), ('MFI', 'interval'), ('MFQ', 'submit_api'),
           ('MFV', 'pre_submit_wait'), ('MFU', 'reuse_wait'), ('MFD', 'final_drain'))
TIMING_SCOPE = {
    'prepare': 'elapsed wall time around material preparation, including any interruptions',
    'raster': 'summed elapsed wall time around material raster calls across row tiles, including any interruptions',
    'submit_wait': 'sum of pushImageDMA API calls and explicit waitDMA calls including final drain; not SPI wire time',
    'total': 'independent wall clock from preparation start through final DMA drain and endWrite',
    'interval': 'successive full-frame completion interval including the explicit 1 ms yield; not optical scanout',
    'submit_api': 'time inside pushImageDMA, including any conversion/copying/driver work or blocking',
    'pre_submit_wait': 'explicit waitDMA after rendering the alternate tile and before submitting it',
    'reuse_wait': 'explicit waitDMA before reusing a pending tile; zero in the retained alternate-buffer schedule',
    'final_drain': 'last waitDMA before frame completion; not full-frame transfer duration',
}
IDENTITY_KEYS = ('model', 'revision', 'cores', 'cpu_mhz', 'flash_bytes',
                 'psram_api_bytes', 'display', 'rotation', 'write_hz', 'opt')


def percentile(values, pct):
    if not values or not 0 < pct <= 100:
        raise ValueError('Need samples and a percentile in 1..100')
    return sorted(values)[max(1, (pct * len(values) + 99) // 100) - 1]


def summarize(values):
    return {'samples': len(values), 'min_us': min(values),
            'median_us': percentile(values, 50), 'p95_us': percentile(values, 95),
            'p99_us': percentile(values, 99), 'max_us': max(values), 'sum_us': sum(values)}


def read_capture(path):
    path = Path(path)
    receipt_bytes = (path / 'receipt.json').read_bytes()
    receipt = json.loads(receipt_bytes)
    raw = (path / 'serial-rx.bin').read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    requested = receipt.get('commands')
    completed = receipt.get('completed')
    if (not isinstance(requested, list) or not requested
            or not all(isinstance(command, str) and command.strip() for command in requested)
            or completed != requested):
        raise ValueError('Requested and completed capture commands differ or are malformed')
    commands = [c for c in completed
                if c.split() and c.split()[0].upper() == 'MATERIALFRAMES']
    if (receipt.get('status') != 'complete' or digest != receipt.get('serial_rx_sha256')
            or len(commands) != 1
            or not re.fullmatch('[0-9a-fA-F]{64}', receipt.get('firmware_sha256', ''))):
        raise ValueError('Capture incomplete/changed, missing one MATERIALFRAMES command, or missing image hash')
    command = commands[0]
    lines = raw.decode('utf-8', errors='strict').splitlines()
    for field, prefix in (('identity', 'IDENTITY,'), ('provenance', 'PROVENANCE,')):
        declared = receipt.get(field)
        observed = {line for line in lines if line.startswith(prefix)}
        if not isinstance(declared, str) or not declared.startswith(prefix) or observed != {declared}:
            raise ValueError(f'Receipt {field} is missing, mixed, or differs from retained serial evidence')
    capture.validate_material_records(command, lines)
    context, selection, detail = capture.material_frame_contract(command, lines)
    tags = capture.MATERIAL_RAW_TAGS | (capture.MATERIAL_DETAIL_RAW_TAGS if detail else set())
    data = {tag: {} for tag in tags}
    for line in lines:
        parsed = capture.raw_record(line)
        if parsed and parsed[0] in data:
            tag, key, values = parsed
            data[tag][key] = values
    identity_line = receipt.get('identity', '')
    identity = capture._fields(identity_line) if identity_line.startswith('IDENTITY,') else {}
    identity_ok = all(identity.get(k) == v for k, v in {
        'model': 'ESP32-D0WD-V3', 'cpu_mhz': '240', 'flash_bytes': '4194304',
        'psram_api_bytes': '0', 'display': 'ILI9341', 'write_hz': '40000000'}.items())
    effects = []
    for effect in selection:
        repetitions = [{'repetition': rep, **{
            label: summarize(data[tag][(effect, '0', '0', str(rep))])
            for tag, label in METRICS if tag in data}} for rep in range(3)]
        metrics = {label: summarize([v for rep in range(3)
                                    for v in data[tag][(effect, '0', '0', str(rep))]])
                   for tag, label in METRICS if tag in data}
        effects.append({'effect': effect, **metrics, 'repetitions': repetitions,
                        'completion_interval_hz_equivalent': round(1000000 / metrics['interval']['median_us'], 3),
                        'sampled_p95_gate_pass': identity_ok and metrics['interval']['p95_us'] <= GATE_US,
                        'gate_identity_verified': identity_ok})
    return {
        'capture': str(path.resolve()), 'receipt_sha256': hashlib.sha256(receipt_bytes).hexdigest(),
        'serial_rx_sha256': digest, 'firmware_sha256': receipt['firmware_sha256'].lower(),
        'port': receipt.get('port'), 'identity': identity_line, 'identity_fields': identity,
        'provenance': receipt.get('provenance', ''), 'command': command, 'context': context,
        'selection': list(selection), 'effects': effects, 'heap': capture._oil_one(lines, 'MATERIAL_HEAP'),
        'dma_counts': [line for line in lines if line.startswith('MATERIAL_DMA_COUNTS,')],
        'frame_hashes': [line for line in lines if line.startswith('MATERIAL_FRAME_HASH,')],
    }, data


def cohort_key(report):
    context = report['context']
    return (report['firmware_sha256'], context['rows'], context['mode'],
            context.get('schema', '1'), context.get('quality', 'full'), tuple(report['selection']),
            tuple(report['identity_fields'].get(key, '') for key in IDENTITY_KEYS))


def pool_captures(parsed):
    groups, seen = {}, set()
    for report, data in parsed:
        if report['serial_rx_sha256'] in seen:
            raise ValueError('Duplicate serial data cannot count as independent repeated captures')
        seen.add(report['serial_rx_sha256'])
        groups.setdefault(cohort_key(report), []).append((report, data))
    cohorts = []
    for members in groups.values():
        first = members[0][0]
        effects = []
        for effect in first['selection']:
            metrics = {}
            run_effects = [next(item for item in report['effects'] if item['effect'] == effect)
                           for report, _ in members]
            for tag, label in METRICS:
                if tag not in members[0][1]:
                    continue
                values = [v for _, data in members for rep in range(3)
                          for v in data[tag][(effect, '0', '0', str(rep))]]
                medians = [item[label]['median_us'] for item in run_effects]
                p95s = [item[label]['p95_us'] for item in run_effects]
                metrics[label] = {**summarize(values), 'run_medians_us': medians, 'run_p95_us': p95s,
                                  'run_median_spread_us': max(medians) - min(medians), 'worst_run_p95_us': max(p95s)}
            effects.append({'effect': effect, **metrics,
                            'completion_interval_hz_equivalent': round(1000000 / metrics['interval']['median_us'], 3),
                            'all_recorded_runs_p95_gate_pass': all(item['sampled_p95_gate_pass'] for item in run_effects),
                            'worst_repetition_p95_us': max(rep['interval']['p95_us'] for item in run_effects for rep in item['repetitions']),
                            'distinct_captures': len(members)})
        cohorts.append({'firmware_sha256': first['firmware_sha256'], 'context': first['context'],
                        'identity_fields': first['identity_fields'], 'selection': first['selection'],
                        'captures': [report['capture'] for report, _ in members], 'distinct_captures': len(members),
                        'repeatability_status': 'THREE_OR_MORE_CAPTURES' if len(members) >= 3 else 'MORE_INDEPENDENT_CAPTURES_REQUIRED',
                        'effects': effects})
    return cohorts


def comparison_key(cohort, effect):
    c = cohort['context']
    return (effect, c['rows'], c['mode'], c.get('quality', 'full'),
            tuple(cohort['identity_fields'].get(key, '') for key in IDENTITY_KEYS))


def compare_cohorts(candidates, baselines):
    comparisons = []
    for candidate in candidates:
        for effect in candidate['effects']:
            matches = [(b, e) for b in baselines for e in b['effects']
                       if comparison_key(candidate, effect['effect']) == comparison_key(b, e['effect'])]
            for baseline, original in matches:
                deltas = {}
                for _, label in METRICS:
                    if label not in effect or label not in original:
                        continue
                    delta = {}
                    for statistic in ('median_us', 'p95_us', 'p99_us', 'max_us'):
                        before, after = original[label][statistic], effect[label][statistic]
                        delta[statistic] = {'baseline': before, 'candidate': after, 'delta_us': after - before,
                                            'delta_percent': round(100 * (after - before) / before, 3) if before else None}
                    deltas[label] = delta
                comparisons.append({'effect': effect['effect'], 'rows': candidate['context']['rows'],
                    'baseline_firmware_sha256': baseline['firmware_sha256'], 'candidate_firmware_sha256': candidate['firmware_sha256'],
                    'same_timing_schema': baseline['context'].get('schema', '1') == candidate['context'].get('schema', '1'),
                    'same_selection': baseline['selection'] == candidate['selection'],
                    'baseline_captures': baseline['distinct_captures'], 'candidate_captures': candidate['distinct_captures'],
                    'caution': 'Instrumentation/source/selection changes, scene ordering and thermal history are confounders; inspect manifests and use matched one-change A/B cohorts.',
                    'metrics': deltas})
    return comparisons


def build_report(paths, baseline_paths=()):
    parsed = [read_capture(path) for path in paths]
    baselines = [read_capture(path) for path in baseline_paths]
    cohorts = pool_captures(parsed)
    return {'schema': 2,
        'classification': 'Retained target elapsed raster/API/DMA completion measurements; not optical panel cadence',
        'percentile_method': 'nearest-rank', 'timing_scope': TIMING_SCOPE,
        'engineering_gate': {'metric': 'p95 full-frame completion interval including explicit yield', 'maximum_us': GATE_US,
                             'target_effects': ['ice', 'mercury', 'lava'],
                             'visible_cadence_evidence': 'Independent panel observation using a suitable high-speed camera or optical fixture.'},
        'runs': [r for r, _ in parsed], 'cohorts': cohorts, 'baseline_runs': [r for r, _ in baselines],
        'comparisons': compare_cohorts(cohorts, pool_captures(baselines))}


def write_report(report, output):
    output = Path(output)
    output.mkdir(parents=True, exist_ok=False)
    (output / 'summary.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    stream = io.StringIO(newline='')
    writer = csv.writer(stream)
    columns = ('samples', 'min_us', 'median_us', 'p95_us', 'p99_us', 'max_us', 'worst_run_p95_us', 'run_median_spread_us')
    writer.writerow(['firmware_sha256', 'rows', 'mode', 'quality', 'effect', 'metric', 'captures', *columns])
    sections = []
    for index, cohort in enumerate(report['cohorts'], 1):
        rows = []
        for effect in cohort['effects']:
            for _, label in METRICS:
                if label in effect:
                    writer.writerow([cohort['firmware_sha256'], cohort['context']['rows'], cohort['context']['mode'],
                                     cohort['context'].get('quality', 'full'), effect['effect'], label,
                                     cohort['distinct_captures'], *[effect[label][k] for k in columns]])
            i = effect['interval']
            rows.append(f"| {effect['effect']} | {effect['raster']['median_us']:,} | {effect['total']['median_us']:,} | "
                        f"{i['median_us']:,} | {i['p95_us']:,} | {i['p99_us']:,} | {i['max_us']:,} | {i['worst_run_p95_us']:,} | "
                        f"{'PASS' if effect['all_recorded_runs_p95_gate_pass'] else 'FAIL / ID unverified'} |")
        sections.append(f"## Cohort {index}\n\nFirmware: `{cohort['firmware_sha256']}`  \n"
                        f"Quality: **{cohort['context'].get('quality', 'full')}**; rows: {cohort['context']['rows']}; "
                        f"mode: {cohort['context']['mode']}; captures: {cohort['distinct_captures']}.  \n"
                        f"Repeatability: **{cohort['repeatability_status']}**.\n\n"
                        "| Effect | Raster median | Full-frame median | Interval median | Interval p95 | Interval p99 | Worst interval | Worst run p95 | Sampled gate |\n"
                        "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |\n" + '\n'.join(rows))
    (output / 'timings.csv').write_text(stream.getvalue(), encoding='utf-8')
    markdown = """# Material completion timing report

All times below are **microseconds**, from hash-verified retained raw serial
receipts. Three warmups precede each of three 40-frame repetitions per effect
per capture. Run and repetition boundaries remain in `summary.json`. Only
matching image, identity, rows, mode, quality, schema and selection are pooled.

The sampled engineering gate is p95 completion interval **≤41,667 µs** at
240 MHz CPU and 40 MHz LCD writes, no PSRAM. An individual PASS is command-level;
fewer than three independent captures remain an incomplete repeatability cohort.
This is not optical panel FPS or owner visual acceptance. A BLOCK2 result is a
separate reduced-detail mode and cannot qualify the full-quality default.

`submit_wait` sums API and explicit wait calls. Split fields distinguish push
API, waits before submission, waits before reuse, and final drain. These are
not measured wire time. The independent full-frame total is retained. The
aggregate wait field does not establish overlap or panel scanout.
Preparation and raster numbers are elapsed wall time around CPU work, including
interruptions; they are not process CPU-time measurements.

""" + '\n\n'.join(sections) + """
The JSON retains median/p95/p99/worst values for every phase, per-run and
per-repetition summaries, run-to-run median spread, image/receipt/raw hashes,
heap evidence, DMA call counts and matched baseline comparisons. Positive
deltas are regressions. Schema, selection, scene order, thermal history and
concurrent source changes are confounders. Visible cadence requires independent
panel observation with a suitable high-speed camera or instrumented optical fixture.
"""
    (output / 'README.md').write_text(markdown, encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path, nargs='+')
    parser.add_argument('--baseline', type=Path, action='append', default=[], help='Retained baseline capture; repeat for multiple runs')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    write_report(build_report(args.capture, args.baseline), args.output)
    print(args.output / 'README.md')


if __name__ == '__main__':
    main()
