"""Read-only source/installer review and synthetic identity mutations; no UART."""
from copy import deepcopy
import contextlib,hashlib,importlib.util,io,json,subprocess
from pathlib import Path
ROOT=Path('C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001');HERE=Path(__file__).resolve().parent
def digest(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def git(*a):return subprocess.check_output(['git',*a],cwd=ROOT)
source=ROOT/'experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/install.py'
spec=importlib.util.spec_from_file_location('pr_scene_installer_peer',source);installer=importlib.util.module_from_spec(spec);spec.loader.exec_module(installer)
record=json.loads((HERE.parent/'integration-001.json').read_text());source_checks=[]
for row in record['files']:
 path=ROOT/row['path'];raw=path.read_bytes();donor=git('show',record['donor_tip']+':'+row['path'])
 assert digest(path)==row['adopted_sha256'] and hashlib.sha256(donor).hexdigest()==row['donor_sha256']
 if row['change']=='compile gate only':
  prefix=b'// Reviewed PR scene; opt-in roster, original renderer retained.\n#if defined(VISIONS_PR_SCENES_028_036)\n'
  assert raw.startswith(prefix) and raw.endswith(b'\n#endif\n') and raw[len(prefix):-len(b'\n#endif\n')]==donor
 else:assert raw==donor
 source_checks.append(row['path'])
unchanged=('include/visions/scene.h','include/visions/app.h','src/app/app.cpp','src/display/pipeline.cpp','src/platform/esp32/main.cpp')
for p in unchanged:assert git('show','7d9446c^:'+p)==git('show','7d9446c:'+p),p
baseline_path=ROOT/'experiments/voxel-worlds-003/evidence/async-admission-integration-001/candidate-image-001/ota-app-only'
p=installer.rig.core.load_package(baseline_path)
receipt=json.loads((ROOT/'experiments/voxel-worlds-003/evidence/async-admission-integration-001/install-candidate-001/receipt.json').read_text())
bundle=deepcopy(receipt['last_valid_snapshot']);installer.check_install_identity(bundle,p)
mutations={'mac':('status','mac','00:00:00:00:00:01'),'board':('status','board','ESP32-S3'),'cpu':('status','cpu_mhz',80),'psram':('status','psram_bytes',1024),'size':('status','width',160),'ready':('status','ready',False),'source':('status','source','bad'),'marker':('status','build_identity','stale'),'dirty':('status','source_dirty',True),'touch':('status','touch_ready',False),'failure':('status','failure','bad'),'tree':('ota_status','source_tree_sha256','0'*64),'commit':('ota_status','source_commit','0'*40),'state':('ota_status','image_state',1),'slot':('ota_status','selected_offset',0),'state_result':('ota_status','state_result',-1)}
for name,(kind,key,value) in mutations.items():
 changed=deepcopy(bundle);changed[kind][key]=value
 try:installer.check_install_identity(changed,p)
 except (ValueError,RuntimeError):pass
 else:raise AssertionError(name)
args=['--package','unused','--baseline-package','unused','--baseline-install-receipt','unused','--output','unused']
for flags in ([],['--physical'],['--commit']):
 with contextlib.redirect_stderr(io.StringIO()):
  try:installer.arguments([*flags,*args])
  except SystemExit as e:assert e.code==2
  else:raise AssertionError('missing explicit execution flags accepted')
assert installer.arguments(['--physical','--commit',*args]).physical
result=dict(scope='Read-only code + synthetic offline identity/CLI checks; no install/serial object',source_commit='7d9446c',source_tree='718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410',source_imports=source_checks,unchanged_in_scene_commit=list(unchanged),identity_mutations_rejected=len(mutations),missing_execution_flag_cases=3,installer=dict(path=str(source),sha256=digest(source)),verdict='PASS no blocker; current-source check remains in q.package_info/uploader.checked_package; baseline remains receipt+live full marker/VALID bound')
(HERE/'installer-integration-review-001.json').write_text(json.dumps(result,indent=2)+'\n');print('PASS24source imports,5corefile preservation checks,16identity+3CLI mutations; NO UART')
