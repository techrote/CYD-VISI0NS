"""Run matched fresh-boot COM28 fast-vs-grouped-LUT sustained frame cohorts."""
import argparse
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--profile', choices=['O2', 'O3'], default='O3')
parser.add_argument('--firmware', type=Path)
parser.add_argument('--repetitions', type=int, choices=range(2, 11), default=3)
parser.add_argument('--seconds', type=int, default=120)
parser.add_argument('--prefix', required=True)
parser.add_argument('--timeout', type=int, default=1800)
args = parser.parse_args()
if not 1 <= args.seconds <= 7200:
    raise SystemExit('--seconds must be between 1 and 7200')
if not args.prefix or any(c not in 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_' for c in args.prefix):
    raise SystemExit('Prefix must contain only letters, digits, hyphen and underscore')

image = args.firmware or ROOT / '.pio/build' / ('cyd-lab-' + args.profile.lower()) / 'firmware.bin'
image = image.resolve()
planned = [ROOT / 'evidence' / f'{args.prefix}-{args.profile.lower()}-m3-rows8-r{trial}'
           for trial in range(args.repetitions)]
report = ROOT / 'evidence' / (args.prefix + '-' + args.profile.lower() + '-mask-lut-stress-report')
collisions = [path for path in [*planned, report] if path.exists()]
if collisions:
    raise SystemExit('Refusing to overwrite existing evidence: ' + ', '.join(str(path) for path in collisions))

captures = []
for trial in range(args.repetitions):
    output = planned[trial]
    # Counterbalance method order to expose order/temperature drift.
    methods = ('fast', 'grouped') if trial % 2 == 0 else ('grouped', 'fast')
    commands = ['REBOOT', 'MODE 3', 'ROWS 8', 'ID', 'SELFTEST', 'VERIFY', 'MASKCHECK', 'MASKLUTCHECK']
    commands += [f'MASKLUTSTRESS {method} {args.seconds}' for method in methods]
    commands += ['MASKCHECK', 'MEM', 'SELFTEST', 'MEM']
    subprocess.run([sys.executable, str(ROOT / 'tools/capture.py'), '--profile', args.profile,
                    '--firmware', str(image), '--output', str(output), '--timeout', str(args.timeout),
                    '--commands', *commands], cwd=ROOT, check=True)
    subprocess.run([sys.executable, str(ROOT / 'tools/analyze.py'), str(output)], cwd=ROOT, check=True)
    captures.append(output)

command = [sys.executable, str(ROOT / 'tools/mask_lut_stress_report.py'), '--output', str(report)]
for capture in captures:
    command += ['--capture', str(capture)]
subprocess.run(command, cwd=ROOT, check=True)
print('Qualified sustained LUT cohort:', report, flush=True)
