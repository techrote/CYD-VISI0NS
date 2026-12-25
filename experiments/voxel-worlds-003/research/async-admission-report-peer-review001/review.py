"""Read-only replay of closed physical admission report003; no serial import/use."""
from pathlib import Path
import csv
import hashlib
import importlib.util
import json
import os
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SOURCE = ROOT / 'experiments/voxel-worlds-003/evidence/async-admission-results001'
FINAL = SOURCE / 'report-003'


def record(path):
    path = Path(path).resolve()
    data = path.read_bytes()
    return dict(path=str(path), bytes=len(data), sha256=hashlib.sha256(data).hexdigest())


def emit(name, value):
    (HERE / name).write_text(json.dumps(value, indent=2) + '\n', encoding='utf-8', newline='\n')


def read_csv(path):
    with path.open(newline='', encoding='utf-8') as stream:
        return list(csv.DictReader(stream))


def wire_transactions(path):
    """Independent minimal byte reconstruction; strict protocol replay runs too."""
    transactions = []
    pending = bytearray()
    for line in path.read_text(encoding='ascii').splitlines():
        row = json.loads(line)
        wire = bytes.fromhex(row['hex'])
        if row['direction'] == 'tx':
            assert not pending
            transactions.append(dict(command=wire.decode('ascii').split(' ', 1)[1].strip(),
                                     rows=[], tx_ns=row['t_ns'], last_rx_ns=row['t_ns']))
        else:
            assert row['direction'] == 'rx' and transactions
            pending.extend(wire)
            while b'\n' in pending:
                event, _, tail = pending.partition(b'\n')
                pending[:] = tail
                if event.strip():
                    transactions[-1]['rows'].append(json.loads(event))
                    transactions[-1]['last_rx_ns'] = row['t_ns']
    assert not pending
    return transactions


def main():
    manifest = json.loads((FINAL / 'manifest.json').read_text())
    assert record(FINAL / 'manifest.json')['sha256'] == 'b74282da0428b19dbe4c8edb1ab7e27beb1537e6d83d3b73346d98f4320f0536'
    bound = manifest['input_files'] + manifest['helper_files'] + manifest['output_files']
    for entry in bound:
        assert record(entry['path']) == entry, entry['path']
    validation = json.loads((SOURCE / 'validation-001.json').read_text())
    for name in ('report_manifest', 'sdk_header', 'sdk_note', 'test_log', 'helper', 'readme'):
        assert record(validation[name]['path']) == validation[name], name
    header = Path(validation['sdk_header']['path']).read_text()
    start = header.index('Get the total minimum free memory')
    header_excerpt = header[start:header.index('size_t heap_caps_get_minimum_free_size', start) + 100]
    (HERE / 'sdk-header-excerpt.txt').write_text(header_excerpt + '\n', encoding='utf-8', newline='\n')

    sys.path.insert(0, str(SOURCE))
    spec = importlib.util.spec_from_file_location('admission_report_peer_subject', SOURCE / 'report.py')
    report = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(report)
    package_path = Path(manifest['package']['path'])
    package = report.rig.load_package(package_path)
    installation = report.rig.core.verify_install(manifest['installation']['path'], package)
    results = [Path(r['path']) for r in manifest['input_files'] if Path(r['path']).name == 'results.json']
    captures = [p.parent for p in results]
    analyses = [Path(r['path']) for r in manifest['input_files'] if Path(r['path']).name == 'analysis.json']
    stages, inputs = report.verify(captures, analyses, package, installation)
    assert [s['requested_repeats'] for s in stages] == [1, 3, 10]
    assert all(s['checked']['outcome'] == 'ADMISSION_PASS' for s in stages)

    # Independently recalculate every published phase, job delta and settled row
    # from retained raw wire bytes, without using rows_for()/saved phase arrays.
    phase_csv = read_csv(FINAL / 'phase-resources.csv')
    jobs_csv = read_csv(FINAL / 'probe-jobs-deltas.csv')
    settled_csv = read_csv(FINAL / 'settled-resources.csv')
    phase_pos = 0
    job_pos = 0
    independent = []
    gaps = []
    for count, capture in zip((1, 3, 10), captures):
        transactions = wire_transactions(capture / 'uart.jsonl')
        baseline = next(e for e in transactions[3]['rows'] if e['type'] == 'status')
        probe_number = 0
        for index, transaction in enumerate(transactions):
            if transaction['command'] != 'asyncprobe 1':
                continue
            probe_number += 1
            phases = [e for e in transaction['rows'] if e['type'] == 'async_probe_resource']
            begin = next(e for e in transaction['rows'] if e['type'] == 'async_probe_begin')
            end = next(e for e in transaction['rows'] if e['type'] == 'async_probe_end')
            post = next(e for e in transaction['rows'] if e['type'] == 'status')
            idle = transactions[index + 1]
            settled = next(e for e in idle['rows'] if e['type'] == 'status')
            assert len(phases) == 9 and end['pass'] is True
            for phase in phases:
                expected = dict(stage_repeats=count, probe=probe_number, probe_key=f'{count}:{probe_number}', **phase)
                assert phase_csv[phase_pos] == {k: str(v) for k, v in expected.items()}
                phase_pos += 1
            by_name = {p['phase']: p for p in phases}
            job = jobs_csv[job_pos]
            assert (int(job['stage_repeats']), int(job['probe'])) == (count, probe_number)
            for prefix, before, after in (
                ('back_allocation', 'released', 'back-allocated'),
                ('engine_start', 'back-allocated', 'engine-started'),
                ('live_loan', 'released', 'engine-started'),
                ('engine_stop', 'engine-started', 'engine-stopped'),
                ('back_free', 'engine-stopped', 'back-freed'),
                ('idle_grace', 'back-freed', 'idle-grace'),
                ('app_restore', 'idle-grace', 'restored'),
                ('whole_probe', 'before-release', 'restored')):
                for field in ('free_internal8', 'largest_internal8'):
                    assert int(job[f'{prefix}_{field}_delta']) == by_name[after][field] - by_name[before][field]
            for field in ('producer_stack_hwm_bytes', 'accepted_jobs', 'completed_jobs', 'completed_contexts',
                          'promoted_jobs', 'front_sequence', 'prepared_frame', 'sync_errors', 'restored_step', 'arena_quarantined'):
                assert job[field] == str(end[field]), field
            for key, field in (('requested_back_bytes', 'back_request_bytes'),
                               ('requested_control_bytes', 'control_request_bytes'),
                               ('requested_stack_bytes', 'producer_stack_request_bytes')):
                assert int(job[key]) == begin[field]
            settled_row = settled_csv[job_pos]
            for field in ('heap_free', 'largest_block', 'heap_min', 'loop_stack_hwm_bytes',
                          'worker_stack_hwm_bytes', 'step', 'telemetry_drops', 'input_drops'):
                assert int(settled_row[field]) == settled[field]
            assert float(settled_row['idle_gap_seconds']) == (idle['tx_ns'] - transaction['last_rx_ns']) / 1e9
            assert float(settled_row['idle_gap_seconds']) >= 1
            for key, field in (('heap_vs_configured', 'heap_free'), ('largest_vs_configured', 'largest_block')):
                assert int(settled_row[key]) == settled[field] - baseline[field]
            for key, field in (('heap_idle_delta', 'heap_free'), ('largest_idle_delta', 'largest_block')):
                assert int(settled_row[key]) == settled[field] - post[field]
            independent.append(dict(stage=count, probe=probe_number,
                                    active_free=by_name['engine-started']['free_internal8'],
                                    active_largest=by_name['engine-started']['largest_internal8'],
                                    regional_low_sum=by_name['engine-started']['minimum_internal8'],
                                    observed_live_loan=by_name['released']['free_internal8'] - by_name['engine-started']['free_internal8'],
                                    settled_free=settled['heap_free'], settled_largest=settled['largest_block'],
                                    producer_hwm=end['producer_stack_hwm_bytes'],
                                    owner_hwm=by_name['restored']['owner_stack_hwm_bytes']))
            if probe_number == 1:
                gaps.append(dict(stage=count, configured_free=baseline['heap_free'],
                                 first_free=phases[0]['free_internal8'],
                                 difference=phases[0]['free_internal8'] - baseline['heap_free']))
            job_pos += 1
        assert probe_number == count
    assert phase_pos == 126 and job_pos == len(jobs_csv) == len(settled_csv) == 14
    assert {x['observed_live_loan'] for x in independent} == {87672}
    assert {x['active_free'] for x in independent} == {39648}
    assert {x['regional_low_sum'] for x in independent} == {33816}
    assert [x['difference'] for x in gaps] == [-200, 0, 0]

    env = dict(os.environ, PYTHONDONTWRITEBYTECODE='1', PYTHONIOENCODING='utf-8')
    command = [sys.executable, str(SOURCE / 'test_report.py')]
    tested = subprocess.run(command, cwd=SOURCE, env=env, capture_output=True, text=True, encoding='utf-8')
    (HERE / 'synthetic-tests.log').write_text(tested.stdout + tested.stderr, encoding='utf-8', newline='\n')
    assert tested.returncode == 0
    # Deterministic regeneration writes only this peer-review folder.
    inputs.extend(report.observed(p) for p in (manifest['installation']['path'], package_path/'manifest.json', package_path/'firmware/firmware.bin'))
    replay_path = HERE / 'replayed-report'
    assert not replay_path.exists(), 'use fresh peer output for a new execution'
    replay = report.write_report(stages, inputs, package, installation, replay_path)
    comparisons = []
    for original in manifest['output_files']:
        fresh = record(replay_path / Path(original['path']).name)
        assert (fresh['bytes'], fresh['sha256']) == (original['bytes'], original['sha256'])
        comparisons.append(dict(file=Path(original['path']).name, sha256=fresh['sha256']))
    # Ensure review/replay did not mutate any original report/input/helper bytes.
    for entry in bound:
        assert record(entry['path']) == entry
    emit('independent-results.json', dict(scope='OFFLINE peer replay of closed physical evidence; no ports',
        bound_files_verified=len(bound), sdk_header=record(validation['sdk_header']['path']),
        replay=replay, byte_identical_outputs=comparisons, configured_first_phase_gaps=gaps,
        nominal_request_arithmetic=76800+2272+8192+344,
        observed_live_loan=87672, unexplained_difference=87672-(76800+2272+8192+344),
        observations=independent, synthetic_tests=dict(command=command, exit_code=tested.returncode)))
    print('PASS: 22 bound files; strict 1/3/10 raw replay; 126 independent phases/14 jobs/14 settled rows; five byte-identical outputs; five synthetic groups; no ports')


if __name__ == '__main__':
    main()
