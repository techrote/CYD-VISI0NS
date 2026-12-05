import argparse,json,sys
from pathlib import Path
import serial
ROOT=Path.cwd();OTA=ROOT/'experiments/voxel-worlds-003/serial-ota-prototype'
sys.path.insert(0,str(OTA));import qualify
MAC='b8:bb:11:82:b2:24';TREE='9ad0b629c1133a9b873903848a2f507fd5c47ea024f2ee27f90391f9e86e7a37';APP='0e7e6710d6a9580be67f0527a30bdd74088bf316ded208035dd27a1751ff621d'
package_path=OTA/'candidate-system-image-006'/'ota-app-only';out=ROOT/'experiments/voxel-worlds-003/evidence/ocean-ab-001/install-split32-001'
if out.exists(): raise FileExistsError(out)
args=argparse.Namespace(suite='focused-update',port='COM28',expected_mac=MAC,package=package_path,fault_package=None,out_dir=out)
good=qualify.package_info(package_path,MAC,fault=False)
if good['image_sha256']!=APP or good['source_tree_sha256']!=TREE: raise RuntimeError('candidate006 package provenance mismatch')
receipt=qualify.Receipt(out,args);initial=qualify.prepare_physical(args,serial.Serial,receipt,good,None)
ota=initial['ota_status']
if initial['status'].get('ready') is not True or initial['status'].get('mac','').lower()!=MAC: raise RuntimeError('mission CYD identity/readiness mismatch')
if ota.get('source_tree_sha256')!=TREE or ota.get('running_offset')!=0x10000 or ota.get('image_state')!=2 or ota.get('qualification_reject') is not False: raise RuntimeError(f'expected validated reference app in slot 0x10000: {ota}')
receipt.data['last_valid_snapshot']=initial;receipt.save()
result=qualify.commit_package_case(serial,serial.Serial,args,good,receipt,fault=False,case_name='restore-candidate006')
receipt.data['last_valid_snapshot']=result['snapshot_after'];receipt.data['outcome']='PASS';receipt.data['finished_utc']=qualify.datetime.now(qualify.timezone.utc).isoformat()
receipt.data['restored_candidate']={'source_tree_sha256':TREE,'app_sha256':APP,'running_offset':result['snapshot_after']['ota_status']['running_offset']}
receipt.save()
print(json.dumps({'outcome':'PASS','self_test_event':result['self_test_event'],'snapshot_after':result['snapshot_after']},indent=2))
