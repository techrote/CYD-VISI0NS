"""Build/test the isolated async prototype and retain exact host provenance."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--cmake',type=Path);p.add_argument('--output',type=Path,required=True)
    args=p.parse_args();args.output=args.output.resolve();args.output.mkdir(parents=True,exist_ok=False)
    cmake=args.cmake or shutil.which('cmake')
    if not cmake:cmake=re.search(r'^CMAKE_COMMAND:INTERNAL=(.+)$',(ROOT/'build-stormglass-lmn/CMakeCache.txt').read_text(),re.M)[1]
    build=HERE/'build';configure=[str(cmake),'-S',str(HERE),'-B',str(build),'-DCMAKE_BUILD_TYPE=Release']
    if os.name=='nt':configure+=['-G','Visual Studio 17 2022']
    exe=build/'Release/double_index_test.exe' if os.name=='nt' else build/'double_index_test'
    sync_exe=build/'Release/sync_model_test.exe' if os.name=='nt' else build/'sync_model_test'
    commands=[configure,[str(cmake),'--build',str(build),'--config','Release'],[str(exe)],[str(sync_exe)]]
    sources={p.relative_to(HERE).as_posix():sha(p) for p in HERE.rglob('*') if p.is_file() and
        'build' not in p.relative_to(HERE).parts and 'evidence' not in p.relative_to(HERE).parts and '__pycache__' not in p.parts and
        (p.suffix in ('.cpp','.h','.inc','.py') or p.name in ('CMakeLists.txt','source-provenance.json'))}
    results=[];outcome='FAIL'
    try:
        for command in commands:
            result=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,encoding='utf-8',timeout=180)
            results.append(dict(command=command,exit=result.returncode,stdout=result.stdout,stderr=result.stderr))
            if result.returncode:raise RuntimeError(result.stdout+'\n'+result.stderr)
        if any(sha(HERE/name)!=value for name,value in sources.items()):raise RuntimeError('prototype source changed during build/test')
        outcome='PASS';print(results[-2]['stdout']);print(results[-1]['stdout'])
    finally:
        (args.output/'commands.jsonl').write_text(''.join(json.dumps(r)+'\n' for r in results),encoding='utf-8')
        (args.output/'results.json').write_text(json.dumps(dict(outcome=outcome,
            scope='ISOLATED HOST ASYNC/EXACTNESS/LIFETIME TEST; no CYD allocation, core-affinity, bandwidth or FPS result',
            source_sha256=sources,executable_sha256=sha(exe) if exe.exists() else None,sync_model_executable_sha256=sha(sync_exe) if sync_exe.exists() else None,
            source_provenance_sha256=sha(HERE/'source-provenance.json')),indent=2)+'\n',encoding='utf-8')
if __name__=='__main__':main()
