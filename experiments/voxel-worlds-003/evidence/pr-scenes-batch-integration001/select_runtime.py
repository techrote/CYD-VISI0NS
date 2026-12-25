"""Root-owned non-reset audition selection after a closed same-image analysis.

This performs control/liveness checks only, and never starts a benchmark.
"""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import sys
import time

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'pr-scenes-batch-comparison001'))
import batch_compare_rig as rig


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--package', type=Path, required=True)
    p.add_argument('--install-receipt', type=Path, required=True)
    p.add_argument('--analysis', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    a = p.parse_args()
    package = rig.load_package(a.package, physical_candidate=True)
    installation = rig.candidate_install(a.install_receipt, package)
    prior = json.loads(a.analysis.read_text(encoding='utf-8'))
    rig.demand(prior.get('outcome') == 'TIMING_AND_NATIVE_EVIDENCE_VALID', 'closed strict/native PASS required')
    rig.demand(prior.get('package') == package and prior.get('installation') == installation,
               'analysis belongs to another package or retained installation')
    output = a.output.resolve()
    rig.demand(output.is_relative_to(HERE) and not output.exists(), 'fresh local output required')
    output.mkdir(parents=True)
    data = dict(outcome='RUNNING', scope='Control/liveness only; no new FPS, GRAM or optical evidence',
                started_utc=datetime.now(timezone.utc).isoformat(), package=package, installation=installation,
                prior_analysis_sha256=rig.digest(a.analysis), port='COM28', dtr=False, rts=False, transactions=[])
    link = None
    request_id = 95000
    expected = {}

    def save():
        rig.atomic_json(output / 'results.json', data)

    def query(command='status', changes=None):
        nonlocal request_id
        start = len(link.records)
        bundle = link.status_bundle(request_id, command)
        rig.status_rows(link.records[start:], request_id)
        rig.demand(not link.buffer, 'partial UART after status')
        if changes:
            expected.update(changes)
        rig.identity(bundle, package, expected=expected)
        data['transactions'].append(dict(request_id=request_id, command=command, bundle=bundle))
        request_id += 1
        save()
        return bundle

    save()
    try:
        link = rig.link_class()('COM28', output / 'uart.jsonl')
        data['initial_status'] = query()
        for command, changes in (
            ('scene atlas-celestial', dict(scene='atlas-celestial', preset=0, seed=1096043587, model='default', x=.5, y=.5)),
            ('preset 0', dict(preset=0, x=.5, y=.5)),
            ('palette 2', dict(palette=2)),
            ('batch 1', dict(batch_updates=True)),
            ('benchsteps 1', dict(bench_steps=1)),
            ('cap 30', dict(cap_fps=30)),
            ('hud 0', dict(hud=False)),
            ('damage 0', dict(damage=False)),
            ('pause 0', dict(paused=False)),
        ):
            before = query(command, changes)
        time.sleep(2)
        after = query()
        rig.identity(after, package, mode=True, steps=1,
                     expected=dict(rig.COMMON_STATUS, scene='atlas-celestial', preset=0,
                                   palette=2, seed=1096043587, cap_fps=30))
        rig.demand(after['status']['step'] > before['status']['step'], 'App did not advance')
        data.update(outcome='AUDITION_CONFIGURED_AND_ADVANCING', final_status=after)
    except BaseException as error:
        data.update(outcome='FAILED_NO_RETRY', error=f'{type(error).__name__}: {error}')
        raise
    finally:
        try:
            if link is not None:
                link.close()
        except BaseException as close_error:
            data.update(outcome='FAILED_PORT_CLOSE', port_close_error=repr(close_error))
            raise
        finally:
            data['finished_utc'] = datetime.now(timezone.utc).isoformat()
            if (output / 'uart.jsonl').is_file():
                data['uart_sha256'] = rig.digest(output / 'uart.jsonl')
            data['tool_sha256'] = {str(Path(f).resolve().relative_to(rig.ROOT)): rig.digest(f)
                                   for f in (__file__, rig.__file__)}
            save()
    print(data['outcome'] + '; COM28 closed')


if __name__ == '__main__':
    main()
