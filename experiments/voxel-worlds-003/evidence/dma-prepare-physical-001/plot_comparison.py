"""Plot completed, audited DMA ABBA interval comparisons; no serial access."""
import argparse
import hashlib
import json
from pathlib import Path

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--capture', type=Path, required=True)
    args = parser.parse_args()
    folder = args.capture
    data = json.loads((folder / 'analysis.json').read_text(encoding='utf-8'))
    assert data['outcome'] == 'TIMING_AND_NATIVE_EVIDENCE_VALID'
    assert data['cohorts'] == 24 and data['samples'] == 2304
    for name, key in [('results.json', 'results_sha256'), ('uart.jsonl', 'uart_sha256')]:
        assert hashlib.sha256((folder / name).read_bytes()).hexdigest() == data[key]
    names = {'stormglass-v2l': 'Lantern Gorge', 'stormglass-v2m': 'Amber Shear',
             'stormglass-v2n-interleaved': 'Breakwater interleaved'}
    rows = data['comparisons']
    with plt.rc_context({'font.size': 11, 'axes.spines.top': False,
                         'axes.spines.right': False}):
        fig, ax = plt.subplots(figsize=(11.8, 5.8), constrained_layout=True)
        for i, row in enumerate(rows):
            off, on = [row[f'interval_p50_{mode}_us'] / 1000 for mode in ('off', 'on')]
            ax.plot([on, off], [i, i], color='#66727b', linewidth=2)
            ax.scatter(off, i, color='#7c8790', s=58, label='Preparation off' if i == 0 else None, zorder=3)
            ax.scatter(on, i, color='#007c91', s=58, label='Preparation on' if i == 0 else None, zorder=3)
            ax.annotate(f"{off:.3f} → {on:.3f} ms  (−{row['off_to_on_reduction_percent']:.2f}%)",
                        (off + .7, i), va='center', fontsize=10)
        ax.axvline(1000 / 24, color='#bd7a20', linestyle='--', alpha=.8, label='24 FPS interval')
        ax.set_yticks(range(len(rows)),
                      [f"{names[r['scene']]} · {r['transport']}" for r in rows])
        ax.invert_yaxis()
        ax.set_xlim(36, 69)
        ax.set_xlabel('Complete interval P50 (ms) — smaller is faster')
        ax.set_title('Free-peer preparation improves all six matched configurations', loc='left', pad=17)
        ax.grid(axis='x', alpha=.18)
        ax.legend(loc='lower right', frameon=False)
        fig.text(.01, -.08, 'Same image · 240 MHz CPU / 40 MHz LCD · native 320×240 · 16-row strips · 192 samples per point\n'
                 '24 ABBA cohorts / 2,304 intervals. Final native hashes agree. Firmware timing; no optical refresh claim.', fontsize=9)
        fig.savefig(folder / 'interval-comparison.png', dpi=150, bbox_inches='tight')
        plt.close(fig)


if __name__ == '__main__':
    main()
