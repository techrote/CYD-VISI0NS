"""Recreate final reports from the exact capture membership; never opens serial."""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GRAPHICS_CONTROL = 'core-control-o3-m2-rows8-r0'
GRAPHICS_DUAL = ('core-repeat-o3-m3-rows8-r0', 'core-repeat-o3-m3-rows8-r1')
GRAPHICS_ENDURANCE = 'graphics-core-endurance'
SNAPSHOT_EFFECTS = ('dual-field', 'masked-field', 'layered-four-layer', 'binary-argb1555',
                    'rgb222-half', 'rgba2222-four', 'rgb222-invert', 'mask-1', 'mask-2', 'mask-4', 'mask-8')


def require_complete(directory):
    """Fail before rewriting reports while the final capture is still running."""
    path = ROOT / 'evidence' / directory
    receipt = json.loads((path / 'receipt.json').read_text())
    if receipt.get('status') != 'complete' or receipt.get('commands') != receipt.get('completed'):
        raise RuntimeError(f'{directory}: capture is not complete; rerun after qualification finishes')
    if hashlib.sha256((path / 'serial-rx.bin').read_bytes()).hexdigest() != receipt.get('serial_rx_sha256'):
        raise RuntimeError(f'{directory}: raw SHA256 differs from receipt')


def run(script, arguments):
    subprocess.run([sys.executable, str(ROOT / 'tools' / script), *arguments], cwd=ROOT, check=True)


def graphics_report(script, captures, output):
    arguments = []
    for capture in captures:
        arguments.extend(['--capture', 'evidence/' + capture])
    run(script, [*arguments, '--output', 'evidence/' + output])


def main():
    if not __debug__:
        raise RuntimeError('Run ordinary Python: the final audit uses assertions')
    graphics_captures = ('composite-o3-rows8-r0', 'composite-single-stress180',
                         'graphics-core-smoke-o3', GRAPHICS_CONTROL, *GRAPHICS_DUAL,
                         GRAPHICS_ENDURANCE, 'graphics-post-endurance')
    # Final replay, never a live monitor or capture tool.
    for directory in (*graphics_captures, *('lcd-shots-core-' + effect for effect in SNAPSHOT_EFFECTS)):
        require_complete(directory)
    groups = []
    names = {0: 'reference', 2: 'wire', 3: 'split', 4: 'rows8', 5: 'prefetch16'}
    for profile, letter in [('O2', 'a'), ('O3', 'b')]:
        for mode, name in names.items():
            groups.extend(['--group', f'{profile}-{name}=evidence/final-{letter}-{profile.lower()}-m{mode}-r0'])
        for repetition in range(3):
            groups.extend(['--group', f'{profile}-prefetch8=evidence/repeat-{letter}-{profile.lower()}-m5-rows8-r{repetition}'])
        if profile == 'O2':
            groups.extend(['--group', 'O2-prefetch4=evidence/strip-a-o2-m5-rows4-r0'])
    run('pooled_report.py', [*groups, '--output', 'evidence/pooled-final'])
    cohorts = []
    for label, directory in [
        ('baseline', 'campaign-20261130-165602'),
        ('wire-lcd', 'iteration1-lcd'),
        ('endurance-O2', 'endurance-o2-300'),
        ('endurance-O3', 'endurance-o3-1800'),
        ('post-endurance', 'qualification-post-endurance-o3'),
        ('worker-transitions', 'worker-transitions-o3'),
        ('worker-transitions-r1', 'worker-transitions-o3-r1'),
        ('worker-transitions-r2', 'worker-transitions-o3-r2'),
        ('worker-transitions-r3', 'worker-transitions-o3-r3'),
    ]:
        cohorts.extend(['--cohort', f'{label}=evidence/{directory}'])
    run('campaign_report.py', [*cohorts, '--output', 'evidence/qualification-report'])
    graphics_report('composite_report.py', ['composite-o3-rows8-r0'], 'composite-single-o3')
    graphics_report('composite_report.py', [GRAPHICS_CONTROL], 'core-control-composite-report')
    graphics_report('mask_report.py', [GRAPHICS_CONTROL], 'core-control-mask-report')
    graphics_report('composite_report.py', GRAPHICS_DUAL, 'core-dual-composite-report')
    graphics_report('mask_report.py', GRAPHICS_DUAL, 'core-dual-mask-report')
    # Dedicated reports validate and pool graphics grids; generic reports retain
    # individual timing scopes, ordinary STRESS, resources and qualification.
    graphics_cohorts = []
    for directory in graphics_captures:
        run('analyze.py', ['evidence/' + directory])
        graphics_cohorts.extend(['--cohort', f'{directory}=evidence/{directory}'])
    run('campaign_report.py', [*graphics_cohorts, '--output', 'evidence/graphics-qualification-report'])
    for effect in SNAPSHOT_EFFECTS:
        run('screenshots.py', ['decode', 'evidence/lcd-shots-core-' + effect,
                               'evidence/lcd-shots-core/' + effect + '.png'])
    # Preserved native references are inputs; no builds, new captures or serial.
    run('compare_screenshots.py', ['evidence/lcd-shots-core'])
    run('audit_campaign.py', ['--output', 'evidence/audit-final.json'])


if __name__ == '__main__':
    main()
