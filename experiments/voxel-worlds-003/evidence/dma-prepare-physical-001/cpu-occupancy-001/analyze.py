"""Re-audit finished DMA evidence and report tick-sampled non-idle fractions."""
from collections import defaultdict
import csv
import hashlib
import importlib.util
import json
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
LAB = HERE.parent
sys.path.insert(0, str(LAB))
import rig
import analyze_dma


def main():
    capture = LAB / 'abba-001'
    package = rig.core.load_package(LAB / 'installed-image-001/ota-app-only')
    rig.core.verify_install(LAB / 'install-candidate-001/receipt.json', package)
    native, _ = rig.oracles(LAB / 'host-oracles-001/manifest.json', package)
    data = json.loads((capture / 'results.json').read_text(encoding='utf-8'))
    audited = analyze_dma.audit(data, package, native, rig.raw_core.raw_cohorts(capture / 'uart.jsonl'))
    assert audited['outcome'] == 'TIMING_AND_NATIVE_EVIDENCE_VALID'
    groups = defaultdict(lambda: [0, 0, 0, 0])
    for cohort in data['cohorts']:
        end = cohort['end']
        assert end['cpu_sampler'] is True and cohort['configured_status']['status']['cpu_sampler'] is True
        before, after = end['cpu_begin'], end['cpu_end']
        assert len(before) == len(after) == 4
        assert all(type(v) is int and 0 <= v < 2**32 for v in before + after)
        delta = [(b-a) & 0xffffffff for a, b in zip(before, after)]
        assert delta[0] > 0 and delta[2] > 0
        assert 0 <= delta[1] <= delta[0] and 0 <= delta[3] <= delta[2]
        case = cohort['case']
        key = (case['scene'], case['transport'], case['prepare_before_wait'])
        groups[key] = [a+b for a, b in zip(groups[key], delta)]
    rows = []
    for (scene, transport, mode), values in sorted(groups.items()):
        rows.append(dict(scene=scene, transport=transport, prepare_before_wait=mode,
                         cohorts=2, timed_presents=192, core0_total_ticks=values[0],
                         core0_nonidle_ticks=values[1], core1_total_ticks=values[2],
                         core1_nonidle_ticks=values[3],
                         core0_nonidle_percent=100*values[1]/values[0],
                         core1_nonidle_percent=100*values[3]/values[2]))
    with (HERE / 'groups.csv').open('w', newline='', encoding='utf-8') as output:
        writer = csv.DictWriter(output, fieldnames=rows[0].keys())
        writer.writeheader(); writer.writerows(rows)
    sampler_path = 'src/platform/esp32/profiler.cpp'
    sampler = subprocess.check_output(['git', 'show', package['source_commit'] + ':' + sampler_path], cwd=rig.ROOT)
    assert sampler == (rig.ROOT / sampler_path).read_bytes(), 'Sampler source changed; review semantics before reuse'
    sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
    receipt = dict(outcome='RAW_NATIVE_AND_TICK_BOUNDS_PASS', source_commit=package['source_commit'],
                   image_sha256=package['image_sha256'], cohorts=24, groups=12,
                   scope='Tick-hook non-idle task observations; no cycle/instruction/power or optical utilization claim',
                   sampler_source_sha256=hashlib.sha256(sampler).hexdigest(),
                   results_sha256=sha(capture/'results.json'), uart_sha256=sha(capture/'uart.jsonl'),
                   script_sha256=sha(Path(__file__)), groups_csv_sha256=sha(HERE/'groups.csv'))
    (HERE/'receipt.json').write_text(json.dumps(receipt, indent=2)+'\n', encoding='utf-8')
    lines = ['# Tick-sampled non-idle observations', '',
             'Derived from the completed DMA ABBA capture after a fresh raw/native audit.',
             'Each row pools two cohorts by summing tick deltas, rather than averaging percentages.', '',
             '| Scene | Transport | Prepare | Core 0 non-idle | Core 1 non-idle |',
             '|---|---|---:|---:|---:|']
    for row in rows:
        lines.append(f"| {row['scene']} | {row['transport']} | {int(row['prepare_before_wait'])} | {row['core0_nonidle_percent']:.2f}% | {row['core1_nonidle_percent']:.2f}% |")
    lines += ['', 'The sampler compares the current task with each core\'s idle task in the',
              'FreeRTOS tick hook. Busy polling, driver waits and unrelated non-idle tasks',
              'can count as non-idle; tick aliasing and interrupt/task timing limit inference.',
              'These fractions are not useful instruction occupancy, CPU cycles, power or a',
              'measurement of how much additional work can safely overlap DMA. Core 0 hosts',
              'the persistent worker; the application/display loop runs on core 1.', '',
              'Reproduce from the repository root with `python ' + str(Path(__file__).resolve().relative_to(rig.ROOT)).replace('\\', '/') + '`.',
              'No port is opened. [Machine-readable groups](groups.csv) and [binding receipt](receipt.json)',
              'retain tick counts, exact image and raw/sampler/tool hashes.', '']
    (HERE/'README.md').write_text('\n'.join(lines), encoding='utf-8')
    print(json.dumps(receipt, indent=2))


if __name__ == '__main__':
    main()
