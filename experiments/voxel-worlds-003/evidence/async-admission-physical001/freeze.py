"""Retain/check this new rig's offline checkpoint. No ports or source mutation."""
import argparse
import hashlib
import json
from pathlib import Path
import admission_rig as rig

HERE=rig.HERE
DEPENDS=(
    'experiments/voxel-worlds-003/evidence/amber003-physical-001/amber_rig.py',
    'experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/campaign.py',
    'experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/host-oracles-001/generate.py',
    'experiments/voxel-worlds-003/research/admission-next-physical-plan-001/README.md',
    'experiments/voxel-worlds-003/research/admission-next-physical-plan-001/inputs.json',
    'experiments/voxel-worlds-003/prototype-async-admission-001/main-adapter.inc',
    'experiments/voxel-worlds-003/prototype-async-admission-001/evidence/host-007/commands.jsonl',
    'src/platform/esp32/main.cpp',
    'src/platform/esp32/async_admission/probe.cpp',
    'src/platform/esp32/async_admission/driver.cpp',
    'src/platform/esp32/async_admission/private/platform_freertos.h',
    'src/platform/esp32/async_admission/lineage.json',
    'experiments/voxel-worlds-003/evidence/async-admission-integration-001/candidate-image-001/ota-app-only/manifest.json',
    'experiments/voxel-worlds-003/evidence/async-admission-integration-001/candidate-image-001/ota-app-only/firmware/firmware.bin',
)

def inventory():
    own=[p for p in HERE.iterdir() if p.is_file() and p.name!='provenance.json']
    paths=sorted(set(own+[rig.ROOT/p for p in DEPENDS]))
    return {str(p.relative_to(rig.ROOT)).replace('\\','/'):dict(bytes=p.stat().st_size,sha256=rig.digest(p)) for p in paths}

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--check',action='store_true');args=parser.parse_args()
    target=HERE/'provenance.json'
    if args.check:
        record=json.loads(target.read_text())
        # Later independent review/capture files are outside this frozen checkpoint.
        for name,expected in record['files'].items():
            path=rig.ROOT/name
            rig.demand(path.stat().st_size==expected['bytes'] and rig.digest(path)==expected['sha256'],'changed frozen checkpoint '+name)
        tree=hashlib.sha256(json.dumps(record['files'],sort_keys=True,separators=(',',':')).encode()).hexdigest()
        rig.demand(tree==record['inventory_sha256'],'inventory digest differs')
        print(f"PASS {len(record['files'])} frozen files; {tree}; offline only")
        return
    rig.demand(not target.exists(),'checkpoint already exists; never rewrite frozen provenance')
    files=inventory();tree=hashlib.sha256(json.dumps(files,sort_keys=True,separators=(',',':')).encode()).hexdigest()
    rig.atomic_json(target,dict(schema=1,scope='OFFLINE PRE-INSTALL RIG CHECKPOINT; no physical results',
        package=rig.load_package(HERE.parent/'async-admission-integration-001/candidate-image-001/ota-app-only'),
        tests='offline-tests-006.log:9 groups PASS; synthetic temporary fixtures; no serial objects',
        reused_guard_scope='Package/install guards and sole-Link base are reused unchanged; strict admission reader/audit are new',
        physical_admission='NOT-RUN',files=files,inventory_sha256=tree))
    print(f"FROZEN {len(files)} files; {tree}; offline only")

if __name__=='__main__':main()
