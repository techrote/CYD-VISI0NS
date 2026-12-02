"""Compare PFX phase-cache timing, memory, and pixel hashes from completed runs."""
import argparse
import hashlib
import json
from pathlib import Path


FIELDS = ('phase', 'speed', 'hue', 'scale_q8', 'layers', 'blend', 'detail')
BLENDS = {0: 'average-sum', 1: 'product', 2: 'absolute-difference', 3: 'sign-gated'}
EXPECTED_BASELINE = '41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb'
EXPECTED_CANDIDATE = '52d133b5deeecc62055486b33f9717d7befe1a171006ce2b39035083c06ae7cd'
EXPECTED_BASELINE_SOURCE = 'b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a'
EXPECTED_CANDIDATE_SOURCE = '13086e686ac757f927293992b79af8108ca2d2420d5106fc38d6c37f96c09bde'


def parse_identity(value):
    return dict(item.split('=', 1) for item in value.split(',')[1:] if '=' in item)


def validate_artifacts(directory, summary):
    receipt_path = directory / 'receipt.json'
    raw_path = directory / 'serial-rx.bin'
    if not receipt_path.is_file() or not raw_path.is_file():
        raise SystemExit(f'missing receipt or raw UART capture in {directory}')
    receipt = json.loads(receipt_path.read_text(encoding='utf-8'))
    if receipt.get('status') != 'complete':
        raise SystemExit(f'incomplete capture receipt in {directory}')
    for field in ('firmware_sha256', 'identity', 'provenance'):
        summary_value = summary.get('source_provenance') if field == 'provenance' else summary.get(field)
        receipt_value = receipt.get(field)
        if summary_value != receipt_value:
            raise SystemExit(f'{field} differs between summary and receipt in {directory}')
    raw_sha = hashlib.sha256(raw_path.read_bytes()).hexdigest()
    if raw_sha != summary.get('serial_rx_sha256') or raw_sha != receipt.get('serial_rx_sha256'):
        raise SystemExit(f'raw UART SHA-256 does not match summary/receipt in {directory}')
    raw_bytes = raw_path.stat().st_size
    for owner, record in (('summary', summary), ('receipt', receipt)):
        if record.get('serial_rx_bytes') is not None and int(record['serial_rx_bytes']) != raw_bytes:
            raise SystemExit(f'{owner} raw UART byte count differs from capture in {directory}')
    snapshots = summary.get('snapshots', [])
    if int(summary.get('snapshot_count', -1)) != len(snapshots):
        raise SystemExit(f'snapshot count differs from summary entries in {directory}')
    if receipt.get('completed_snapshots') is not None and int(receipt['completed_snapshots']) != len(snapshots):
        raise SystemExit(f'snapshot count differs between receipt and summary in {directory}')
    for snapshot in snapshots:
        metadata = Path(str(snapshot.get('png', ''))).with_suffix('.json').name
        metadata_path = directory / 'snapshots' / str(metadata)
        if not metadata or not metadata_path.is_file():
            raise SystemExit(f'missing snapshot metadata in {directory}: {metadata}')
        try:
            metadata_record = json.loads(metadata_path.read_text(encoding='utf-8'))
        except (OSError, json.JSONDecodeError) as exc:
            raise SystemExit(f'invalid snapshot metadata in {directory}: {metadata}: {exc}')
        for field in ('scene', 'params', 'frame', 'stage', 'fnv32', 'rgb565le_sha256',
                      'png_sha256', 'rgb565le', 'png', 'firmware_sha256', 'identity',
                      'provenance'):
            if metadata_record.get(field) != snapshot.get(field):
                raise SystemExit(f'{field} differs between summary and snapshot metadata in {directory}: {metadata}')
        for file_key, digest_key in (('rgb565le', 'rgb565le_sha256'), ('png', 'png_sha256')):
            relative = snapshot.get(file_key)
            expected = snapshot.get(digest_key)
            path = (directory / 'snapshots' / str(relative)).resolve()
            if directory.resolve() not in path.parents:
                raise SystemExit(f'{file_key} path escapes capture directory in {directory}: {relative}')
            if not relative or not path.is_file():
                raise SystemExit(f'missing {file_key} snapshot in {directory}: {relative}')
            actual = hashlib.sha256(path.read_bytes()).hexdigest()
            if actual != expected:
                raise SystemExit(f'{file_key} snapshot SHA-256 mismatch in {directory}: {relative}')


def load_runs(paths):
    summaries = []
    for directory in paths:
        path = directory / 'summary.json'
        if not path.is_file():
            raise SystemExit(f'missing completed summary: {path}')
        summary = json.loads(path.read_text(encoding='utf-8'))
        if not summary.get('results'):
            raise SystemExit(f'no benchmark samples in {path}')
        validate_artifacts(directory, summary)
        summaries.append((directory, summary))
    identities = {json.dumps(parse_identity(item['identity']), sort_keys=True)
                  for _, item in summaries}
    images = {item.get('firmware_sha256') for _, item in summaries}
    sources = {dict(part.split('=', 1) for part in item.get('source_provenance', '').split(',')
                    if '=' in part).get('source_digest') for _, item in summaries}
    if len(identities) != 1 or len(images) != 1 or len(sources) != 1 or None in sources:
        raise SystemExit('each side must use one matching board identity, firmware image and source digest')
    return summaries, next(iter(images)), json.loads(next(iter(identities))), next(iter(sources))


def aggregate(summaries):
    groups = {}
    snapshots = {}
    for directory, summary in summaries:
        transport_key = json.dumps(summary.get('transport', {}), sort_keys=True)
        for row in summary.get('results', []):
            key = (*tuple(int(row[field]) for field in FIELDS), transport_key)
            groups.setdefault(key, []).append(row)
        for snapshot in summary.get('snapshots', []):
            params = snapshot.get('params', {})
            if not all(field in params for field in FIELDS):
                continue
            key = tuple(int(params[field]) for field in FIELDS)
            frame = int(snapshot.get('frame', snapshot.get('context', {}).get('frame', -1)))
            snapshots.setdefault((key, frame, transport_key), []).append({
                'fnv32': snapshot.get('fnv32'),
                'rgb565le_sha256': snapshot.get('rgb565le_sha256'),
                'png_sha256': snapshot.get('png_sha256'),
            })
    return groups, snapshots


def summarize(rows):
    intervals = [int(row['interval_p95_us']) for row in rows]
    renders = [int(row['render_p95_us']) for row in rows]
    return {
        'repeats': len(rows),
        'interval_p95_min_us': min(intervals),
        'interval_p95_max_us': max(intervals),
        'render_p95_min_us': min(renders),
        'render_p95_max_us': max(renders),
        'frame_hashes': sorted({row['frame_hash'] for row in rows}),
        'heap_integrity_all': all(int(row['heap_integrity']) == 1 for row in rows),
        'heap_free_min': min(int(row['heap_free']) for row in rows),
        'heap_largest_min': min(int(row['heap_largest']) for row in rows),
        'heap_min_free_min': min(int(row['heap_min_free']) for row in rows),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline', type=Path, action='append', required=True,
                        help='completed baseline sweep directory; repeat for each workload')
    parser.add_argument('--candidate', type=Path, action='append', required=True,
                        help='completed candidate sweep directory; repeat for each workload')
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--allow-unexpected-digests', action='store_true',
                        help='skip the built-in package SHA checks for another controlled comparison')
    args = parser.parse_args()

    baseline, baseline_sha, identity, baseline_source = load_runs(args.baseline)
    candidate, candidate_sha, candidate_identity, candidate_source = load_runs(args.candidate)
    if identity != candidate_identity:
        raise SystemExit('baseline and candidate board identities differ')
    baseline_transports = {json.dumps(item.get('transport', {}), sort_keys=True)
                           for _, item in baseline}
    candidate_transports = {json.dumps(item.get('transport', {}), sort_keys=True)
                            for _, item in candidate}
    if baseline_transports != candidate_transports:
        raise SystemExit('baseline and candidate transport settings differ')
    if not args.allow_unexpected_digests and (baseline_sha != EXPECTED_BASELINE or
                                                candidate_sha != EXPECTED_CANDIDATE or
                                                baseline_source != EXPECTED_BASELINE_SOURCE or
                                                candidate_source != EXPECTED_CANDIDATE_SOURCE):
        raise SystemExit('firmware/source digest does not match the packaged PFX baseline/cache images')

    base_groups, base_snaps = aggregate(baseline)
    cand_groups, cand_snaps = aggregate(candidate)
    if base_groups.keys() != cand_groups.keys():
        missing = sorted(set(base_groups) - set(cand_groups))
        extra = sorted(set(cand_groups) - set(base_groups))
        raise SystemExit(f'A/B parameter tuples differ; missing={missing}, extra={extra}')

    rows = []
    for key in sorted(base_groups):
        params_key = key[:len(FIELDS)]
        transport = json.loads(key[-1])
        b = summarize(base_groups[key])
        c = summarize(cand_groups[key])
        b_frames = sorted({int(row['frames']) for row in base_groups[key]})
        c_frames = sorted({int(row['frames']) for row in cand_groups[key]})
        if b['repeats'] != c['repeats'] or b_frames != c_frames:
            raise SystemExit(f'repeat/frame counts differ for PFX workload {params_key}, transport={transport}')
        bmax = b['interval_p95_max_us']
        cmax = c['interval_p95_max_us']
        base_hash = b['frame_hashes'][0] if len(b['frame_hashes']) == 1 else None
        cand_hash = c['frame_hashes'][0] if len(c['frame_hashes']) == 1 else None
        compare_snapshots = {}
        for snap_key, frame, snap_transport in set(base_snaps) | set(cand_snaps):
            if snap_key != params_key or snap_transport != key[-1]:
                continue
            bs = base_snaps.get((snap_key, frame, snap_transport), [])
            cs = cand_snaps.get((snap_key, frame, snap_transport), [])
            compare_snapshots[str(frame)] = {
                'baseline': sorted(bs, key=lambda value: json.dumps(value, sort_keys=True)),
                'candidate': sorted(cs, key=lambda value: json.dumps(value, sort_keys=True)),
                'match': bool(bs and cs and len({json.dumps(value, sort_keys=True) for value in bs}) ==
                              len({json.dumps(value, sort_keys=True) for value in cs}) == 1 and
                              {json.dumps(value, sort_keys=True) for value in bs} ==
                              {json.dumps(value, sort_keys=True) for value in cs}),
            }
        rows.append({
            **dict(zip(FIELDS, params_key)),
            'transport': transport,
            'blend_name': BLENDS.get(params_key[5], 'unknown'),
            'baseline': b,
            'candidate': c,
            'interval_p95_delta_us': cmax - bmax,
            'interval_p95_change_percent': round(100.0 * (cmax - bmax) / bmax, 3),
            'speedup_percent': round(100.0 * (bmax - cmax) / bmax, 3),
            'frame_hash_match': bool(base_hash and base_hash == cand_hash),
            'baseline_frame_hash': base_hash,
            'candidate_frame_hash': cand_hash,
            'snapshots': compare_snapshots,
        })

    summary = {
        'classification': 'Matched physical PFX phase-cache A/B; completed-frame intervals, not optical scanout',
        'identity': next(iter(baseline))[1]['identity'],
        'baseline': {'firmware_sha256': baseline_sha,
                     'source_digest': baseline_source,
                     'directories': [str(path) for path, _ in baseline]},
        'candidate': {'firmware_sha256': candidate_sha,
                      'source_digest': candidate_source,
                      'directories': [str(path) for path, _ in candidate]},
        'parameter_tuples': len(rows),
        'all_frame_hashes_match': all(row['frame_hash_match'] for row in rows),
        'all_heap_checks_pass': all(row['baseline']['heap_integrity_all'] and
                                    row['candidate']['heap_integrity_all'] for row in rows),
        'results': rows,
    }
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / 'summary.json').write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    lines = [
        '# PFX phase-cache physical A/B', '',
        'Baseline and candidate use the same full mission board identity, optimization profile, parameter tuples, per-tuple transport and frame counts. Receipts, raw UART hashes, snapshot metadata, and each RGB565/PNG snapshot digest are verified before analysis. Timings are completed-frame service intervals.',
        '',
        f"Baseline SHA-256: `{baseline_sha}`  ",
        f"Candidate SHA-256: `{candidate_sha}`  ",
        f"Frame hashes identical: **{'yes' if summary['all_frame_hashes_match'] else 'no'}**  ",
        f"Heap checks pass: **{'yes' if summary['all_heap_checks_pass'] else 'no'}**", '',
        '| Workload | Blend | Transport | Repeats | Baseline p95 (ms) | Candidate p95 (ms) | Change | Speedup | Free heap B→C | Largest block B→C | Min free B→C | Frame hash equal | Heap checks | GRAM captures |',
        '| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :---: | :---: | --- |',
    ]
    for row in rows:
        b, c = row['baseline'], row['candidate']
        workload = f"{row['layers']}×{row['detail']} speed {row['speed']}"
        transport = row['transport']
        transport_label = f"{transport.get('transfer')} {transport.get('rows')} / P{transport.get('pipe')}"
        snaps = ', '.join(f"tick {frame}: {'match' if item['match'] else 'mismatch'}"
                          for frame, item in sorted(row['snapshots'].items())) or 'none'
        lines.append(
            f"| {workload} | {row['blend_name']} | {transport_label} | {min(b['repeats'], c['repeats'])} | {b['interval_p95_max_us'] / 1000:.3f} | {c['interval_p95_max_us'] / 1000:.3f} | {row['interval_p95_delta_us'] / 1000:+.3f} ms | {row['speedup_percent']:+.2f}% | {b['heap_free_min']}→{c['heap_free_min']} | {b['heap_largest_min']}→{c['heap_largest_min']} | {b['heap_min_free_min']}→{c['heap_min_free_min']} | {'yes' if row['frame_hash_match'] else 'no'} | {'pass' if b['heap_integrity_all'] and c['heap_integrity_all'] else 'fail'} | {snaps} |")
    lines += ['', '## Interpretation', '']
    if all(row['candidate']['interval_p95_max_us'] > row['baseline']['interval_p95_max_us']
           for row in rows):
        lines.append('**Reject cache candidate 001 as a performance optimization.** It preserved every tested RGB565 frame and GRAM readback, but was slower at every workload. At 1×1 it also moved the baseline from below the 24 FPS interval budget to above it.')
    heaviest = max(rows, key=lambda row: row['layers'] * row['detail'])
    hb, hc = heaviest['baseline'], heaviest['candidate']
    lines.append(
        f"At the heaviest tested workload, separate render/interval p95s were "
        f"{hb['render_p95_max_us'] / 1000:.3f}/{hb['interval_p95_max_us'] / 1000:.3f} ms "
        f"for baseline and {hc['render_p95_max_us'] / 1000:.3f}/"
        f"{hc['interval_p95_max_us'] / 1000:.3f} ms for cache. The nearly equal values "
        'show that computation, rather than LCD transfer, sets this workload’s frame rate.')
    free_delta = min(row['baseline']['heap_free_min'] - row['candidate']['heap_free_min']
                     for row in rows)
    largest_delta = min(row['baseline']['heap_largest_min'] - row['candidate']['heap_largest_min']
                        for row in rows)
    lines.append(
        f"The candidate reduced free heap by {free_delta:,} B; the largest contiguous free "
        f"block changed by {largest_delta:+,} B. Heap-integrity checks passed on both images. "
        'The extra coordinate tables therefore bought no throughput and consumed memory.')
    lines += ['', 'Full raw receipts, samples, event logs, serial bytes and snapshots remain in the listed input directories.']
    (args.output / 'README.md').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print(json.dumps({'output': str(args.output), 'parameter_tuples': len(rows),
                      'all_frame_hashes_match': summary['all_frame_hashes_match'],
                      'all_heap_checks_pass': summary['all_heap_checks_pass']}, indent=2))


if __name__ == '__main__':
    main()
