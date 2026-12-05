"""PR35/36 source-bound detached-worktree native checks; no hardware."""
from pathlib import Path
import hashlib,json,os,re,subprocess

HERE=Path(__file__).resolve().parent
ROOT=Path('C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001')
SOURCE=Path('C:/cyd-diviner/CYD-VISI0NS-pr-review-c')

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    out=HERE/'native-baseline-001';out.mkdir(parents=True,exist_ok=False)
    build=SOURCE/'build-pr-c-001';assert not build.exists()
    cmake=re.search(r'^CMAKE_COMMAND:INTERNAL=(.+)$',(ROOT/'build-stormglass-lmn/CMakeCache.txt').read_text(),re.M)[1]
    ctest=str(Path(cmake).with_name('ctest.exe'))
    head=subprocess.check_output(['git','rev-parse','HEAD'],cwd=SOURCE,text=True).strip()
    assert head=='594f8a2c6170f828c1e77f1887ea476d6157981c'
    names=['CMakeLists.txt','include/visions/scene.h','include/visions/population/common.h','include/visions/population/voxel_projection.h',
           'include/visions/population/nimbus_voxel.h','include/visions/population/radiance_voxel.h',
           'src/population/nimbus_voxel.cpp','src/population/radiance_voxel.cpp','src/population/population.cpp',
           'tests/population/test_nimbus_voxel.cpp','tests/population/test_radiance_voxel.cpp',
           'tools/evaluate.py','tools/gallery.py','tools/voxel_renaissance_gallery.py']
    inputs={name:sha(SOURCE/name) for name in names}
    records=[];outcome='FAIL'
    commands=[[cmake,'-S',str(SOURCE),'-B',str(build),'-G','Visual Studio 17 2022','-A','x64'],
              [cmake,'--build',str(build),'--config','Release','--parallel','2','--target','visions','nimbus_voxel_tests','radiance_voxel_tests'],
              [ctest,'--test-dir',str(build),'-C','Release','-R','^(nimbus|radiance)_voxel_','--output-on-failure','--parallel','2'],
              [str(build/'Release/visions.exe'),'list']]
    try:
        for command in commands:
            run=subprocess.run(command,cwd=SOURCE,env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1',PYTHONIOENCODING='utf-8'),capture_output=True,text=True,encoding='utf-8',timeout=600)
            records.append(dict(command=command,exit_code=run.returncode,stdout=run.stdout,stderr=run.stderr))
            (out/'commands.jsonl').write_text(''.join(json.dumps(row)+'\n' for row in records),encoding='utf-8',newline='\n')
            if run.returncode:raise RuntimeError(run.stdout+run.stderr)
        assert all(sha(SOURCE/name)==value for name,value in inputs.items())
        outcome='PASS'
    finally:
        artifacts={name:sha(build/'Release'/name) for name in ('visions.exe','visions_core.lib','nimbus_voxel_tests.exe','radiance_voxel_tests.exe') if (build/'Release'/name).exists()}
        (out/'results.json').write_text(json.dumps(dict(outcome=outcome,scope='Detached exactPR36 native MSVC Release; no target FPS/physical claim',
             source_commit=head,build=str(build),inputs_sha256=inputs,artifact_sha256=artifacts),indent=2)+'\n',encoding='utf-8',newline='\n')
    print(records[-2]['stdout']);print('PASS source-bound baseline; native only')

if __name__=='__main__':main()
