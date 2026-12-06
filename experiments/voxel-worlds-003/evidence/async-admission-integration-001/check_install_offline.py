"""Offline installer/package guards; never calls installer.main or UART."""
from pathlib import Path
import contextlib,copy,io,json
import install
root=Path(__file__).resolve().parents[4];lab=Path(__file__).resolve().parent
baseline=root/'experiments/voxel-worlds-003/evidence/amber003-physical-001'
old=install.rig.core.load_package(baseline/'installed-image-001/ota-app-only')
new=install.rig.load_package(lab/'candidate-image-001/ota-app-only')
snapshot=json.loads((baseline/'install-candidate-001/receipt.json').read_text(encoding='utf-8'))['cases'][-1]['snapshot_after']
assert set(snapshot)=={'status','ota_status'}
paths=['--package','missing','--baseline-package','missing','--baseline-install-receipt','missing','--output','missing'];checks=[]
for flags in ([],['--physical'],['--commit']):
 try:
  with contextlib.redirect_stderr(io.StringIO()):install.arguments(paths+flags)
 except SystemExit:checks.append('missing deliberate flags rejected')
 else:raise AssertionError('unsafe flags accepted')
assert install.arguments(paths+['--physical','--commit']).commit;checks.append('explicit flags accepted offline')
install.check_install_identity(snapshot,old);checks.append('real two-row baseline identity accepted')
for key,value in [('mac','00:00:00:00:00:00'),('build_identity','wrong')]:
 bad=copy.deepcopy(snapshot);bad['status'][key]=value
 try:install.check_install_identity(bad,old)
 except ValueError:checks.append('wrong '+key+' rejected')
 else:raise AssertionError('wrong identity accepted')
try:install.rig.load_package(baseline/'installed-image-001/ota-app-only')
except ValueError:checks.append('old environment rejected before UART')
else:raise AssertionError('old image admitted')
checks.append('real new clean package flags and embedded marker accepted')
result=dict(outcome='PASS',scope='Offline guards; no serial instance or upload',checks=checks,new_package=new)
out=lab/'install-offline-check-001.json';assert not out.exists();out.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps(dict(outcome='PASS',checks=len(checks),source_commit=new['source_commit'],app_sha256=new['image_sha256']),indent=2))
