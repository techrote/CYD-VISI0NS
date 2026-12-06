"""Export timing percentiles from completed, hash-bound DMA evidence; no UART."""
from __future__ import annotations
import argparse
from collections import defaultdict
import csv
import hashlib
import json
import math
from pathlib import Path

FIELDS = ('sim_us', 'raster_us', 'compose_us', 'prepare_us', 'submit_us',
          'wait_us', 'present_us', 'main_render_us', 'worker_render_us',
          'join_us', 'service_gap_us', 'service_us', 'compare_us',
          'transfer_ownership_us', 'completion_observed_us', 'interval_us')
COLUMNS = ('scene', 'transport', 'prepare_before_wait', 'samples', 'phase',
           'p50_us', 'p95_us', 'p99_us', 'max_us')


def digest(data):
    return hashlib.sha256(data).hexdigest()


def rank(values, fraction):
    return sorted(values)[max(0, math.ceil(len(values) * fraction) - 1)]


def rows(capture):
    # Read each terminal artifact once. The analysis binds the exact retained
    # results/raw bytes; this is a derivative export, not another physical audit.
    analysis_bytes = (capture / 'analysis.json').read_bytes()
    results_bytes = (capture / 'results.json').read_bytes()
    raw_bytes = (capture / 'uart.jsonl').read_bytes()
    analysis = json.loads(analysis_bytes)
    results = json.loads(results_bytes)
    if (analysis.get('outcome') != 'TIMING_AND_NATIVE_EVIDENCE_VALID' or
            (analysis.get('cohorts'), analysis.get('samples')) != (24, 2304)):
        raise ValueError('terminal validated 24-cohort / 2304-sample analysis required')
    if (analysis.get('results_sha256') != digest(results_bytes) or
            analysis.get('uart_sha256') != digest(raw_bytes)):
        raise ValueError('results/raw SHA-256 differs from validated analysis')
    if (results.get('outcome') != 'MEASURED' or not results.get('finished_utc') or
            results.get('profile') != 'dma-prepare-abba-001' or
            results.get('invalid_attempts') != [] or len(results.get('cohorts', [])) != 24):
        raise ValueError('complete terminal DMA capture required')
    if (results.get('rig_package') != analysis.get('package') or
            results.get('rig_installation') != analysis.get('installation') or
            results.get('native_oracles') != analysis.get('native_oracles')):
        raise ValueError('capture/analysis package, installation or oracle binding differs')
    native = analysis.get('native_audit', {})
    if (native.get('outcome') != 'HOST_TARGET_SOFTWARE_HASHES_MATCH' or
            native.get('cohorts') != 24 or len(native.get('matches', [])) != 24 or
            any(m.get('matches_host') is not True for m in native['matches'])):
        raise ValueError('all 24 validated native finals required')
    groups = defaultdict(list)
    for cohort in results['cohorts']:
        case, samples, end = cohort['case'], cohort['samples'], cohort['end']
        mode = case['prepare_before_wait']
        if (type(mode) is not bool or len(samples) != 96 or cohort.get('malformed_lines') != [] or
                end.get('telemetry_drops') != 0 or end.get('external_commands') != 0):
            raise ValueError('invalid cohort mode/count/telemetry')
        for sample in samples:
            if any(type(sample.get(field)) is not int or sample[field] < 0 for field in FIELDS):
                raise ValueError('missing or invalid unsigned phase timing')
        groups[case['scene'], case['transport'], mode].extend(samples)
    comparisons = analysis.get('comparisons', [])
    order = [(c['scene'], c['transport']) for c in comparisons]
    indexed = {(g['scene'], g['transport'], g['prepare_before_wait']): g for g in analysis.get('groups', [])}
    expected = {(scene, transport, mode) for scene, transport in order for mode in (False, True)}
    if len(order) != 6 or len(set(order)) != 6 or len(indexed) != 12 or set(groups) != expected or set(indexed) != expected:
        raise ValueError('exact six-comparison / twelve-group matrix required')
    output = []
    for scene, transport in order:
        for mode in (False, True):
            samples = groups[scene, transport, mode]
            stored = indexed[scene, transport, mode]
            if len(samples) != 192 or stored.get('samples') != 192:
                raise ValueError('two 96-frame cohorts per mode required')
            for field in FIELDS:
                values = [s[field] for s in samples]
                metrics = dict(p50_us=rank(values, .5), p95_us=rank(values, .95),
                               p99_us=rank(values, .99), max_us=max(values))
                for stat in ('p50', 'p95', 'p99', 'max'):
                    key = 'interval_' + stat + '_us' if field == 'interval_us' else field + '_' + stat
                    if key in stored and stored[key] != metrics[stat + '_us']:
                        raise ValueError('sample-derived percentile differs from analysis: ' + key)
                output.append(dict(scene=scene, transport=transport, prepare_before_wait=int(mode),
                                   samples=192, phase=field, **metrics))
    return output, dict(analysis_sha256=digest(analysis_bytes), results_sha256=digest(results_bytes),
                        uart_sha256=digest(raw_bytes))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path, help='Fresh CSV path; existing files are never overwritten')
    args = parser.parse_args()
    output_rows, inputs = rows(args.capture.resolve())
    output = args.output.resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open('x', encoding='utf-8', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=COLUMNS, lineterminator='\n')
        writer.writeheader()
        writer.writerows(output_rows)
    print(json.dumps(dict(outcome='PHASE_EXPORT_PASS', rows=len(output_rows), output=str(output),
                          output_sha256=digest(output.read_bytes()), **inputs), indent=2))


if __name__ == '__main__':
    main()
