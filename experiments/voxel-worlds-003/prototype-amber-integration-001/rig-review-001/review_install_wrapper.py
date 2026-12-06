"""Exercise root's actual installer wrapper with synthetic closed helpers only."""
from copy import deepcopy
from contextlib import ExitStack, redirect_stdout
from io import StringIO
import importlib.util
import json
from pathlib import Path
import sys
import types
from unittest.mock import patch

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
RIG = ROOT / 'experiments/voxel-worlds-003/evidence/amber003-physical-001'
sys.path.insert(0, str(RIG))
import install

previous = ROOT / 'experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001'
baseline = install.rig.core.load_package(previous / 'installed-image-001/ota-app-only')
old_receipt = json.loads((previous / 'install-candidate-001/receipt.json').read_text())
snapshot = old_receipt['cases'][-1]['snapshot_after']


def run_case(mode):
    calls = []
    records = []

    class Receipt:
        def __init__(self, output, args):
            self.data = {}; records.append(self)
        def save(self):
            calls.append('save')

    args = types.SimpleNamespace(package=Path('synthetic-only'), baseline_package=Path('old'),
                                 baseline_install_receipt=Path('old-receipt'), output=Path('unused'))
    target = dict(baseline)
    if mode == 'dirty': target['source_dirty'] = True
    good = {key: target[key] for key in ('path', 'source_commit', 'source_tree_sha256',
                                        'source_dirty', 'image_sha256', 'image_bytes')}
    before = deepcopy(snapshot)
    after = deepcopy(snapshot)
    after['status'].update(scene='amber003-worker', compute=True, step=1)
    if mode == 'baseline-mismatch': before['status']['build_identity'] = 'wrong'
    if mode == 'candidate-mismatch': after['status']['build_identity'] = 'wrong'
    if mode == 'wrong-scene': after['status']['scene'] = 'stormglass-v2m'
    if mode == 'compute-off': after['status']['compute'] = False
    if mode == 'zero-step': after['status']['step'] = 0

    def preflight(*args):
        calls.append('preflight')
        return before
    def commit(*args, **kwargs):
        calls.append('commit')
        if mode == 'commit-error': raise RuntimeError('synthetic closed helper failure')
        return {'snapshot_after': after}
    q = types.SimpleNamespace(Receipt=Receipt, package_info=lambda *args: good,
                              prepare_physical=preflight, commit_package_case=commit)
    with ExitStack() as context:
        context.enter_context(patch.object(install, 'arguments', return_value=args))
        context.enter_context(patch.object(install.rig, 'load_package', return_value=target))
        context.enter_context(patch.object(install.rig.core, 'load_package', return_value=baseline))
        context.enter_context(patch.object(install.rig.core, 'verify_install', return_value={'synthetic': True}))
        context.enter_context(patch.object(install.rig, 'load', return_value=q))
        context.enter_context(patch.dict(sys.modules, {'serial': types.SimpleNamespace(Serial=object)}))
        context.enter_context(redirect_stdout(StringIO()))
        error = None
        try:
            install.main()
        except (ValueError, RuntimeError) as caught:
            error = caught
    if mode == 'success':
        assert error is None and records[0].data['outcome'] == 'PASS'
    else:
        assert error is not None, mode
        if mode == 'dirty':
            assert not records and 'preflight' not in calls and 'commit' not in calls
        else:
            assert records[0].data['outcome'] == 'FAIL'
            assert 'finished_utc' in records[0].data
            assert calls.count('commit') == (0 if mode == 'baseline-mismatch' else 1)
    return {'case': mode, 'outcome': 'PASS', 'helper_commit_calls': calls.count('commit'),
            'physical': 'NOT-RUN'}


cases = [run_case(mode) for mode in ('success', 'dirty', 'baseline-mismatch',
          'candidate-mismatch', 'wrong-scene', 'compute-off', 'zero-step', 'commit-error')]
(HERE / 'wrapper-review-001.json').write_text(json.dumps({'outcome': 'PASS', 'cases': cases,
    'scope': 'Actual wrapper with replaced helper and serial module; no serial object instantiated. Retained helper port closure is reviewed statically.'}, indent=2) + '\n')
print('PASS 8 actual-wrapper orchestration cases; no UART opened or helper upload executed')
