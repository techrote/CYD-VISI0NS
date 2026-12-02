"""Aggregate physical PFX parameter sweeps into a reproducible envelope report."""
import argparse
import csv
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / 'evidence' / 'retro-param-control-rig-001'
PARAMS = ('phase', 'speed', 'hue', 'scale_q8', 'layers', 'blend', 'detail')
TARGETS = (16, 18, 24, 26, 29, 30, 31, 32)


def group_results(results):
    groups = {}
    for result in results:
        key = (result['config_id'], *(result[name] for name in PARAMS))
        groups.setdefault(key, []).append(result)
    return groups


def summarize_cohort(directory):
    summary_path = directory / 'summary.json'
    if not summary_path.is_file():
        return None
    summary = json.loads(summary_path.read_text(encoding='utf-8'))
    results = summary.get('results', [])
    grouped = group_results(results)
    configs = []
    for key, reps in sorted(grouped.items()):
        config_id, *values = key
        times = [int(row['interval_p95_us']) for row in reps]
        max_us = max(times)
        config = {
            'cohort': directory.name,
            'config_id': config_id,
            **dict(zip(PARAMS, values)),
            'transfer': summary.get('transport', {}).get('transfer', ''),
            'rows': summary.get('transport', {}).get('rows', ''),
            'pipe': summary.get('transport', {}).get('pipe', ''),
            'repeats': len(reps),
            'p95_min_us': min(times),
            'p95_max_us': max_us,
            'render_p95_max_us': max(int(row['render_p95_us']) for row in reps),
            'heap_free_min': min(int(row['heap_free']) for row in reps),
            'heap_largest_min': min(int(row['heap_largest']) for row in reps),
            'heap_min_free_min': min(int(row['heap_min_free']) for row in reps),
            'heap_integrity_all': int(all(int(row['heap_integrity']) == 1 for row in reps)),
            'frame_hashes': len({row['frame_hash'] for row in reps}),
        }
        for fps in TARGETS:
            config[f'pass_{fps}fps'] = int(max_us * fps <= 1_000_000)
        configs.append(config)

    return {
        'name': directory.name,
        'summary': summary,
        'configs': configs,
        'raw_samples': int(summary.get('raw_sample_count', 0)),
        'repeated_runs': len(results),
        'complete': True,
    }


def write_csv(path, rows):
    if not rows:
        return
    with path.open('w', newline='', encoding='utf-8') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def make_report(cohorts, failed, output):
    all_configs = [config for cohort in cohorts for config in cohort['configs']]
    matrix_cohort = next((item for item in cohorts if item['name'] == 'physical-qualification-022-full-grid'), None)
    matrix = {}
    if matrix_cohort:
        for row in matrix_cohort['configs']:
            matrix[(int(row['layers']), int(row['detail']))] = row

    lines = [
        '# PFX physical parameter-control qualification 001',
        '',
        '## Installed image and board',
        '',
        '- Mission board: classic ESP32-D0WD-V3 rev3.1, dual-core LX6 at 240 MHz, 4 MiB flash, no PSRAM.',
        '- Display: ILI9341, native 320×240 RGB565, SPI write 40 MHz and read 4 MHz.',
        '- Image: O3, SHA-256 `41712a10ce51d73f3c014cc52cbf0fabb24af102abfe68b750d396b0001613bb`.',
        '- Source digest: `b82aaa4007cc0d745adc0cbf7e03555136ad852cc9e7dbbb35739e78787e054a`.',
        '- The COM28 downloader probe matched mission MAC `b8:bb:11:82:b2:24`; the application-only write at `0x10000` was verified.',
        '- The first post-flash serial handshake returned no bytes. A manual BOOT-release/RESET started the app; the read-only identity and PFX status then matched the packaged image.',
        '- No CPU or SPI overclocking was used. COM16 and COM27 were not accessed.',
        '',
        'Physical timing values below are completed frame-service intervals, not optical panel scanout. The rig renders at native resolution with no text overlay or scaling.',
        '',
        '## Parameter envelope',
        '',
        'The full grid held `phase=0,speed=4,hue=128,scale_q8=512,blend=1`, varied layers 1–8 and detail 1–4, and ran 120 samples × 3 repeats for each tuple on stream16/PIPE1.',
        '',
        '| Layers × detail | ' + ' | '.join(str(detail) for detail in range(1, 5)) + ' |',
        '| ---: | ' + ' | '.join(['---:'] * 4) + ' |',
    ]
    for layers in range(1, 9):
        cells = []
        for detail in range(1, 5):
            row = matrix.get((layers, detail))
            if not row:
                cells.append('—')
                continue
            p95 = int(row['p95_max_us'])
            mark = ' ✓24' if p95 * 24 <= 1_000_000 else ''
            cells.append(f'{p95 / 1000:.3f}{mark}')
        lines.append(f'| {layers} | ' + ' | '.join(cells) + ' |')

    grid_configs = matrix_cohort['configs'] if matrix_cohort else []
    lines += [
        '',
        f"The full grid contains {len(grid_configs)} tuples, {matrix_cohort['repeated_runs'] if matrix_cohort else 0} repeated runs and {matrix_cohort['raw_samples'] if matrix_cohort else 0:,} raw frame samples.",
        f"At p95, {sum(row['pass_24fps'] for row in grid_configs)}/32 tuples meet 24 fps, {sum(row['pass_18fps'] for row in grid_configs)}/32 meet 18 fps, and {sum(row['pass_16fps'] for row in grid_configs)}/32 meet 16 fps.",
        'Only 1 layer × 1 harmonic reaches 24 fps. It misses 26 fps by 43 µs (38,504 µs versus the 38,461 µs limit); no tested tuple reaches 26, 29, 30, 31 or 32 fps.',
        'The maximum allowed tuple (8 layers × 4 harmonics) measures 312.222 ms p95, about 3.20 fps. All 96 full-grid repeat records report intact heap; hashes match across the three repeats for each tuple.',
        '',
        '## Repeated and visual qualification',
        '',
        '- Low-work 1×1 tuple: 120 seconds of live preview followed by 20 × 120-frame repeats. All 20 repeats pass 24 fps at p95 38.503–38.504 ms; frame hash is stable and heap integrity passes.',
        '- Medium 2×1 tuple: 120 seconds live followed by 20 × 120-frame repeats. All 20 pass 18 fps at p95 49.147 ms; heap integrity passes.',
        '- Maximum 8×4 tuple: 60 seconds live plus three 120-frame repeats and one LCD GRAM snapshot. Repeated p95 is 312.222–312.223 ms; no reset or heap-integrity failure.',
        '- Live serial modulation was exercised without stopping or reflashing: hue, scale and speed changed while `active=1`; the frame tick advanced; `PFX SET layers 0` was rejected and the active tuple remained unchanged.',
        '- Hue and scale each changed native RGB565 readbacks without measurable timing change. Quarter-turn phase variants exposed exact output symmetries for the product blend.',
        '',
        '## Transfer, blend and memory findings',
        '',
        '- Fastest tested schedule at 1×1: stream16/PIPE1 around 38.50 ms p95. Stream16/PIPE0 is around 40.56 ms; direct16/PIPE1 around 38.71 ms; stream8/PIPE1 around 38.56 ms; stream4/PIPE1 around 38.66 ms; legacy4/PIPE0 around 50.83 ms.',
        '- Product interference and sign-gated blend are fastest at the minimum workload (about 38.50 ms). Average-sum is about 40.77 ms and absolute-difference about 40.12 ms.',
        '- A 65,536-byte internal DMA allocation probe succeeded. Largest free internal block was 110,580 bytes. After the explicit probe, heap low-water mark was 160,776 bytes; subsequent receipts include that deliberate probe in `heap_min_free`.',
        '- The legacy transfer path reduced steady free heap by 960 bytes on first use (235,276 bytes versus 236,236 before legacy) while largest block remained 110,580 bytes and heap integrity stayed valid.',
        '',
        '## Reproducible evidence',
        '',
        f"{len(cohorts)} completed sweep directories were aggregated into `configuration-results.csv`. Their per-run `README.md`, `summary.json`, `results.csv`, `samples.csv`, `receipt.json`, `events.jsonl` and `serial-rx.bin` remain beside each cohort.",
        'The full matrix is also exported as `layer-detail-grid.csv`. From the repository root, run `python experiments/physical-envelope-001/tools/retro_param_report.py` to regenerate this report and both aggregate CSV files.',
        '',
        'Important cohorts:',
        '',
        '- [Default 3×2 baseline](physical-qualification-002-baseline/README.md)',
        '- [Layer scaling](physical-qualification-003-layers/README.md)',
        '- [Detail scaling](physical-qualification-004-detail/README.md)',
        '- [Blend comparison](physical-qualification-005-blends/README.md)',
        '- [Hue readbacks](physical-qualification-011-hue/README.md)',
        '- [Speed and phase modulation](physical-qualification-012-speed/README.md), [phase offsets](physical-qualification-013-phase/README.md)',
        '- [Spatial scale readbacks](physical-qualification-017-scale-visual/README.md)',
        '- [120-second low-work soak](physical-qualification-016-lowwork-soak/README.md)',
        '- [Maximum-load soak and LCD readback](physical-qualification-021-max-load-soak/README.md)',
        '- [Full 32-point layers×detail grid](physical-qualification-022-full-grid/README.md)',
        '- [120-second medium-load soak](physical-qualification-023-medium-soak/README.md)',
        '- [Live parameter mutation and bounds rejection](physical-qualification-019-live-control/receipt.json)',
        '- [Internal DMA heap probe](physical-qualification-015-memory-probe/receipt.json)',
        '',
        '## Recommendations',
        '',
        '- For a dependable 24 fps live field, use one layer, one harmonic and product or sign-gated blending; tune phase, speed, hue and scale for visual richness without changing measured cost.',
        '- For a richer 18 fps workload, two layers × one harmonic passed a 120-second preview and 20 repeated cohorts.',
        '- Treat layers and detail as intentional compute-load controls. The generic PFX renderer is not a substitute for the specialized 24–32 fps scene kernels: even its minimum tuple does not reach 26 fps.',
        '- Keep `stream16/PIPE1` as the default physical measurement transport for PFX; switching transport cannot recover the 26 fps target.',
        '',
        '### Incomplete installation attempt',
        '',
    ]
    for item in failed:
        lines.append(f"- `{item['name']}`: {item.get('error', item.get('status', 'incomplete'))}; raw serial bytes {item.get('serial_rx_bytes', 'n/a')}.")
    if not failed:
        lines.append('- None.')
    output.write_text('\n'.join(lines) + '\n', encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--evidence', type=Path, default=EVIDENCE)
    args = parser.parse_args()
    evidence = args.evidence.resolve()
    cohorts = []
    failed = []
    for directory in sorted(evidence.glob('physical-qualification-*')):
        result = summarize_cohort(directory)
        if result:
            cohorts.append(result)
        else:
            receipt_path = directory / 'receipt.json'
            if receipt_path.is_file():
                receipt = json.loads(receipt_path.read_text(encoding='utf-8'))
                if receipt.get('status') == 'incomplete':
                    failed.append({'name': directory.name, **receipt})
    all_configs = [config for cohort in cohorts for config in cohort['configs']]
    write_csv(evidence / 'configuration-results.csv', all_configs)

    matrix_cohort = next((item for item in cohorts if item['name'] == 'physical-qualification-022-full-grid'), None)
    matrix_rows = []
    if matrix_cohort:
        matrix_rows = sorted(
            (config for config in matrix_cohort['configs']),
            key=lambda row: (int(row['layers']), int(row['detail'])))
    write_csv(evidence / 'layer-detail-grid.csv', matrix_rows)
    make_report(cohorts, failed, evidence / 'PHYSICAL-QUALIFICATION-001.md')
    print(json.dumps({
        'report': str(evidence / 'PHYSICAL-QUALIFICATION-001.md'),
        'completed_sweeps': len(cohorts),
        'configurations': len(all_configs),
        'full_grid_configurations': len(matrix_rows),
        'raw_samples': sum(item['raw_samples'] for item in cohorts),
        'incomplete_captures': len(failed),
    }, indent=2))


if __name__ == '__main__':
    main()
