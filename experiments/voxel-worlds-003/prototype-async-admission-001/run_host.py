"""Retain isolated native admission-controller/model checks; no device access."""
import argparse,hashlib,json,os,re,shutil,subprocess
from pathlib import Path
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--output',type=Path,required=True);args=parser.parse_args()
    out=args.output.resolve();out.mkdir(parents=True,exist_ok=False)
    cmake=shutil.which('cmake')
    if not cmake:cmake=re.search(r'^CMAKE_COMMAND:INTERNAL=(.+)$',(ROOT/'build-stormglass-lmn/CMakeCache.txt').read_text(),re.M)[1]
    build=HERE/'build';sources={p.relative_to(HERE).as_posix():sha(p) for p in HERE.rglob('*') if p.is_file() and p!=HERE/'README.md' and not {'build','evidence','__pycache__'}&set(p.relative_to(HERE).parts) and not any(x.startswith('shadow') for x in p.relative_to(HERE).parts)}
    commands=[[cmake,'-S',str(HERE),'-B',str(build),'-G','Visual Studio 17 2022'],[cmake,'--build',str(build),'--config','Release','--parallel','4'],[cmake,'--build',str(build),'--config','Release','--target','test']]
    exe=build/'Release/admission_test.exe';adapter=build/'Release/adapter_test.exe';commands[-1]=[str(exe)];commands.append([str(adapter)])
    records=[];outcome='FAIL'
    try:
        for cmd in commands:
            p=subprocess.run(cmd,cwd=ROOT,text=True,capture_output=True,encoding='utf-8',timeout=240);records.append({'command':cmd,'exit':p.returncode,'stdout':p.stdout,'stderr':p.stderr})
            if p.returncode:raise RuntimeError(p.stdout+'\n'+p.stderr)
        if any(sha(HERE/p)!=s for p,s in sources.items()):raise RuntimeError('inputs changed during execution')
        outcome='PASS';print(records[-2]['stdout']);print(records[-1]['stdout'].split('END_SYNTHETIC_ADAPTER_UART')[-1])
    finally:
        (out/'commands.jsonl').write_text(''.join(json.dumps(r)+'\n' for r in records))
        (out/'results.json').write_text(json.dumps({'outcome':outcome,'scope':'host controller/Engine restore and non-OTA actual-main model, not target admission or timing','input_sha256':sources,'executable_sha256':sha(exe) if exe.exists() else None,'adapter_executable_sha256':sha(adapter) if adapter.exists() else None},indent=2)+'\n')
if __name__=='__main__':main()
