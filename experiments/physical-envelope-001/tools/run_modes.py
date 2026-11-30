"""Repeat fresh-boot physical cohorts; no flashing or port discovery."""
import argparse
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser()
p.add_argument('--profile', choices=['O2','O3'], default='O2')
p.add_argument('--modes', type=int, nargs='+', default=[0,1,2,3,4])
p.add_argument('--repetitions', type=int, default=1)
p.add_argument('--prefix', required=True)
p.add_argument('--opt', action='store_true')
p.add_argument('--verify', action='store_true')
p.add_argument('--rows',type=int,choices=[4,8,16])
a = p.parse_args()
image = ROOT / '.pio/build' / ('cyd-lab-' + a.profile.lower()) / 'firmware.bin'
for rep in range(a.repetitions):
    for mode in a.modes:
        if mode not in range(6): raise SystemExit('Invalid mode')
        row_suffix=f'-rows{a.rows}' if a.rows else ''
        output = ROOT / 'evidence' / f'{a.prefix}-{a.profile.lower()}-m{mode}{row_suffix}-r{rep}'
        commands=['REBOOT', f'MODE {mode}']
        if a.rows: commands += [f'ROWS {a.rows}']
        commands += ['ID', 'SELFTEST']
        if a.verify: commands += ['VERIFY']
        if a.opt: commands += ['OPT']
        commands += ['SCENES', 'MEM', 'SELFTEST']
        subprocess.run([sys.executable, str(ROOT/'tools/capture.py'), '--output', str(output), '--firmware', str(image), '--profile', a.profile, '--commands', *commands], check=True, cwd=ROOT)
        subprocess.run([sys.executable, str(ROOT/'tools/analyze.py'), str(output)], check=True, cwd=ROOT)
        print('Qualified cohort:', output.name, flush=True)
