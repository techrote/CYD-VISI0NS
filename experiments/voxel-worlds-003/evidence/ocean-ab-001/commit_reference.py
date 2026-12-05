import argparse, hashlib, json, sys
from pathlib import Path
import serial
ROOT=Path.cwd()
OTA=ROOT/'experiments/voxel-worlds-003/serial-ota-prototype'
sys.path.insert(0,str(OTA))
import qualify
EXPECTED_MAC='b8:bb:11:82:b2:24'
EXPECTED_TREE='9ad0b629c1133a9b873903848a2f507fd5c47ea024f2ee27f90391f9e86e7a37'
EXPECTED_APP='99915050677a9fc79039938a5b921baee84dc1472ff0a99931b219bc7d736938'
package_path=OTA/'candidate-ocean-reference-001'/'ota-app-only'
out=ROOT/'experiments/voxel-worlds-003/evidence/ocean-ab-001/install-reference-002'
if out.exists(): raise FileExistsError(out)
args=argparse.Namespace(suite='focused-update',port='COM28',expected_mac=EXPECTED_MAC,
                        package=package_path,fault_package=None,out_dir=out)
good=qualify.package_info(package_path,EXPECTED_MAC,fault=False)
if good['source_tree_sha256']!=EXPECTED_TREE or good['image_sha256']!=EXPECTED_APP:
    raise RuntimeError(f'package provenance mismatch: tree={good["source_tree_sha256"]}, app={good["image_sha256"]}')
receipt=qualify.Receipt(out,args)
initial=qualify.prepare_physical(args,serial.Serial,receipt,good,None)
snapshot=initial; ota=snapshot['ota_status']
if snapshot['status'].get('ready') is not True or snapshot['status'].get('mac','').lower()!=EXPECTED_MAC:
    raise RuntimeError(f'mission identity not ready: {snapshot["status"]}')
if ota.get('source_tree_sha256')!=EXPECTED_TREE or ota.get('image_state')!=2 or ota.get('qualification_reject') is not False:
    raise RuntimeError(f'pre-install app is not qualified candidate 006: {ota}')
receipt.data['last_valid_snapshot']=snapshot
receipt.save()
result=qualify.commit_package_case(serial,serial.Serial,args,good,receipt,fault=False,case_name='commit-ocean-reference')
receipt.data['last_valid_snapshot']=result['snapshot_after']
receipt.data['outcome']='PASS'
receipt.data['finished_utc']=qualify.datetime.now(qualify.timezone.utc).isoformat()
receipt.data['variant']={'name':'reference64','app_sha256':EXPECTED_APP,'source_tree_sha256':EXPECTED_TREE,'macros':{'VISIONS_OCEAN_Q12_RAY':0,'VISIONS_OCEAN_SPLIT_Q15_RAY':0}}
receipt.save()
print(json.dumps({'outcome':'PASS','self_test_event':result['self_test_event'],'snapshot_after':result['snapshot_after'],'app_sha256':EXPECTED_APP},indent=2))

