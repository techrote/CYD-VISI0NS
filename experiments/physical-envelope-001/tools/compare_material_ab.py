"""Compare two MATERIALFRAMES reports (baseline vs candidate) from tools/material_report.py.

Both reports must come from the same board identity and the same frame context
(mode, rows, sample counts). The table gives per-effect prepare, raster,
submit/wait, full-frame and completion-interval medians and p95 values, with
the candidate change in percent. It also lists heap lines and flags any effect
whose full-frame median regressed by more than --regression-percent.

This tool reads finished reports only; it never opens a serial port.
"""
import argparse
import json
from pathlib import Path

METRICS = ('prepare', 'raster', 'submit_wait', 'total', 'interval')


def load(path):
    report = json.loads((path / 'summary.json').read_text())
    return report, {item['effect']: item for item in report['effects']}


def context_key(context_line):
    # The display transport (legacy/direct) is the variable under test in a
    # transport A/B, so it is excluded from the matched-context requirement and
    # reported in the README instead.
    fields = dict(item.split('=', 1) for item in context_line.split(',')[1:] if '=' in item)
    return {key: value for key, value in fields.items() if key != 'transfer'}


def identity_key(identity):
    # Compare the board identity, not the profile/opt field that may differ.
    fields = dict(item.split('=', 1) for item in identity.split(',')[1:] if '=' in item)
    fields.pop('opt', None)
    return fields


def pct(new, old):
    return 0.0 if old == 0 else 100.0 * (new - old) / old


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline', type=Path, required=True)
    parser.add_argument('--candidate', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--regression-percent', type=float, default=2.0)
    args = parser.parse_args()

    base, base_effects = load(args.baseline)
    cand, cand_effects = load(args.candidate)
    problems = []
    if identity_key(base['identity']) != identity_key(cand['identity']):
        problems.append('board identity differs')
    if context_key(base['context']) != context_key(cand['context']):
        problems.append(f"frame context differs: {base['context']} vs {cand['context']}")
    if set(base_effects) != set(cand_effects):
        problems.append('effect sets differ')
    if problems:
        raise SystemExit('Not a matched A/B: ' + '; '.join(problems))

    rows = []
    records = []
    regressions = []
    for effect, b in base_effects.items():
        c = cand_effects[effect]
        record = {'effect': effect}
        for metric in METRICS:
            for stat in ('median_us', 'p95_us'):
                record[f'{metric}_{stat}_baseline'] = b[metric][stat]
                record[f'{metric}_{stat}_candidate'] = c[metric][stat]
                record[f'{metric}_{stat}_change_pct'] = round(pct(c[metric][stat], b[metric][stat]), 2)
        records.append(record)
        total_change = record['total_median_us_change_pct']
        if total_change > args.regression_percent:
            regressions.append(effect)
        rows.append(
            f"| {effect} | {b['prepare']['median_us']:,} → {c['prepare']['median_us']:,} | "
            f"{b['raster']['median_us']:,} → {c['raster']['median_us']:,} | "
            f"{b['submit_wait']['median_us']:,} → {c['submit_wait']['median_us']:,} | "
            f"{b['total']['median_us']:,} → {c['total']['median_us']:,} ({total_change:+.1f}%) | "
            f"{b['total']['p95_us']:,} → {c['total']['p95_us']:,} | "
            f"{b['interval']['median_us']:,} → {c['interval']['median_us']:,} |")

    base_totals = sorted(item['total']['median_us'] for item in base_effects.values())
    cand_totals = sorted(item['total']['median_us'] for item in cand_effects.values())
    middle = len(base_totals) // 2
    summary = {
        'schema': 1,
        'classification': 'Matched physical A/B of two MATERIALFRAMES reports; completion interval is not optical FPS',
        'baseline': {'report': str(args.baseline.resolve()), 'firmware_sha256': base['firmware_sha256'],
                     'provenance': base['provenance'], 'heap': base['heap']},
        'candidate': {'report': str(args.candidate.resolve()), 'firmware_sha256': cand['firmware_sha256'],
                      'provenance': cand['provenance'], 'heap': cand['heap']},
        'context': cand['context'],
        'median_of_effect_total_median_us': {'baseline': base_totals[middle], 'candidate': cand_totals[middle]},
        'regression_threshold_pct': args.regression_percent,
        'regressions': regressions,
        'effects': records,
    }
    args.output.mkdir(parents=True, exist_ok=False)
    (args.output / 'summary.json').write_text(json.dumps(summary, indent=2) + '\n')
    table = '\n'.join(rows)
    verdict = ('No effect regressed beyond the threshold.' if not regressions else
               'Regressed beyond the threshold: ' + ', '.join(regressions) + '.')
    (args.output / 'README.md').write_text(f'''# Material A/B timing comparison

Baseline firmware `{base['firmware_sha256']}`<br>
Candidate firmware `{cand['firmware_sha256']}`<br>
Context: `{cand['context']}`

Values are pooled medians (µs) over three repetitions of 40 samples, baseline
→ candidate. Completion interval includes the explicit 1 ms yield and is not a
panel refresh measurement.

| Effect | Prepare | Raster | Submit/wait | Full frame median | Full frame p95 | Interval median |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
{table}

Median-of-effects full-frame median: {base_totals[middle]:,} → {cand_totals[middle]:,} µs.
Threshold for a regression flag: +{args.regression_percent:.1f}% full-frame median. {verdict}

Heap (baseline): `{base['heap']}`<br>
Heap (candidate): `{cand['heap']}`
''', encoding='utf-8')
    print(args.output / 'README.md')
    return 1 if regressions else 0


if __name__ == '__main__':
    raise SystemExit(main())
