"""Exercise deliberate-update, baseline identity and new package admission gates offline."""
from pathlib import Path
import contextlib
import copy
import io
import json
import install

HERE=Path(__file__).resolve().parent
OLD=HERE.parent/'async-admission-integration-001'
baseline=install.rig.core.load_package(OLD/'candidate-image-001/ota-app-only')
candidate=install.load_candidate(HERE/'candidate-image-001/ota-app-only')
snapshot=json.loads((OLD/'install-candidate-001/receipt.json').read_text(encoding='utf-8'))['cases'][-1]['snapshot_after']
checks=[]
paths=['--package','missing','--baseline-package','missing','--baseline-install-receipt','missing','--output','missing']
for flags in ([],['--physical'],['--commit']):
    try:
        with contextlib.redirect_stderr(io.StringIO()):install.arguments(paths+flags)
    except SystemExit:checks.append('incomplete deliberate flags rejected')
    else:raise AssertionError('unsafe flags accepted')
assert install.arguments(paths+['--physical','--commit']).commit
checks.append('explicit flags admitted offline')
install.check_install_identity(snapshot,baseline)
checks.append('real two-record baseline accepted')
for key,value in [('mac','00:00:00:00:00:00'),('build_identity','wrong')]:
    bad=copy.deepcopy(snapshot);bad['status'][key]=value
    try:install.check_install_identity(bad,baseline)
    except ValueError:checks.append('wrong '+key+' rejected')
    else:raise AssertionError('wrong identity accepted')
try:install.load_candidate(OLD/'candidate-image-001/ota-app-only')
except ValueError:checks.append('old environment rejected before UART')
else:raise AssertionError('old image admitted as candidate')
checks.append('new clean package and full embedded marker accepted')
out=HERE/'install-offline-check-001.json'
assert not out.exists()
out.write_text(json.dumps(dict(outcome='PASS',scope='Offline only; no serial instance',checks=checks,
                              candidate=candidate),indent=2)+'\n',encoding='utf-8',newline='\n')
print('PASS: '+str(len(checks))+' offline installer guard checks')
