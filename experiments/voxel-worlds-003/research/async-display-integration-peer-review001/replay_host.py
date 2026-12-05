"""Fresh read-only wrapper host replay; build/output only this review folder."""
from pathlib import Path
import hashlib
import json
import os
import re
import subprocess

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
SOURCE=ROOT/'experiments/voxel-worlds-003/prototype-async-display-integration-001'

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    original=json.loads((SOURCE/'evidence/host-002/results.json').read_text())
    inputs=original['input_sha256']
    for name,value in inputs.items():assert sha(SOURCE/name)==value,name
    cmake=re.search(r'^CMAKE_COMMAND:INTERNAL=(.+)$',(ROOT/'build-stormglass-lmn/CMakeCache.txt').read_text(),re.M)[1]
    build=HERE/'build-host001';assert not build.exists()
    commands=[[cmake,'-S',str(SOURCE),'-B',str(build),'-G','Visual Studio 17 2022','-A','x64'],
              [cmake,'--build',str(build),'--config','Release','--parallel','3']]
    commands.extend([str(build/'Release'/name)] for name in ('controller_test.exe','adapter_test.exe','default_test.exe'))
    records=[];outcome='FAIL'
    try:
        for command in commands:
            run=subprocess.run(command,cwd=HERE,env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1',PYTHONIOENCODING='utf-8'),
                               capture_output=True,text=True,encoding='utf-8',timeout=300)
            records.append(dict(command=command,exit_code=run.returncode,stdout=run.stdout,stderr=run.stderr))
            if run.returncode:raise RuntimeError(run.stdout+run.stderr)
        for name,value in inputs.items():assert sha(SOURCE/name)==value,name
        outcome='PASS'
    finally:
        (HERE/'host-commands.jsonl').write_text(''.join(json.dumps(row)+'\n' for row in records),encoding='utf-8',newline='\n')
        result=dict(outcome=outcome,scope='Fresh independent native replay; synthetic hardware/clock; no ports or device timing',
                    author_receipt_sha256=sha(SOURCE/'evidence/host-002/results.json'),input_sha256=inputs,
                    artifact_sha256={name:sha(build/'Release'/name) for name in ('core.lib','finite_display.lib','controller_test.exe','adapter_test.exe','default_test.exe') if (build/'Release'/name).exists()})
        (HERE/'host-results.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
    for record in records[-3:]:print(record['stdout'].split('END_SYNTHETIC_DISPLAY_UART')[-1].strip())

if __name__=='__main__':main()
