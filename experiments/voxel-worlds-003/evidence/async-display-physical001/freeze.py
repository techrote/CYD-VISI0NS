"""Offline rig checkpoint only; never rewrites prior receipts or opens a port."""
import argparse,hashlib,json
from pathlib import Path
import display_rig as rig
HERE=rig.HERE
DEPS=(
 'experiments/voxel-worlds-003/evidence/async-admission-physical001/admission_rig.py',
 'experiments/voxel-worlds-003/evidence/amber003-physical-001/amber_rig.py',
 'experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/campaign.py',
 'experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py',
 'experiments/voxel-worlds-003/prototype-async-display-integration-001/main-adapter.inc',
 'experiments/voxel-worlds-003/prototype-async-display-integration-001/async-display.patch',
 'experiments/voxel-worlds-003/prototype-async-display-integration-001/overlay/platformio.ini',
 'experiments/voxel-worlds-003/prototype-async-display-integration-001/overlay/src/platform/esp32/async_display/controller.cpp',
 'experiments/voxel-worlds-003/prototype-async-display-integration-001/overlay/src/platform/esp32/async_display/controller.h',
 'experiments/voxel-worlds-003/prototype-async-display-integration-001/overlay/src/platform/esp32/async_display/session.cpp',
 'experiments/voxel-worlds-003/prototype-async-display-integration-001/evidence/host-002/commands.jsonl',
 'experiments/voxel-worlds-003/prototype-async-display-integration-001/evidence/provenance-002.json',
 'experiments/voxel-worlds-003/evidence/async-admission-physical001/probe-001/results.json',
 'experiments/voxel-worlds-003/evidence/async-admission-integration-001/candidate-image-001/ota-app-only/manifest.json',
)
def info(path):return dict(bytes=path.stat().st_size,sha256=rig.digest(path))
def main():
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--check',action='store_true');args=parser.parse_args();path=HERE/'provenance-001.json'
 if args.check:
  record=json.loads(path.read_text())
  for name,expected in record['files'].items():rig.demand(info(rig.ROOT/name)==expected,'changed frozen input '+name)
  digest=hashlib.sha256(json.dumps(record['files'],sort_keys=True,separators=(',',':')).encode()).hexdigest();rig.demand(digest==record['inventory_sha256'],'inventory digest mismatch')
  print(f"PASS {len(record['files'])} files; {digest}; offline only");return
 rig.demand(not path.exists(),'never rewrite frozen receipt')
 files=[p for p in HERE.iterdir() if p.is_file() and p!=path]+[rig.ROOT/p for p in DEPS]
 inventory={str(p.relative_to(rig.ROOT)).replace('\\','/'):info(p) for p in sorted(set(files))}
 digest=hashlib.sha256(json.dumps(inventory,sort_keys=True,separators=(',',':')).encode()).hexdigest()
 rig.atomic_json(path,dict(schema=1,scope='OFFLINE FINITE RIG ONLY; no physical run/serial object',files=inventory,inventory_sha256=digest,
  tests='offline-tests-006.log eight synthetic groups; temporary nonflashable fixture packages; no physical measurement',
  future_package_gate='Actual new clean package/plan and retained successful first-frame/VALID install remain mandatory',physical='NOT RUN'))
 print(f"FROZEN {len(inventory)} files; {digest}; offline only")
if __name__=='__main__':main()
