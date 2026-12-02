"""Compare two retro_catalog_report.py outputs (baseline vs candidate) scene by scene.

Both must come from the same board identity. Prints per-cohort pass counts and the
p95 interval change per scene, and flags scenes whose p95 interval regressed by
more than --regression-percent. Reads finished reports only; never opens a port.
"""
import argparse
import json
from pathlib import Path


def identity_key(identity):
    fields = dict(item.split('=', 1) for item in identity.split(',')[1:] if '=' in item)
    fields.pop('opt', None)
    return fields


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline', type=Path, required=True)
    parser.add_argument('--candidate', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--regression-percent', type=float, default=1.0)
    args = parser.parse_args()
    base = json.loads((args.baseline / 'summary.json').read_text(encoding='utf-8'))
    cand = json.loads((args.candidate / 'summary.json').read_text(encoding='utf-8'))
    if identity_key(base['identity']) != identity_key(cand['identity']):
        raise SystemExit('Not a matched A/B: board identity differs')
    b_scenes = {item['id']: item for item in base['scenes']}
    c_scenes = {item['id']: item for item in cand['scenes']}
    if b_scenes.keys() != c_scenes.keys():
        raise SystemExit('Not a matched A/B: scene sets differ')

    rows, regressions = [], []
    for scene in sorted(b_scenes):
        b, c = b_scenes[scene], c_scenes[scene]
        change = 100.0 * (c['interval_p95_us'] - b['interval_p95_us']) / b['interval_p95_us']
        if change > args.regression_percent:
            regressions.append(scene)
        rows.append({'id': scene, 'name': b['name'], 'target': b['target'],
                     'baseline_interval_p95_us': b['interval_p95_us'],
                     'candidate_interval_p95_us': c['interval_p95_us'],
                     'change_pct': round(change, 2),
                     'baseline_pass': b['target_pass_p95'], 'candidate_pass': c['target_pass_p95']})
    groups = {}
    for target in sorted({row['target'] for row in rows}):
        group = [row for row in rows if row['target'] == target]
        groups[str(target)] = {
            'scenes': len(group),
            'baseline_passes': sum(row['baseline_pass'] for row in group),
            'candidate_passes': sum(row['candidate_pass'] for row in group),
            'baseline_max_p95_us': max(row['baseline_interval_p95_us'] for row in group),
            'candidate_max_p95_us': max(row['candidate_interval_p95_us'] for row in group),
        }
    summary = {
        'classification': 'Matched physical A/B of two retro catalog reports; interval is frame service, not optical scanout',
        'baseline': {'firmware_sha256': base['firmware_sha256'], 'transport': base.get('transport', {'transfer': 'legacy', 'rows': 4, 'pipe': 0})},
        'candidate': {'firmware_sha256': cand['firmware_sha256'], 'transport': cand.get('transport', {'transfer': 'legacy', 'rows': 4, 'pipe': 0})},
        'groups': groups, 'regressions': regressions, 'scenes': rows,
    }
    args.output.mkdir(parents=True, exist_ok=False)
    (args.output / 'summary.json').write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    lines = ['# Retro catalog A/B', '',
             f"Baseline `{base['firmware_sha256']}` transport `{summary['baseline']['transport']}`<br>",
             f"Candidate `{cand['firmware_sha256']}` transport `{summary['candidate']['transport']}`", '',
             '| Target | Baseline passes | Candidate passes | Slowest p95 baseline → candidate (µs) |',
             '| ---: | ---: | ---: | ---: |']
    for target, g in groups.items():
        lines.append(f"| {target} fps | {g['baseline_passes']}/{g['scenes']} | {g['candidate_passes']}/{g['scenes']} | "
                     f"{g['baseline_max_p95_us']:,} → {g['candidate_max_p95_us']:,} |")
    lines += ['', '| ID | Scene | Target | p95 interval baseline → candidate (µs) | Change | Pass |',
              '| ---: | --- | ---: | ---: | ---: | :---: |']
    for row in rows:
        lines.append(f"| {row['id']} | {row['name']} | {row['target']} | {row['baseline_interval_p95_us']:,} → "
                     f"{row['candidate_interval_p95_us']:,} | {row['change_pct']:+.2f}% | "
                     f"{'PASS' if row['baseline_pass'] else 'MISS'} → {'PASS' if row['candidate_pass'] else 'MISS'} |")
    lines += ['', 'Regressed beyond threshold: ' + (', '.join(map(str, regressions)) if regressions else 'none') + '.']
    (args.output / 'README.md').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    print(args.output / 'README.md')
    return 1 if regressions else 0


if __name__ == '__main__':
    raise SystemExit(main())
