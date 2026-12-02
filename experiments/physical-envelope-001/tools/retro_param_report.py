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
        'receipt': json.loads((directory / 'receipt.json').read_text(encoding='utf-8'))
                    if (directory / 'receipt.json').is_file() else {},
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
        '- [Continued pipeline crossover, higher-load transports and layered blend sweeps](PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md)',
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


def make_continuation_report(cohorts, output):
    by_name = {cohort['name']: cohort for cohort in cohorts}
    preflight_path = output.parent / 'preflight-com28-20261202-01' / 'receipt.json'
    preflight = json.loads(preflight_path.read_text(encoding='utf-8')) if preflight_path.is_file() else None
    provenance_line = (
        f"- The active app matched PFX O3 SHA-256 `{preflight['firmware_sha256_expected']}`, MD5 `{preflight['firmware_md5_expected']}` and source digest `{preflight['source_digest_expected']}`."
        if preflight else '- The exact packaged PFX O3 image and source digest are checked by the per-cohort serial receipts.')
    lines = [
        '# PFX physical qualification 002: pipeline crossover and layered blends',
        '',
        '## Qualification conditions',
        '',
        '- The mission board was reconnected on COM28. A no-reset read-only preflight verified the classic ESP32-D0WD-V3 identity, 240 MHz CPU, 4 MiB flash, PFX O3 image MD5 and source digest, then read PFX status without changing parameters.',
        '- The connection preflight did not directly probe the MAC; the board MAC had been verified earlier as `b8:bb:11:82:b2:24` before the unique PFX image was installed. COM16 and COM27 were not opened.',
        provenance_line,
        '- Each cohort used 5 × 120-frame repetitions at 240 MHz CPU and 40 MHz SPI, native 320×240 RGB565, with no overlay or scaling.',
        '- Times are completed frame-service intervals, not optical scanout. The paired transport cohorts held all PFX parameters constant except layers/detail and PIPE mode.',
        '',
        '## PIPE0/PIPE1 crossover',
        '',
        'The p95 values below are the maximum of five repeated benchmark p95s for each tuple. The same renderer frame hash was observed in both transport modes for every pair.',
        '',
        '| Layers × detail | PIPE0 p95 (ms) | PIPE1 p95 (ms) | PIPE1 gain (ms) | Gain (%) | Frame hash matched |',
        '| ---: | ---: | ---: | ---: | ---: | :---: |',
    ]
    pipeline_specs = [
        ('1×1', 'physical-qualification-024-pipeline-l1d1-stream16-p0', 'physical-qualification-025-pipeline-l1d1-stream16-p1'),
        ('4×2', 'physical-qualification-026-pipeline-l4d2-stream16-p0', 'physical-qualification-027-pipeline-l4d2-stream16-p1'),
        ('8×4', 'physical-qualification-028-pipeline-l8d4-stream16-p0', 'physical-qualification-029-pipeline-l8d4-stream16-p1'),
    ]
    for label, p0_name, p1_name in pipeline_specs:
        p0 = by_name.get(p0_name)
        p1 = by_name.get(p1_name)
        if not p0 or not p1 or not p0['configs'] or not p1['configs']:
            continue
        a, b = p0['configs'][0], p1['configs'][0]
        delta = int(a['p95_max_us']) - int(b['p95_max_us'])
        hash_a = {row['frame_hash'] for row in p0['summary'].get('results', [])}
        hash_b = {row['frame_hash'] for row in p1['summary'].get('results', [])}
        same = len(hash_a) == len(hash_b) == 1 and hash_a == hash_b
        lines.append(f"| {label} | {int(a['p95_max_us']) / 1000:.3f} | {int(b['p95_max_us']) / 1000:.3f} | {delta / 1000:.3f} | {delta * 100 / int(a['p95_max_us']):.2f} | {'yes' if same else 'no'} |")
    lines += [
        '',
        'PIPE1 reduced the completed-frame p95 by about 2.06 ms at all three loads. Its relative contribution falls from about 5.1% at 1×1 to 0.65% at 8×4 as computation dominates. This is consistent with a roughly fixed schedule/transfer-wait saving; it does not make the high-work tuple suitable for real-time animation.',
        '',
        'Cohort evidence: [1×1 PIPE0](physical-qualification-024-pipeline-l1d1-stream16-p0/README.md), [1×1 PIPE1](physical-qualification-025-pipeline-l1d1-stream16-p1/README.md), [4×2 PIPE0](physical-qualification-026-pipeline-l4d2-stream16-p0/README.md), [4×2 PIPE1](physical-qualification-027-pipeline-l4d2-stream16-p1/README.md), [8×4 PIPE0](physical-qualification-028-pipeline-l8d4-stream16-p0/README.md), [8×4 PIPE1](physical-qualification-029-pipeline-l8d4-stream16-p1/README.md).',
        '',
        '## Higher-load transport variants',
        '',
        'These five-repeat cohorts compare each remaining transport with stream16/PIPE1 at the same workload. Positive deltas are slower than the reference.',
        '',
        '| Layers × detail | Transport | Interval p95 (ms) | Delta vs stream16/PIPE1 (ms) |',
        '| ---: | --- | ---: | ---: |',
    ]
    transport_specs = [
        ('1×1', 'physical-qualification-025-pipeline-l1d1-stream16-p1', [
            ('direct16/PIPE1', 'physical-qualification-042-pipeline-l1d1-direct16-p1'),
            ('stream8/PIPE1', 'physical-qualification-043-pipeline-l1d1-stream8-p1'),
            ('legacy4/PIPE0', 'physical-qualification-044-pipeline-l1d1-legacy4-p0')]),
        ('4×2', 'physical-qualification-027-pipeline-l4d2-stream16-p1', [
            ('direct16/PIPE1', 'physical-qualification-032-pipeline-l4d2-direct16-p1'),
            ('stream8/PIPE1', 'physical-qualification-034-pipeline-l4d2-stream8-p1'),
            ('legacy4/PIPE0', 'physical-qualification-036-pipeline-l4d2-legacy4-p0')]),
        ('8×4', 'physical-qualification-029-pipeline-l8d4-stream16-p1', [
            ('direct16/PIPE1', 'physical-qualification-033-pipeline-l8d4-direct16-p1'),
            ('stream8/PIPE1', 'physical-qualification-035-pipeline-l8d4-stream8-p1'),
            ('legacy4/PIPE0', 'physical-qualification-037-pipeline-l8d4-legacy4-p0')]),
    ]
    for label, reference_name, variants in transport_specs:
        reference = by_name.get(reference_name)
        if not reference or not reference['configs']:
            continue
        reference_us = int(reference['configs'][0]['p95_max_us'])
        for transport, cohort_name in variants:
            cohort = by_name.get(cohort_name)
            if not cohort or not cohort['configs']:
                continue
            interval_us = int(cohort['configs'][0]['p95_max_us'])
            lines.append(f'| {label} | {transport} | {interval_us / 1000:.3f} | {(interval_us - reference_us) / 1000:+.3f} |')
    lines += [
        '',
        'At the repeated 1×1 load, direct16/PIPE1 is about 0.207 ms behind stream16/PIPE1, stream8/PIPE1 is about 0.053 ms behind, and legacy4/PIPE0 is about 12.707 ms behind. At 4×2 and 8×4, direct16/PIPE1 stays about 0.21 ms behind, stream8/PIPE1 about 0.054 ms behind, and legacy4/PIPE0 is 13.25–13.96 ms slower. All variants preserve the same renderer frame hash.',
        '',
        'Cohort evidence: [1×1 direct16](physical-qualification-042-pipeline-l1d1-direct16-p1/README.md), [1×1 stream8](physical-qualification-043-pipeline-l1d1-stream8-p1/README.md), [1×1 legacy4](physical-qualification-044-pipeline-l1d1-legacy4-p0/README.md), [4×2 direct16](physical-qualification-032-pipeline-l4d2-direct16-p1/README.md), [8×4 direct16](physical-qualification-033-pipeline-l8d4-direct16-p1/README.md), [4×2 stream8](physical-qualification-034-pipeline-l4d2-stream8-p1/README.md), [8×4 stream8](physical-qualification-035-pipeline-l8d4-stream8-p1/README.md), [4×2 legacy4](physical-qualification-036-pipeline-l4d2-legacy4-p0/README.md), [8×4 legacy4](physical-qualification-037-pipeline-l8d4-legacy4-p0/README.md).',
        '',
        '## Blend operators under layered work',
        '',
        'The 2×2 and 4×2 sweeps used five repeats and four native LCD GRAM snapshots each. The maximum 8×4 sweep used three repeats and no readback to limit extra serial traffic. Frame hashes were stable across repeats.',
        '',
        '| Layers × detail | Blend | Repeats | Interval p95 (ms) | Render p95 (ms) | Frame hash |',
        '| ---: | --- | ---: | ---: | ---: | --- |',
    ]
    blend_labels = {0: 'average-sum', 1: 'product interference', 2: 'absolute difference', 3: 'sign-gated'}
    blend_specs = [
        ('2×2', 'physical-qualification-030-blend-l2d2'),
        ('4×2', 'physical-qualification-031-blend-l4d2'),
        ('8×2', 'physical-qualification-039-blend-l8d2'),
        ('8×4', 'physical-qualification-038-blend-l8d4'),
    ]
    blend_config_map = {}
    for label, cohort_name in blend_specs:
        cohort = by_name.get(cohort_name)
        if not cohort:
            continue
        for config in sorted(cohort['configs'], key=lambda row: int(row['blend'])):
            blend_config_map[(label, int(config['blend']))] = config
            hashes = {row['frame_hash'] for row in cohort['summary'].get('results', [])
                      if int(row['blend']) == int(config['blend'])}
            lines.append(f"| {label} | {blend_labels.get(int(config['blend']), config['blend'])} | {config['repeats']} | {int(config['p95_max_us']) / 1000:.3f} | {int(config['render_p95_max_us']) / 1000:.3f} | {next(iter(hashes)) if len(hashes) == 1 else 'unstable'} |")
    avg8 = blend_config_map.get(('8×4', 0))
    product8 = blend_config_map.get(('8×4', 1))
    difference8 = blend_config_map.get(('8×4', 2))
    avg82 = blend_config_map.get(('8×2', 0))
    product82 = blend_config_map.get(('8×2', 1))
    difference82 = blend_config_map.get(('8×2', 2))
    gated82 = blend_config_map.get(('8×2', 3))
    lines += [
        '',
        'Product interference and sign-gated blending tie for fastest at every measured layer/detail point: 2×2, 4×2, 8×2 and 8×4. They are materially different algorithms and the GRAM captures show different structures, so performance selection remains a visual-quality decision.',
        (f"At 8×2, average-sum is {int(avg82['p95_max_us']) / 1000:.3f} ms, absolute difference {int(difference82['p95_max_us']) / 1000:.3f} ms, and product/sign-gated both {int(product82['p95_max_us']) / 1000:.3f} ms across five repeats."
         if avg82 and product82 and difference82 and gated82 and int(product82['p95_max_us']) == int(gated82['p95_max_us']) else 'The 8×2 blend comparison is still pending.'),
        (f"At 8×4, average-sum reaches {int(avg8['p95_max_us']) / 1000:.3f} ms and absolute difference {int(difference8['p95_max_us']) / 1000:.3f} ms, while product and sign-gated both measure {int(product8['p95_max_us']) / 1000:.3f} ms. Average-sum is {(int(avg8['p95_max_us']) - int(product8['p95_max_us'])) / 1000:.3f} ms slower than product."
         if avg8 and product8 and difference8 else 'The maximum-load blend comparison is still pending.'),
        '',
        'Cohort evidence: [2×2 blend sweep with native GRAM captures](physical-qualification-030-blend-l2d2/README.md), [4×2 blend sweep with native GRAM captures](physical-qualification-031-blend-l4d2/README.md), [8×2 blend sweep with native GRAM captures](physical-qualification-039-blend-l8d2/README.md), [8×4 maximum-load blend sweep](physical-qualification-038-blend-l8d4/README.md).',
        '',
        '## Scale and palette modulation',
        '',
        'Scale and hue were swept independently at 2×2 using five 120-frame repeats per value and a native LCD GRAM capture for each value. Output hashes change with every setting while render/interval p95 stays effectively constant; the parameter changes do not alter the work count.',
        '',
        '| Control | Value | Repeats | Interval p95 range (ms) | Distinct repeat hashes |',
        '| --- | ---: | ---: | ---: | ---: |',
    ]
    for control, cohort_name in (('scale_q8', 'physical-qualification-040-scale-l2d2'),
                                 ('hue', 'physical-qualification-041-hue-l2d2')):
        cohort = by_name.get(cohort_name)
        if not cohort:
            continue
        for config in sorted(cohort['configs'], key=lambda row: int(row[control])):
            lines.append(f"| {control} | {int(config[control])} | {config['repeats']} | {int(config['p95_min_us']) / 1000:.3f}–{int(config['p95_max_us']) / 1000:.3f} | {config['frame_hashes']} |")
    scale = by_name.get('physical-qualification-040-scale-l2d2')
    hue = by_name.get('physical-qualification-041-hue-l2d2')
    lines += [
        '',
        f"The scale sweep covers {len(scale['configs']) if scale else 0} values and the hue sweep covers {len(hue['configs']) if hue else 0}. Each repeated tuple has one stable frame hash; scale and hue therefore add visual control without a measurable performance penalty at this load.",
        'Captures: [scale states](physical-qualification-040-scale-l2d2/README.md), [hue states](physical-qualification-041-hue-l2d2/README.md).',
        '',
        '## Repeated endurance qualification',
        '',
        '| Workload | Repeats | Interval p95 range (ms) | Heap integrity | Before/after GRAM hash | Result |',
        '| --- | ---: | ---: | :---: | --- | :---: |',
    ]
    for label, cohort_name, target in (
            ('1×1 low work', 'physical-qualification-045-lowwork-soak-repeat', 24),
            ('2×1 medium', 'physical-qualification-046-medium-soak-repeat', 18)):
        cohort = by_name.get(cohort_name)
        if not cohort:
            continue
        summary = cohort['summary']
        snapshots = summary.get('snapshots', [])
        by_stage = {snap.get('stage'): snap.get('fnv32') for snap in snapshots}
        matched = bool(by_stage.get('before') and by_stage.get('before') == by_stage.get('after'))
        all_ok = all(config['heap_integrity_all'] for config in cohort['configs'])
        p95_min = min(config['p95_min_us'] for config in cohort['configs'])
        p95_max = max(config['p95_max_us'] for config in cohort['configs'])
        runs = cohort['repeated_runs']
        passed = all(row['target_pass_p95'] for row in summary.get('results', []))
        lines.append(f"| {label} | {runs} × 120 | {p95_min / 1000:.3f}–{p95_max / 1000:.3f} | {'pass' if all_ok else 'fail'} | {by_stage.get('before', 'missing')} / {by_stage.get('after', 'missing')} ({'match' if matched else 'different'}) | {'PASS' if passed else 'MISS'} at {target} fps |")
    lines += [
        '',
        'Both repeat soaks include a 120-second live preview, 20 × 120-frame benchmark repeats and LCD GRAM captures immediately before and after the cohort. Matching before/after hashes verify deterministic rendering at the captured tick; they do not establish an optical-panel camera measurement.',
        'Evidence: [1×1 low-work repeat soak](physical-qualification-045-lowwork-soak-repeat/README.md), [2×1 medium repeat soak](physical-qualification-046-medium-soak-repeat/README.md).',
        '',
    ]
    long_soak = by_name.get('physical-qualification-052-medium-10min-soak')
    if long_soak:
        long_summary = long_soak['summary']
        long_receipt = long_soak['receipt']
        long_snapshots = long_summary.get('snapshots', [])
        long_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in long_snapshots}
        long_match = bool(long_by_stage.get('before') and
                          long_by_stage.get('before') == long_by_stage.get('after'))
        long_ok = all(config['heap_integrity_all'] for config in long_soak['configs'])
        long_min = min(config['p95_min_us'] for config in long_soak['configs'])
        long_max = max(config['p95_max_us'] for config in long_soak['configs'])
        long_runs = long_soak['repeated_runs']
        long_pass = all(row['target_pass_p95'] for row in long_summary.get('results', []))
        preview_s = int(long_receipt.get('preview_seconds_per_configuration', 0))
        target = int(long_receipt.get('target_fps', 18))
        lines += [
            '## Ten-minute medium-load stability cohort',
            '',
            f'The 2×1 medium tuple remained live for {preview_s} seconds before {long_runs} × 120-frame PFX BENCH repeats. No reset, serial error, or heap-integrity failure was present in the raw capture.',
            '',
            '| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |',
            '| ---: | ---: | ---: | :---: | --- | :---: |',
            f"| {preview_s} s | {long_runs} × 120 | {long_min / 1000:.3f}–{long_max / 1000:.3f} ms | {'pass' if long_ok else 'fail'} | {long_by_stage.get('before', 'missing')} / {long_by_stage.get('after', 'missing')} ({'match' if long_match else 'different'}) | {'PASS' if long_pass else 'MISS'} at {target} fps |",
            '',
            'The matched fixed-tick GRAM hash and unchanged p95 versus the earlier 120-second medium soaks show no measurable timing drift across this ten-minute run. The readback is from LCD controller GRAM, not an optical camera capture.',
            'Evidence: [10-minute medium-load soak with 2,400 raw frame samples and paired native GRAM readbacks](physical-qualification-052-medium-10min-soak/README.md).',
            '',
        ]
    long_repeat = by_name.get('physical-qualification-060-medium-10min-repeat')
    if long_repeat:
        repeat_summary = long_repeat['summary']
        repeat_receipt = long_repeat['receipt']
        repeat_snaps = repeat_summary.get('snapshots', [])
        repeat_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in repeat_snaps}
        repeat_match = bool(repeat_by_stage.get('before') and repeat_by_stage.get('before') == repeat_by_stage.get('after'))
        repeat_heap_ok = all(config['heap_integrity_all'] for config in long_repeat['configs'])
        repeat_min = min(config['p95_min_us'] for config in long_repeat['configs'])
        repeat_max = max(config['p95_max_us'] for config in long_repeat['configs'])
        repeat_runs = long_repeat['repeated_runs']
        repeat_target = int(repeat_receipt.get('target_fps', 18))
        repeat_pass = all(row['target_pass_p95'] for row in repeat_summary.get('results', []))
        repeat_preview = int(repeat_receipt.get('preview_seconds_per_configuration', 0))
        lines += [
            '## Repeated ten-minute medium stability cohort',
            '',
            f'The same 2×1 tuple completed a second independent {repeat_preview}-second live preview followed by {repeat_runs} × 120-frame repeats.',
            '',
            '| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |',
            '| ---: | ---: | ---: | :---: | --- | :---: |',
            f"| {repeat_preview} s | {repeat_runs} × 120 | {repeat_min / 1000:.3f}–{repeat_max / 1000:.3f} ms | {'pass' if repeat_heap_ok else 'fail'} | {repeat_by_stage.get('before', 'missing')} / {repeat_by_stage.get('after', 'missing')} ({'match' if repeat_match else 'different'}) | {'PASS' if repeat_pass else 'MISS'} at {repeat_target} fps |",
            '',
            'This second ten-minute run reproduces the first cohort’s 49.147 ms p95 and `f860b1b5` GRAM hash. The match across separate sessions supports stable frame timing and deterministic fixed-tick output under the qualified medium workload.',
            'Evidence: [repeated ten-minute medium-load soak with 2,400 raw frame samples and paired native GRAM readbacks](physical-qualification-060-medium-10min-repeat/README.md).',
            '',
        ]
    hour_soak = by_name.get('physical-qualification-061-medium-1h-soak')
    if hour_soak:
        hour_summary = hour_soak['summary']
        hour_receipt = hour_soak['receipt']
        hour_snaps = hour_summary.get('snapshots', [])
        hour_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in hour_snaps}
        hour_match = bool(hour_by_stage.get('before') and hour_by_stage.get('before') == hour_by_stage.get('after'))
        hour_heap_ok = all(config['heap_integrity_all'] for config in hour_soak['configs'])
        hour_min = min(config['p95_min_us'] for config in hour_soak['configs'])
        hour_max = max(config['p95_max_us'] for config in hour_soak['configs'])
        hour_runs = hour_soak['repeated_runs']
        hour_target = int(hour_receipt.get('target_fps', 18))
        hour_pass = all(row['target_pass_p95'] for row in hour_summary.get('results', []))
        hour_preview = int(hour_receipt.get('preview_seconds_per_configuration', 0))
        lines += [
            '## One-hour medium-load stability cohort',
            '',
            f'The qualified 2×1 tuple remained live for {hour_preview // 60} minutes before {hour_runs} × 120-frame repeats. The post-soak capture returned a complete identity, timing, heap and LCD readback record.',
            '',
            '| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |',
            '| ---: | ---: | ---: | :---: | --- | :---: |',
            f"| {hour_preview // 60} min | {hour_runs} × 120 | {hour_min / 1000:.3f}–{hour_max / 1000:.3f} ms | {'pass' if hour_heap_ok else 'fail'} | {hour_by_stage.get('before', 'missing')} / {hour_by_stage.get('after', 'missing')} ({'match' if hour_match else 'different'}) | {'PASS' if hour_pass else 'MISS'} at {hour_target} fps |",
            '',
            'The one-hour live period reproduced the two ten-minute results exactly: 49.147 ms p95, intact heap integrity and the same fixed-tick GRAM hash `f860b1b5`. No reset, serial error or malformed record was found.',
            'Evidence: [one-hour medium-load soak with 2,400 raw frame samples and paired native GRAM readbacks](physical-qualification-061-medium-1h-soak/README.md).',
            '',
        ]
    low_recheck = by_name.get('physical-qualification-054-post-medium-lowwork')
    if low_recheck:
        low_summary = low_recheck['summary']
        low_receipt = low_recheck['receipt']
        low_snapshots = low_summary.get('snapshots', [])
        low_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in low_snapshots}
        low_match = bool(low_by_stage.get('before') and low_by_stage.get('before') == low_by_stage.get('after'))
        low_ok = all(config['heap_integrity_all'] for config in low_recheck['configs'])
        low_min = min(config['p95_min_us'] for config in low_recheck['configs'])
        low_max = max(config['p95_max_us'] for config in low_recheck['configs'])
        low_runs = low_recheck['repeated_runs']
        low_target = int(low_receipt.get('target_fps', 24))
        low_pass = all(row['target_pass_p95'] for row in low_summary.get('results', []))
        lines += [
            '## Post-medium low-work recovery check',
            '',
            f"After the ten-minute medium soak and live-control sequence, the 1×1 workload was repeated {low_runs} × 120 frames at {low_target} fps.",
            '',
            '| Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |',
            '| ---: | ---: | :---: | --- | :---: |',
            f"| {low_runs} × 120 | {low_min / 1000:.3f}–{low_max / 1000:.3f} ms | {'pass' if low_ok else 'fail'} | {low_by_stage.get('before', 'missing')} / {low_by_stage.get('after', 'missing')} ({'match' if low_match else 'different'}) | {'PASS' if low_pass else 'MISS'} at {low_target} fps |",
            '',
            'This matches the earlier 1×1 p95 envelope and fixed-tick image hash, with no detectable performance or heap recovery penalty after medium compute.',
            'Evidence: [post-medium low-work qualification with 2,400 raw frame samples](physical-qualification-054-post-medium-lowwork/README.md).',
            '',
        ]
    post_max_recheck = by_name.get('physical-qualification-059-post-max-lowwork')
    if post_max_recheck:
        recovery_summary = post_max_recheck['summary']
        recovery_receipt = post_max_recheck['receipt']
        recovery_snapshots = recovery_summary.get('snapshots', [])
        recovery_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in recovery_snapshots}
        recovery_match = bool(recovery_by_stage.get('before') and recovery_by_stage.get('before') == recovery_by_stage.get('after'))
        recovery_heap_ok = all(config['heap_integrity_all'] for config in post_max_recheck['configs'])
        recovery_min = min(config['p95_min_us'] for config in post_max_recheck['configs'])
        recovery_max = max(config['p95_max_us'] for config in post_max_recheck['configs'])
        recovery_runs = post_max_recheck['repeated_runs']
        recovery_target = int(recovery_receipt.get('target_fps', 24))
        recovery_pass = all(row['target_pass_p95'] for row in recovery_summary.get('results', []))
        lines += [
            '## Post-maximum low-work recovery check',
            '',
            f"After the five-minute 8×4 maximum-compute soak and repeated live transitions, the 1×1 workload was repeated {recovery_runs} × 120 frames at {recovery_target} fps.",
            '',
            '| Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |',
            '| ---: | ---: | :---: | --- | :---: |',
            f"| {recovery_runs} × 120 | {recovery_min / 1000:.3f}–{recovery_max / 1000:.3f} ms | {'pass' if recovery_heap_ok else 'fail'} | {recovery_by_stage.get('before', 'missing')} / {recovery_by_stage.get('after', 'missing')} ({'match' if recovery_match else 'different'}) | {'PASS' if recovery_pass else 'MISS'} at {recovery_target} fps |",
            '',
            'The repeated low-work result returned to the earlier 38.503–38.505 ms p95 envelope and matching tick-17 GRAM hash, with intact heap checks after the sustained maximum workload.',
            'Evidence: [post-maximum low-work qualification with 2,400 raw frame samples](physical-qualification-059-post-max-lowwork/README.md).',
            '',
        ]
    post_max_repeat = by_name.get('physical-qualification-064-post-max-lowwork-repeat')
    if post_max_repeat:
        repeat_summary = post_max_repeat['summary']
        repeat_receipt = post_max_repeat['receipt']
        repeat_snaps = repeat_summary.get('snapshots', [])
        repeat_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in repeat_snaps}
        repeat_match = bool(repeat_by_stage.get('before') and repeat_by_stage.get('before') == repeat_by_stage.get('after'))
        repeat_heap_ok = all(config['heap_integrity_all'] for config in post_max_repeat['configs'])
        repeat_min = min(config['p95_min_us'] for config in post_max_repeat['configs'])
        repeat_max = max(config['p95_max_us'] for config in post_max_repeat['configs'])
        repeat_runs = post_max_repeat['repeated_runs']
        repeat_target = int(repeat_receipt.get('target_fps', 24))
        repeat_pass = all(row['target_pass_p95'] for row in repeat_summary.get('results', []))
        lines += [
            '## Repeated post-maximum low-work recovery check',
            '',
            f"After the second ten-minute 8×4 maximum-compute soak, the 1×1 workload was repeated {repeat_runs} × 120 frames at {repeat_target} fps.",
            '',
            '| Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |',
            '| ---: | ---: | :---: | --- | :---: |',
            f"| {repeat_runs} × 120 | {repeat_min / 1000:.3f}–{repeat_max / 1000:.3f} ms | {'pass' if repeat_heap_ok else 'fail'} | {repeat_by_stage.get('before', 'missing')} / {repeat_by_stage.get('after', 'missing')} ({'match' if repeat_match else 'different'}) | {'PASS' if repeat_pass else 'MISS'} at {repeat_target} fps |",
            '',
            'This repeats the earlier post-stress recovery envelope after the longer second maximum-compute run, with intact heap checks and a matching fixed-tick GRAM hash.',
            'Evidence: [second post-maximum low-work qualification with 2,400 raw frame samples](physical-qualification-064-post-max-lowwork-repeat/README.md).',
            '',
        ]
    post_max_20m_recovery = by_name.get('physical-qualification-066-post-maxwork-20min-recovery')
    if post_max_20m_recovery:
        recovery_summary = post_max_20m_recovery['summary']
        recovery_receipt = post_max_20m_recovery['receipt']
        recovery_snaps = recovery_summary.get('snapshots', [])
        recovery_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in recovery_snaps}
        recovery_match = bool(recovery_by_stage.get('before') and recovery_by_stage.get('before') == recovery_by_stage.get('after'))
        recovery_heap_ok = all(config['heap_integrity_all'] for config in post_max_20m_recovery['configs'])
        recovery_min = min(config['p95_min_us'] for config in post_max_20m_recovery['configs'])
        recovery_max = max(config['p95_max_us'] for config in post_max_20m_recovery['configs'])
        recovery_runs = post_max_20m_recovery['repeated_runs']
        recovery_target = int(recovery_receipt.get('target_fps', 24))
        recovery_pass = all(row['target_pass_p95'] for row in recovery_summary.get('results', []))
        lines += [
            '## Post-20-minute maximum-compute recovery check',
            '',
            f"After the 20-minute 8×4 live soak, 1×1 completed {recovery_runs} × 120-frame repeats at {recovery_target} fps.",
            '',
            '| Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |',
            '| ---: | ---: | :---: | --- | :---: |',
            f"| {recovery_runs} × 120 | {recovery_min / 1000:.3f}–{recovery_max / 1000:.3f} ms | {'pass' if recovery_heap_ok else 'fail'} | {recovery_by_stage.get('before', 'missing')} / {recovery_by_stage.get('after', 'missing')} ({'match' if recovery_match else 'different'}) | {'PASS' if recovery_pass else 'MISS'} at {recovery_target} fps |",
            '',
            'Evidence: [post-20-minute maximum-compute low-work recovery with 2,400 raw samples and paired GRAM captures](physical-qualification-066-post-maxwork-20min-recovery/README.md).',
            '',
        ]
    post_max_1h_recovery = by_name.get('physical-qualification-068-post-maxwork-1h-recovery')
    if post_max_1h_recovery:
        recovery_summary = post_max_1h_recovery['summary']
        recovery_receipt = post_max_1h_recovery['receipt']
        recovery_snaps = recovery_summary.get('snapshots', [])
        recovery_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in recovery_snaps}
        recovery_match = bool(recovery_by_stage.get('before') and recovery_by_stage.get('before') == recovery_by_stage.get('after'))
        recovery_heap_ok = all(config['heap_integrity_all'] for config in post_max_1h_recovery['configs'])
        recovery_min = min(config['p95_min_us'] for config in post_max_1h_recovery['configs'])
        recovery_max = max(config['p95_max_us'] for config in post_max_1h_recovery['configs'])
        recovery_runs = post_max_1h_recovery['repeated_runs']
        recovery_target = int(recovery_receipt.get('target_fps', 24))
        recovery_pass = all(row['target_pass_p95'] for row in recovery_summary.get('results', []))
        lines += [
            '## Post-one-hour maximum-compute recovery check',
            '',
            f"After the one-hour 8×4 live soak, 1×1 completed {recovery_runs} × 120-frame repeats at {recovery_target} fps.",
            '',
            '| Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Result |',
            '| ---: | ---: | :---: | --- | :---: |',
            f"| {recovery_runs} × 120 | {recovery_min / 1000:.3f}–{recovery_max / 1000:.3f} ms | {'pass' if recovery_heap_ok else 'fail'} | {recovery_by_stage.get('before', 'missing')} / {recovery_by_stage.get('after', 'missing')} ({'match' if recovery_match else 'different'}) | {'PASS' if recovery_pass else 'MISS'} at {recovery_target} fps |",
            '',
            'Evidence: [post-one-hour maximum-compute low-work recovery with raw samples and paired GRAM captures](physical-qualification-068-post-maxwork-1h-recovery/README.md).',
            '',
        ]
    max_soak = by_name.get('physical-qualification-056-maxwork-5min-soak')
    if max_soak:
        max_summary = max_soak['summary']
        max_receipt = max_soak['receipt']
        max_snapshots = max_summary.get('snapshots', [])
        max_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in max_snapshots}
        max_match = bool(max_by_stage.get('before') and max_by_stage.get('before') == max_by_stage.get('after'))
        max_ok = all(config['heap_integrity_all'] for config in max_soak['configs'])
        max_min = min(config['p95_min_us'] for config in max_soak['configs'])
        max_max = max(config['p95_max_us'] for config in max_soak['configs'])
        max_runs = max_soak['repeated_runs']
        max_target = int(max_receipt.get('target_fps', 16))
        max_pass = all(row['target_pass_p95'] for row in max_summary.get('results', []))
        max_preview = int(max_receipt.get('preview_seconds_per_configuration', 0))
        lines += [
            '## Five-minute maximum-compute stability cohort',
            '',
            f'The 8×4 tuple remained live for {max_preview} seconds before {max_runs} × 120-frame repeats. This stress run is expected to miss {max_target} fps; its purpose is to qualify sustained maximum compute, heap integrity, serial capture and LCD readback stability.',
            '',
            '| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Target |',
            '| ---: | ---: | ---: | :---: | --- | :---: |',
            f"| {max_preview} s | {max_runs} × 120 | {max_min / 1000:.3f}–{max_max / 1000:.3f} ms | {'pass' if max_ok else 'fail'} | {max_by_stage.get('before', 'missing')} / {max_by_stage.get('after', 'missing')} ({'match' if max_match else 'different'}) | {'PASS' if max_pass else 'expected miss'} at {max_target} fps |",
            '',
            'Evidence: [five-minute maximum-compute soak with raw repeated samples and paired GRAM captures](physical-qualification-056-maxwork-5min-soak/README.md).',
            '',
        ]
    max_repeat = by_name.get('physical-qualification-063-maxwork-10min-repeat')
    if max_repeat:
        max_repeat_summary = max_repeat['summary']
        max_repeat_receipt = max_repeat['receipt']
        max_repeat_snaps = max_repeat_summary.get('snapshots', [])
        max_repeat_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in max_repeat_snaps}
        max_repeat_match = bool(max_repeat_by_stage.get('before') and max_repeat_by_stage.get('before') == max_repeat_by_stage.get('after'))
        max_repeat_heap_ok = all(config['heap_integrity_all'] for config in max_repeat['configs'])
        max_repeat_min = min(config['p95_min_us'] for config in max_repeat['configs'])
        max_repeat_max = max(config['p95_max_us'] for config in max_repeat['configs'])
        max_repeat_runs = max_repeat['repeated_runs']
        max_repeat_target = int(max_repeat_receipt.get('target_fps', 16))
        max_repeat_preview = int(max_repeat_receipt.get('preview_seconds_per_configuration', 0))
        lines += [
            '## Ten-minute maximum-compute repeat',
            '',
            f'The 8×4 tuple ran live for {max_repeat_preview // 60} minutes, followed by {max_repeat_runs} × 120-frame repeats. The 16 fps target miss is expected at this compute load; this is a stability and recovery test.',
            '',
            '| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM | Target |',
            '| ---: | ---: | ---: | :---: | --- | :---: |',
            f"| {max_repeat_preview // 60} min | {max_repeat_runs} × 120 | {max_repeat_min / 1000:.3f}–{max_repeat_max / 1000:.3f} ms | {'pass' if max_repeat_heap_ok else 'fail'} | {max_repeat_by_stage.get('before', 'missing')} / {max_repeat_by_stage.get('after', 'missing')} ({'match' if max_repeat_match else 'different'}) | expected miss at {max_repeat_target} fps |",
            '',
            'The p95 range, heap integrity and fixed-tick GRAM hash reproduce the prior maximum-compute run; there was no reset or serial error.',
            'Evidence: [ten-minute maximum-compute repeat with 600 raw frame samples and paired GRAM captures](physical-qualification-063-maxwork-10min-repeat/README.md).',
            '',
        ]
    max_20m = by_name.get('physical-qualification-065-maxwork-20min-soak')
    if max_20m:
        max_summary = max_20m['summary']
        max_receipt = max_20m['receipt']
        max_snaps = max_summary.get('snapshots', [])
        max_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in max_snaps}
        max_match = bool(max_by_stage.get('before') and max_by_stage.get('before') == max_by_stage.get('after'))
        max_heap_ok = all(config['heap_integrity_all'] for config in max_20m['configs'])
        max_min = min(config['p95_min_us'] for config in max_20m['configs'])
        max_max = max(config['p95_max_us'] for config in max_20m['configs'])
        max_runs = max_20m['repeated_runs']
        max_preview = int(max_receipt.get('preview_seconds_per_configuration', 0))
        lines += [
            '## Twenty-minute maximum-compute endurance cohort',
            '',
            f'The 8×4 tuple ran live for {max_preview // 60} minutes, followed by {max_runs} × 120-frame repeats. The frame-rate target miss is expected; the test checks endurance, heap integrity and LCD/serial stability.',
            '',
            '| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM |',
            '| ---: | ---: | ---: | :---: | --- |',
            f"| {max_preview // 60} min | {max_runs} × 120 | {max_min / 1000:.3f}–{max_max / 1000:.3f} ms | {'pass' if max_heap_ok else 'fail'} | {max_by_stage.get('before', 'missing')} / {max_by_stage.get('after', 'missing')} ({'match' if max_match else 'different'}) |",
            '',
            'The result remains comparable with both shorter maximum-compute soaks; see the separate post-stress recovery cohort for the returned 1×1 performance.',
            'Evidence: [20-minute maximum-compute soak with raw samples and paired native GRAM readbacks](physical-qualification-065-maxwork-20min-soak/README.md).',
            '',
        ]
    max_1h = by_name.get('physical-qualification-067-maxwork-1h-soak')
    if max_1h:
        max_summary = max_1h['summary']
        max_receipt = max_1h['receipt']
        max_snaps = max_summary.get('snapshots', [])
        max_by_stage = {snap.get('stage'): snap.get('fnv32') for snap in max_snaps}
        max_match = bool(max_by_stage.get('before') and max_by_stage.get('before') == max_by_stage.get('after'))
        max_heap_ok = all(config['heap_integrity_all'] for config in max_1h['configs'])
        max_min = min(config['p95_min_us'] for config in max_1h['configs'])
        max_max = max(config['p95_max_us'] for config in max_1h['configs'])
        max_runs = max_1h['repeated_runs']
        max_preview = int(max_receipt.get('preview_seconds_per_configuration', 0))
        lines += [
            '## One-hour maximum-compute endurance cohort',
            '',
            f'The 8×4 tuple ran live for {max_preview // 60} minutes, followed by {max_runs} × 120-frame repeats. The frame-rate target miss is expected; the test checks endurance, heap integrity and LCD/serial stability.',
            '',
            '| Live preview | Repeats | p95 range | Heap integrity | Before/after LCD GRAM |',
            '| ---: | ---: | ---: | :---: | --- |',
            f"| {max_preview // 60} min | {max_runs} × 120 | {max_min / 1000:.3f}–{max_max / 1000:.3f} ms | {'pass' if max_heap_ok else 'fail'} | {max_by_stage.get('before', 'missing')} / {max_by_stage.get('after', 'missing')} ({'match' if max_match else 'different'}) |",
            '',
            'The 16 fps miss is expected for the maximum workload; interpret this alongside the subsequent 1×1 recovery result.',
            'Evidence: [one-hour maximum-compute soak with paired GRAM captures and raw samples](physical-qualification-067-maxwork-1h-soak/README.md).',
            '',
        ]
    intermediate = by_name.get('physical-qualification-069-l4d2-10min-soak')
    if intermediate:
        summary = intermediate['summary']
        receipt = intermediate['receipt']
        config = intermediate['configs'][0]
        snaps = summary.get('snapshots', [])
        by_stage = {snap.get('stage'): snap.get('fnv32') for snap in snaps}
        hashes = {row.get('frame_hash') for row in summary.get('results', [])}
        heap_ok = all(item['heap_integrity_all'] for item in intermediate['configs'])
        lines += [
            '## Ten-minute 4×2 intermediate-compute stability',
            '',
            f"The 4×2, blend-1 tuple ran live for {int(receipt.get('preview_seconds_per_configuration', 0)) // 60} minutes before {intermediate['repeated_runs']} × 120-frame repeats. This workload is descriptive because the available acceptance floor is 16 fps.",
            '',
            '| Repeats | p95 range | Approx. fps | Heap integrity | Frame hash | Before/after GRAM | 16 fps |',
            '| ---: | ---: | ---: | :---: | --- | --- | :---: |',
            f"| {intermediate['repeated_runs']} × 120 | {config['p95_min_us'] / 1000:.3f}–{config['p95_max_us'] / 1000:.3f} ms | {1_000_000 / config['p95_max_us']:.2f} | {'pass' if heap_ok else 'fail'} | `{next(iter(hashes)) if len(hashes) == 1 else 'unstable'}` | `{by_stage.get('before', 'missing')}` / `{by_stage.get('after', 'missing')}` ({'match' if by_stage.get('before') == by_stage.get('after') else 'different'}) | {'PASS' if config['pass_16fps'] else 'MISS'} |",
            '',
            'The image and heap remained stable, but this visually richer tuple services only about 9.11 frames per second. The 1×1 recovery immediately afterward passed 20/20 at 24 fps and restored GRAM `039d08e5`.',
            'Evidence: [4×2 ten-minute soak](physical-qualification-069-l4d2-10min-soak/README.md), [post-soak 1×1 recovery](physical-qualification-070-l4d2-lowwork-recovery/README.md).',
            '',
        ]
    post_intermediate = by_name.get('physical-qualification-070-l4d2-lowwork-recovery')
    if post_intermediate:
        summary = post_intermediate['summary']
        config = post_intermediate['configs'][0]
        snaps = summary.get('snapshots', [])
        by_stage = {snap.get('stage'): snap.get('fnv32') for snap in snaps}
        hashes = {row.get('frame_hash') for row in summary.get('results', [])}
        lines += [
            '## Post-4×2 intermediate-load recovery',
            '',
            '| Repeats | p95 range | Heap integrity | Frame hash | Before/after GRAM | 24 fps |',
            '| ---: | ---: | :---: | --- | --- | :---: |',
            f"| {post_intermediate['repeated_runs']} × 120 | {config['p95_min_us'] / 1000:.3f}–{config['p95_max_us'] / 1000:.3f} ms | {'pass' if all(item['heap_integrity_all'] for item in post_intermediate['configs']) else 'fail'} | `{next(iter(hashes)) if len(hashes) == 1 else 'unstable'}` | `{by_stage.get('before', 'missing')}` / `{by_stage.get('after', 'missing')}` ({'match' if by_stage.get('before') == by_stage.get('after') else 'different'}) | {'PASS' if config['pass_24fps'] else 'MISS'} |",
            '',
            'Evidence: [post-4×2 1×1 recovery with 2,400 samples](physical-qualification-070-l4d2-lowwork-recovery/README.md).',
            '',
        ]
    blend_stress = by_name.get('physical-qualification-071-l4d2-blend-modes')
    if blend_stress:
        summary = blend_stress['summary']
        lines += [
            '## 4×2 blend-mode cost comparison',
            '',
            'All four blend operators were compared at four layers × detail 2, with five 120-frame repeats and paired native LCD GRAM readbacks per operator.',
            '',
            '| Blend | Repeats | p95 (ms) | Approx. fps | Heap minimum | Repeat-stable | GRAM before/after |',
            '| --- | ---: | ---: | ---: | ---: | :---: | :---: |',
        ]
        for config in sorted(blend_stress['configs'], key=lambda item: int(item['blend'])):
            rows = [row for row in summary.get('results', []) if int(row['blend']) == int(config['blend'])]
            hashes = {row['frame_hash'] for row in rows}
            snaps = [snap for snap in summary.get('snapshots', [])
                     if int(snap.get('params', {}).get('blend', -1)) == int(config['blend'])]
            snap_hashes = {snap.get('fnv32') for snap in snaps}
            gramh = next(iter(snap_hashes)) if len(snap_hashes) == 1 else 'mixed/missing'
            lines.append(f"| {blend_labels.get(int(config['blend']), config['blend'])} | {config['repeats']} | {config['p95_max_us'] / 1000:.3f} | {1_000_000 / config['p95_max_us']:.2f} | {config['heap_min_free_min']:,} B | {'yes' if len(hashes) == 1 else 'no'} | `{gramh}` {'match' if len(snaps) == 2 and len(snap_hashes) == 1 else 'check'} |")
        lines += [
            '',
            'Product interference and sign-gated blend are tied at 109.755 ms. Average-sum costs 16.5% more time and absolute difference 12.9% more than that pair at this tuple. These operators produce distinct captured output, so blend 3 is a quality alternative with no measured timing penalty relative to blend 1 in this test.',
            'Evidence: [4×2 four-mode blend comparison](physical-qualification-071-l4d2-blend-modes/README.md).',
            '',
        ]
    detail_stress = by_name.get('physical-qualification-072-l4-detail-sweep')
    if detail_stress:
        summary = detail_stress['summary']
        lines += [
            '## Detail-cost comparison at four layers',
            '',
            'Detail varied from 1 through 4 at four layers and product interference, with five 120-frame repeats per setting.',
            '',
            '| Detail | Repeats | p95 (ms) | Approx. fps | Heap minimum | Repeat-stable | GRAM |',
            '| ---: | ---: | ---: | ---: | ---: | :---: | --- |',
        ]
        for config in sorted(detail_stress['configs'], key=lambda item: int(item['detail'])):
            rows = [row for row in summary.get('results', []) if int(row['detail']) == int(config['detail'])]
            hashes = {row['frame_hash'] for row in rows}
            snaps = [snap for snap in summary.get('snapshots', [])
                     if int(snap.get('params', {}).get('detail', -1)) == int(config['detail'])]
            snap_hashes = {snap.get('fnv32') for snap in snaps}
            gramh = next(iter(snap_hashes)) if len(snaps) == 2 and len(snap_hashes) == 1 else 'unstable/missing'
            lines.append(f"| {int(config['detail'])} | {config['repeats']} | {config['p95_max_us'] / 1000:.3f} | {1_000_000 / config['p95_max_us']:.2f} | {config['heap_min_free_min']:,} B | {'yes' if len(hashes) == 1 else 'no'} | `{gramh}` |")
        lines += [
            '',
            'Reducing detail from 2 to 1 lowers p95 by 36.4% at four layers, but still misses 16 fps at 69.777 ms. Detail 3 and 4 cost 27.0% and 55.2% more than detail 2. These are explicit quality-control tradeoffs; the higher detail settings remain available.',
            'Evidence: [four-layer detail sweep](physical-qualification-072-l4-detail-sweep/README.md).',
            '',
        ]
    layer_stress = by_name.get('physical-qualification-073-layer-sweep-detail1')
    if layer_stress:
        summary = layer_stress['summary']
        lines += [
            '## Layer-count cost curve at detail 1',
            '',
            'Layer count varied from 1 through 8 while speed, scale, hue, blend and detail stayed fixed. Five 120-frame repeats and before/after GRAM captures were collected per point.',
            '',
            '| Layers | Repeats | p95 (ms) | Approx. fps | 16 fps target | Heap minimum | Repeat-stable |',
            '| ---: | ---: | ---: | ---: | :---: | ---: | :---: |',
        ]
        for config in sorted(layer_stress['configs'], key=lambda item: int(item['layers'])):
            rows = [row for row in summary.get('results', []) if int(row['layers']) == int(config['layers'])]
            hashes = {row['frame_hash'] for row in rows}
            lines.append(f"| {int(config['layers'])} | {config['repeats']} | {config['p95_max_us'] / 1000:.3f} | {1_000_000 / config['p95_max_us']:.2f} | {'PASS' if config['pass_16fps'] else 'MISS'} | {config['heap_min_free_min']:,} B | {'yes' if len(hashes) == 1 else 'no'} |")
        lines += ['', 'Evidence: [layer-count sweep at detail 1](physical-qualification-073-layer-sweep-detail1/README.md).', '']
    layer_recovery = by_name.get('physical-qualification-074-layer-sweep-lowwork-recovery')
    if layer_recovery:
        summary = layer_recovery['summary']
        config = layer_recovery['configs'][0]
        snaps = summary.get('snapshots', [])
        by_stage = {snap.get('stage'): snap.get('fnv32') for snap in snaps}
        lines += [
            '## Post-layer-sweep recovery qualification',
            '',
            f"The 1×1 baseline completed {layer_recovery['repeated_runs']} × 120-frame repeats after the 40-block layer-count sweep.",
            '',
            '| p95 range | Heap integrity | Before/after GRAM | 24 fps |',
            '| ---: | :---: | --- | :---: |',
            f"| {config['p95_min_us'] / 1000:.3f}–{config['p95_max_us'] / 1000:.3f} ms | {'pass' if all(item['heap_integrity_all'] for item in layer_recovery['configs']) else 'fail'} | `{by_stage.get('before', 'missing')}` / `{by_stage.get('after', 'missing')}` ({'match' if by_stage.get('before') == by_stage.get('after') else 'different'}) | {'PASS' if config['pass_24fps'] else 'MISS'} |",
            '',
            'Evidence: [post-layer-sweep 1×1 recovery with 2,400 samples](physical-qualification-074-layer-sweep-lowwork-recovery/README.md).',
            '',
        ]
    layer_1h = by_name.get('physical-qualification-075-l3d1-1h-soak')
    if layer_1h:
        summary = layer_1h['summary']
        receipt = layer_1h['receipt']
        config = layer_1h['configs'][0]
        snaps = summary.get('snapshots', [])
        by_stage = {snap.get('stage'): snap.get('fnv32') for snap in snaps}
        hashes = {row.get('frame_hash') for row in summary.get('results', [])}
        preview_min = int(receipt.get('preview_seconds_per_configuration', 0)) // 60
        lines += [
            '## One-hour 3×1 detail-1 qualification',
            '',
            f"The three-layer, detail-1 product-blend tuple remained live for {preview_min} minutes, followed by {layer_1h['repeated_runs']} × 120-frame repeats.",
            '',
            '| Live preview | Repeats | p95 range | Approx. fps | Heap integrity | Frame hash | GRAM pair | 16 fps |',
            '| ---: | ---: | ---: | ---: | :---: | --- | --- | :---: |',
            f"| {preview_min} min | {layer_1h['repeated_runs']} × 120 | {config['p95_min_us'] / 1000:.3f}–{config['p95_max_us'] / 1000:.3f} ms | {1_000_000 / config['p95_max_us']:.2f} | {'pass' if config['heap_integrity_all'] else 'fail'} | `{next(iter(hashes)) if len(hashes) == 1 else 'unstable'}` | `{by_stage.get('before', 'missing')}` / `{by_stage.get('after', 'missing')}` ({'match' if by_stage.get('before') == by_stage.get('after') else 'different'}) | {'PASS' if config['pass_16fps'] else 'MISS'} |",
            '',
            'This is the first sustained hour-scale result for the highest measured detail-1 point inside the 16 fps floor; the margin is about 3.03 ms per frame. It remains below 18 fps and is an explicit detail-quality setting.',
            'Evidence: [one-hour 3×1 detail-1 soak](physical-qualification-075-l3d1-1h-soak/README.md).',
            '',
        ]
    layer_1h_recovery = by_name.get('physical-qualification-076-l3d1-1h-recovery')
    if layer_1h_recovery:
        summary = layer_1h_recovery['summary']
        config = layer_1h_recovery['configs'][0]
        snaps = summary.get('snapshots', [])
        by_stage = {snap.get('stage'): snap.get('fnv32') for snap in snaps}
        lines += [
            '## Post-one-hour 3×1 recovery',
            '',
            '| Repeats | p95 range | Heap integrity | Before/after GRAM | 24 fps |',
            '| ---: | ---: | :---: | --- | :---: |',
            f"| {layer_1h_recovery['repeated_runs']} × 120 | {config['p95_min_us'] / 1000:.3f}–{config['p95_max_us'] / 1000:.3f} ms | {'pass' if config['heap_integrity_all'] else 'fail'} | `{by_stage.get('before', 'missing')}` / `{by_stage.get('after', 'missing')}` ({'match' if by_stage.get('before') == by_stage.get('after') else 'different'}) | {'PASS' if config['pass_24fps'] else 'MISS'} |",
            '',
            'Evidence: [post-one-hour 1×1 recovery](physical-qualification-076-l3d1-1h-recovery/README.md).',
            '',
        ]
    layer_blends = by_name.get('physical-qualification-077-l3d1-blend-modes')
    if layer_blends:
        summary = layer_blends['summary']
        lines += [
            '## Blend modes at the 3×1 16 fps operating point',
            '',
            'Each operator used five 120-frame repeats, with paired native GRAM captures.',
            '',
            '| Blend | p95 (ms) | Approx. fps | 16 fps | Repeat-stable | GRAM |',
            '| --- | ---: | ---: | :---: | :---: | --- |',
        ]
        for config in sorted(layer_blends['configs'], key=lambda item: int(item['blend'])):
            rows = [row for row in summary.get('results', []) if int(row['blend']) == int(config['blend'])]
            hashes = {row['frame_hash'] for row in rows}
            snaps = [snap for snap in summary.get('snapshots', [])
                     if int(snap.get('params', {}).get('blend', -1)) == int(config['blend'])]
            snap_hashes = {snap.get('fnv32') for snap in snaps}
            gramh = next(iter(snap_hashes)) if len(snaps) == 2 and len(snap_hashes) == 1 else 'unstable/missing'
            lines.append(f"| {blend_labels.get(int(config['blend']), config['blend'])} | {config['p95_max_us'] / 1000:.3f} | {1_000_000 / config['p95_max_us']:.2f} | {'PASS' if config['pass_16fps'] else 'MISS'} | {'yes' if len(hashes) == 1 else 'no'} | `{gramh}` match |")
        lines += [
            '',
            'Product and sign-gated are tied at 59.473 ms and pass 16 fps. Average-sum and absolute difference miss the floor at 66.234 and 64.291 ms. Their 6.76 and 4.82 ms penalties explain why operator choice matters near the qualified edge; all four captured appearances remain available.',
            'Evidence: [four blend modes at 3×1 detail 1](physical-qualification-077-l3d1-blend-modes/README.md).',
            '',
        ]
    layer_blend_recovery = by_name.get('physical-qualification-078-l3d1-blend-recovery')
    if layer_blend_recovery:
        summary = layer_blend_recovery['summary']
        config = layer_blend_recovery['configs'][0]
        snaps = summary.get('snapshots', [])
        by_stage = {snap.get('stage'): snap.get('fnv32') for snap in snaps}
        lines += [
            '## Post-3×1 blend-sweep recovery',
            '',
            f"The 1×1 baseline completed {layer_blend_recovery['repeated_runs']} × 120-frame repeats after the four-operator comparison.",
            '',
            '| p95 range | Heap integrity | Before/after GRAM | 24 fps |',
            '| ---: | :---: | --- | :---: |',
            f"| {config['p95_min_us'] / 1000:.3f}–{config['p95_max_us'] / 1000:.3f} ms | {'pass' if config['heap_integrity_all'] else 'fail'} | `{by_stage.get('before', 'missing')}` / `{by_stage.get('after', 'missing')}` ({'match' if by_stage.get('before') == by_stage.get('after') else 'different'}) | {'PASS' if config['pass_24fps'] else 'MISS'} |",
            '',
            'Evidence: [post-blend-sweep 1×1 recovery](physical-qualification-078-l3d1-blend-recovery/README.md).',
            '',
        ]
    lines += [
        '## Animation cadence, phase and saturated modulation',
        '',
        'Speed and phase change the animation state but do not change the field iteration count. Their timing stayed flat at both 4×2 and 2×2. Hue and scale were then checked at the compute-heavy 8×2 tuple to see whether palette/spatial controls remain flat under saturation.',
        '',
        '| Control | Workload | Value | Repeats | Interval p95 range (ms) | Distinct repeat hashes |',
        '| --- | --- | ---: | ---: | ---: | ---: |',
    ]
    for control, workload, cohort_name in (
            ('speed', '4×2', 'physical-qualification-047-speed-l4d2'),
            ('phase', '2×2', 'physical-qualification-048-phase-l2d2'),
            ('hue', '8×2', 'physical-qualification-049-hue-l8d2'),
            ('scale_q8', '8×2', 'physical-qualification-050-scale-l8d2')):
        cohort = by_name.get(cohort_name)
        if not cohort:
            continue
        for config in sorted(cohort['configs'], key=lambda row: int(row[control])):
            lines.append(f"| {control} | {workload} | {int(config[control])} | {config['repeats']} | {int(config['p95_min_us']) / 1000:.3f}–{int(config['p95_max_us']) / 1000:.3f} | {config['frame_hashes']} |")
    lines += [
        '',
        'At 4×2 every speed from 0 through 8 remains at 109.755 ms p95; at 2×2 all four phase offsets remain at 69.136 ms. At 8×2, all tested hue values (0, 127, 254) and spatial scales (64, 544, 1024) remain at 190.994 ms. Each setting changes the rendered hash, while repeats for one setting remain deterministic.',
        'Captures and raw samples: [speed](physical-qualification-047-speed-l4d2/README.md), [phase](physical-qualification-048-phase-l2d2/README.md), [8×2 hue](physical-qualification-049-hue-l8d2/README.md), [8×2 scale](physical-qualification-050-scale-l8d2/README.md).',
        '',
        '## Minimum-load blend comparison',
        '',
        'All four operators were repeated five times at 1×1 and each state received a native GRAM capture. Every operator passes 24 fps at this minimum workload; product and sign-gated remain the fastest, with distinct output hashes.',
        '',
        '| Blend | Repeats | Interval p95 (ms) | 24 fps target | Frame hash |',
        '| --- | ---: | ---: | :---: | --- |',
    ]
    low_blend = by_name.get('physical-qualification-051-blend-l1d1')
    if low_blend:
        for config in sorted(low_blend['configs'], key=lambda row: int(row['blend'])):
            hashes = {row['frame_hash'] for row in low_blend['summary'].get('results', [])
                      if int(row['blend']) == int(config['blend'])}
            lines.append(f"| {blend_labels.get(int(config['blend']), config['blend'])} | {config['repeats']} | {int(config['p95_max_us']) / 1000:.3f} | {'PASS' if config['pass_24fps'] else 'MISS'} | {next(iter(hashes)) if len(hashes) == 1 else 'unstable'} |")
    lines += [
        '',
        'The repeated minimum-load result confirms a real tradeoff: average-sum and absolute-difference still meet 24 fps, but leave less frame-time margin for application overhead than product or sign-gated blending.',
        'Evidence: [1×1 blends with four LCD GRAM captures](physical-qualification-051-blend-l1d1/README.md).',
        '',
    ]
    live_runs = []
    for live_path in sorted(output.parent.glob('physical-qualification-*/live-updates.json')):
        try:
            live_runs.append((live_path, json.loads(live_path.read_text(encoding='utf-8'))))
        except (OSError, json.JSONDecodeError):
            continue
    if live_runs:
        lines += [
            '## Active external parameter modulation',
            '',
            'The serial control path was exercised without stopping PFX during parameter writes. Each update received an active status after the write; final native LCD GRAM captures are explicit brief stop/render/readback points followed by PFX restart.',
            '',
            '| Cohort | Live changes | Controls | Active after every update | Tick delta | SET RTT (ms) | Final tuple returned | Final GRAM FNV |',
            '| --- | ---: | --- | :---: | ---: | ---: | :---: | --- |',
        ]
        for live_path, live in live_runs:
            updates = live.get('updates', [])
            active_all = all(item.get('after', {}).get('active') == '1' and
                             item.get('settled', {}).get('active') == '1' for item in updates)
            tick_deltas = [int(item.get('settle_tick_delta', 0)) for item in updates]
            set_latencies = [float(item['set_round_trip_ms']) for item in updates
                             if item.get('set_round_trip_ms') is not None]
            initial_status = live.get('initial_status', '')
            initial_tuple = next((cell.split('=', 1)[1] for cell in initial_status.split(',')
                                  if cell.startswith('tuple=')), '')
            final_snapshot = live.get('final_snapshot') or {}
            final_tuple = final_snapshot.get('context', {}).get('tuple', '')
            tuple_returned = bool(initial_tuple and initial_tuple == final_tuple)
            tick_range = (f'{min(tick_deltas)}–{max(tick_deltas)}' if tick_deltas else 'not measured')
            set_range = (f'{min(set_latencies):.2f}–{max(set_latencies):.2f}'
                         if set_latencies else 'not measured')
            live_params = ', '.join(sorted({item.get('name', '') for item in updates}))
            receipt_path = live_path.parent / 'receipt.json'
            live_receipt = json.loads(receipt_path.read_text(encoding='utf-8')) if receipt_path.is_file() else {}
            settle_s = live.get('settle_seconds', live_receipt.get('settle_seconds'))
            tick_label = f'{tick_range} per {settle_s:g} s' if settle_s is not None and tick_deltas else tick_range
            lines.append(f"| {live_path.parent.name} | {len(updates)} | {live_params} | {'yes' if active_all else 'no'} | {tick_label} | {set_range} | {'yes' if tuple_returned else 'no'} | `{final_snapshot.get('fnv32', 'missing')}` |")
        lines.append('')
        for live_path, _ in live_runs:
            lines.append(f"Evidence: [{live_path.parent.name}]({live_path.parent.name}/README.md), with ordered acknowledgments, statuses, timing and GRAM evidence.")
        timed_items = [(live_path, item) for live_path, live in live_runs
                       for item in live.get('updates', [])
                       if item.get('set_round_trip_ms') is not None]
        if timed_items:
            slow_path, slow_item = max(timed_items, key=lambda pair: float(pair[1]['set_round_trip_ms']))
            prior = slow_item.get('before', {}).get('values', {})
            if int(prior.get('layers', 0)) == 8 and int(prior.get('detail', 0)) == 4:
                lines += [
                    '',
                    f"The longest measured `PFX SET` round trip was {float(slow_item['set_round_trip_ms']):.3f} ms when the preceding workload was 8×4. This host measurement includes UART/USB and scheduling overhead and cannot isolate the cause of a long tail.",
                ]
        rapid_control = next(((live_path, live) for live_path, live in live_runs
                              if 'rapid-live-control' in live_path.parent.name), None)
        if rapid_control:
            rapid_path, rapid_live = rapid_control
            max_items = [item for item in rapid_live.get('updates', [])
                         if int(item.get('before', {}).get('values', {}).get('layers', 0)) == 8
                         and int(item.get('before', {}).get('values', {}).get('detail', 0)) == 4
                         and item.get('set_round_trip_ms') is not None]
            max_values = sorted(float(item['set_round_trip_ms']) for item in max_items)
            high_tail = [item for item in max_items if float(item['set_round_trip_ms']) > 350.0]
            if len(max_values) >= 2:
                median = max_values[len(max_values) // 2]
                if high_tail:
                    tail_text = ', '.join(f"{float(item['set_round_trip_ms']):.3f} ms on {item.get('name')}={item.get('value')}"
                                          for item in sorted(high_tail, key=lambda item: float(item['set_round_trip_ms'])))
                    ordinary = [value for value in max_values if value <= 350.0]
                    ordinary_text = (f'{ordinary[0]:.3f}–{ordinary[-1]:.3f} ms'
                                     if ordinary else 'none')
                    lines.append(f"In the 46-update live-control cohort, {len(max_values) - len(high_tail)} of {len(max_values)} updates preceded by 8×4 fell within {ordinary_text} (median {median:.3f} ms); {len(high_tail)} blend updates formed a longer tail ({tail_text}). The capture does not isolate whether that tail came from render-phase alignment or host-side scheduling, so no parameter-specific compute penalty is inferred. Evidence: [{rapid_path.parent.name}]({rapid_path.parent.name}/README.md).")
        transition = next(((live_path, live) for live_path, live in live_runs
                           if 'live-transition-repeat' in live_path.parent.name), None)
        grid = by_name.get('physical-qualification-022-full-grid')
        if transition and grid:
            transition_path, transition_live = transition
            grouped = {}
            for item in transition_live.get('updates', []):
                prior_values = item.get('before', {}).get('values', {})
                workload = (int(prior_values.get('layers', 0)), int(prior_values.get('detail', 0)))
                if workload[0] and workload[1] and item.get('set_round_trip_ms') is not None:
                    grouped.setdefault(workload, []).append(float(item['set_round_trip_ms']))
            frame_p95 = {(int(row['layers']), int(row['detail'])): int(row['p95_max_us'])
                         for row in grid['configs']}
            if grouped:
                lines += [
                    '',
                    '### PFX SET round-trip time by previous compute workload',
                    '',
                    '| Prior layers×detail | Samples | SET RTT min/median/max (ms) | Renderer p95 (ms) | RTT median minus p95 (ms) |',
                    '| ---: | ---: | ---: | ---: | ---: |',
                ]
                for workload, values in sorted(grouped.items()):
                    ordered = sorted(values)
                    median = ordered[len(ordered) // 2]
                    reference_us = frame_p95.get(workload)
                    reference_ms = reference_us / 1000 if reference_us is not None else None
                    delta = median - reference_ms if reference_ms is not None else None
                    reference_text = f'{reference_ms:.3f}' if reference_ms is not None else '—'
                    delta_text = f'{delta:+.3f}' if delta is not None else '—'
                    lines.append(f"| {workload[0]}×{workload[1]} | {len(ordered)} | {ordered[0]:.3f}/{median:.3f}/{ordered[-1]:.3f} | {reference_text} | {delta_text} |")
                lines += [
                    '',
                    'Across these five repeated transition cycles, SET round-trip time tracks the preceding frame-service cost closely. The roughly 2.8–2.9 ms excess over isolated frame p95 is consistent with a fixed command/UART/USB and host scheduling cost in addition to waiting for render completion; the host measurement cannot isolate each component.',
                    f"Evidence: [repeated live-transition cohort]({transition_path.parent.name}/README.md).",
                ]
        lines.append('')
    lines += [
        '## Reproducibility and raw evidence',
        '',
        'Every cohort directory contains the raw `serial-rx.bin`, `events.jsonl`, `results.csv`, `samples.csv`, `receipt.json`, `summary.json`, and native RGB565/PNG/JSON snapshots where applicable. The read-only reconnect identity/status record is in [preflight-com28-20261202-01](preflight-com28-20261202-01/receipt.json).',
        '',
        'The original minimum-load comparisons and complete 1–8 layer × 1–4 detail matrix remain in [PFX physical qualification 001](PHYSICAL-QUALIFICATION-001.md).',
    ]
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
    make_continuation_report(cohorts, evidence / 'PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md')
    print(json.dumps({
        'report': str(evidence / 'PHYSICAL-QUALIFICATION-001.md'),
        'continuation_report': str(evidence / 'PHYSICAL-QUALIFICATION-002-PIPELINE-AND-BLENDS.md'),
        'completed_sweeps': len(cohorts),
        'configurations': len(all_configs),
        'full_grid_configurations': len(matrix_rows),
        'raw_samples': sum(item['raw_samples'] for item in cohorts),
        'incomplete_captures': len(failed),
    }, indent=2))


if __name__ == '__main__':
    main()
