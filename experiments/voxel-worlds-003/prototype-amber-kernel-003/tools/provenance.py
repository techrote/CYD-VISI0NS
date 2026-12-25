"""Inventory current-M lineage, exact candidate evidence and native/target artifacts."""
from pathlib import Path
import hashlib
import importlib.util
import json
import subprocess

LAB=Path(__file__).resolve().parents[1]
ROOT=LAB.parents[2]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    spec=importlib.util.spec_from_file_location('fingerprint',ROOT/'tools/source_tree_fingerprint.py')
    fingerprint=importlib.util.module_from_spec(spec);spec.loader.exec_module(fingerprint)
    assert (LAB/'frozen/v2m.inc').read_bytes()==(ROOT/'src/population/stormglass_lmn/v2m.inc').read_bytes()
    source=json.loads((LAB/'evidence/source-inputs.json').read_text())
    assert all(sha(ROOT/name)==value for name,value in source['sha256'].items())
    retained={p.relative_to(ROOT).as_posix():sha(p) for p in sorted(LAB.rglob('*'))
        if p.is_file() and not(set(p.relative_to(LAB).parts)&{'build','__pycache__'}) and p.name!='provenance.json'}
    helpers=('include/visions/scene.h','include/visions/compute.h','include/visions/app.h','include/visions/build.h',
        'include/visions/population/common.h','include/visions/population/voxel_projection.h',
        'include/visions/population/signed_quotient_stepper.h','src/population/sine.cpp','src/app/palette.cpp')
    artifacts=[LAB/'build/Release/amber003_tests.exe']+[LAB/'build/target'/n for n in ('candidate.o','reference.o','size-probe.o','reference-size-probe.o')]
    payload={'scope':'Isolated current-M exact cache/math/one-worker candidates; native equality plus target object/ABI/stack metadata; hardware NOT-RUN',
        'worktree_head':subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
        'unchanged_shared_firmware_source_tree_sha256':fingerprint.source_tree_sha256(ROOT),
        'shared_firmware_source_dirty':fingerprint.source_tree_dirty(ROOT),
        'lineage':source,'files_sha256':retained,'shared_helpers_sha256':{n:sha(ROOT/n) for n in helpers},
        'built_artifacts':[dict(path=p.relative_to(ROOT).as_posix(),bytes=p.stat().st_size,sha256=sha(p)) for p in artifacts],
        'tree_fingerprint_rule':'SHA256(sorted repository-relative retained path+TAB+fileSHA256+LF); excludes provenance itself and ignored build tree',
        'tree_fingerprint_sha256':hashlib.sha256(''.join(n+'\t'+h+'\n' for n,h in sorted(retained.items())).encode()).hexdigest()}
    (LAB/'evidence/provenance.json').write_text(json.dumps(payload,indent=2)+'\n',encoding='utf8',newline='\n')
    print(f'Recorded {len(retained)} retained files, {len(helpers)} shared helper hashes and {len(artifacts)} artifacts')

if __name__=='__main__':main()
