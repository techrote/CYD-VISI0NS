"""Bind independent native checks to frozen candidate and actual shared inputs."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
LAB=HERE.parent/'prototype-voxel-update-batch-002'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def normalized(p):return hashlib.sha256(p.read_text(encoding='utf8').encode()).hexdigest()
def function(source,name):
    match=re.search(r'\b(?:bool|void)\s+'+name+r'\([^)]*\)\s*\{',source)
    if not match:raise ValueError('missing function '+name)
    start=match.start();at=match.end();depth=1
    while depth:
        c=source[at]
        if c in ('"',"'"):
            quote=c;at+=1
            while source[at]!=quote:
                at+=2 if source[at]=='\\' else 1
        elif source.startswith('//',at):at=source.index('\n',at)
        elif source.startswith('/*',at):at=source.index('*/',at)+1
        elif c=='{':depth+=1
        elif c=='}':depth-=1
        at+=1
    return source[start:at]
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--applied',action='store_true');args=parser.parse_args()
    candidate=json.loads((LAB/'evidence/candidate-inputs.json').read_text())
    base=json.loads((LAB/'evidence/base-inputs.json').read_text())
    shared=json.loads((LAB/'evidence/shared-build-inputs-001.json').read_text())['sha256']
    for path,expected in candidate.items():
        if sha(LAB/'candidate'/path)!=expected:raise ValueError('candidate hash changed: '+path)
    expected_actual=candidate if args.applied else base['base_normalized_lf_sha256']
    for path,expected in expected_actual.items():
        if normalized(ROOT/path)!=expected:raise ValueError('actual shared input differs: '+path)
    for path,expected in shared.items():
        if args.applied and path in candidate:continue
        if sha(ROOT/path)!=expected:raise ValueError('unchanged compiled input changed: '+path)
    if not args.applied:subprocess.run(['git','apply','--check',str(LAB/'update-batch-002.patch')],cwd=ROOT,check=True)
    original=(LAB/'base/src/platform/esp32/main.cpp').read_text(encoding='utf8')
    current=(LAB/'candidate/src/platform/esp32/main.cpp').read_text(encoding='utf8')
    hooks={}
    for name in ['verifyRollbackLater','pendingOtaVerification','rejectPendingOta','confirmPendingOtaAfterFrame','startSerialOta']:
        a,b=function(original,name),function(current,name)
        if a!=b:raise ValueError('OTA hook changed: '+name)
        hooks[name]=hashlib.sha256(b.encode()).hexdigest()
    hook='if(!first_frame_presented){first_frame_presented=true;confirmPendingOtaAfterFrame();}'
    if original.count(hook)!=1 or current.count(hook)!=1:raise ValueError('first-frame confirmation hook moved/changed')
    if current.index(hook)<current.index('if(!pipeline.present('):raise ValueError('confirmation precedes displayed first frame')
    for path in ['src/app/app.cpp','include/visions/scene.h','include/visions/app.h',
                 'src/population/stormglass_lmn/named_scene.h',*[f'src/population/stormglass_lmn/v2{x}.inc' for x in 'lmn']]:
        old=HERE.parent/'prototype-voxel-update-batch-001/candidate'/path
        if normalized(old)!=normalized(LAB/'candidate'/path):raise ValueError('reviewed exact batching kernel changed: '+path)
    artifacts={p.name:dict(bytes=p.stat().st_size,sha256=sha(p)) for p in
        [HERE/'build/Release/all_scene_batch.exe',HERE/'build/Release/clock_continuity.exe']}
    records={p.name:sha(p) for p in [HERE/'all-scene-execution-001.log',HERE/'clock-execution-002.log',HERE/'capacity-002.json',LAB/'evidence/tests-001.log']}
    result=dict(status='PASS',scope='Independent candidate/actual-input and native-model provenance; no hardware',
        actual_source_mode='applied candidate' if args.applied else 'matched pre-integration base',
        base_head=base['base_head'],candidate_files_verified=len(candidate),shared_files_verified=len(shared),
        candidate_source_sha256=candidate,patch_sha256=sha(LAB/'update-batch-002.patch'),ota_hooks_unchanged_sha256=hooks,
        review_sources_sha256={p.name:sha(p) for p in sorted(HERE.iterdir())
            if p.is_file() and (p.suffix in ('.cpp','.h','.py') or p.name=='CMakeLists.txt')},
        artifacts=artifacts,execution_receipts_sha256=records,
        clock_model_generated_sha256=sha(HERE/'build/clock_model_body.cpp'))
    path=HERE/('applied-input-review-001.json' if args.applied else 'candidate-input-review-001.json')
    path.write_text(json.dumps(result,indent=2)+'\n',encoding='utf8',newline='\n');print('PASS',len(candidate),'candidate /',len(shared),'shared inputs;',result['actual_source_mode'])
if __name__=='__main__':main()
