"""Fresh source-bound native controller/actual-main/macro-off qualification."""
from pathlib import Path
import argparse,hashlib,json,shutil,subprocess
HERE=Path(__file__).resolve().parent
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);p.add_argument('--build',required=True);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=False);build=HERE/a.build
 if not build.resolve().is_relative_to(HERE) or not build.name.startswith('build') or build.exists():raise ValueError('fresh isolated build required')
 cmake=shutil.which('cmake') or 'C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
 inputs={p.relative_to(HERE).as_posix():sha(p) for p in HERE.rglob('*') if p.is_file() and p.name not in ('README.md','DESIGN.md') and not any(x.startswith(('build','shadow')) or x in ('evidence','__pycache__') for x in p.relative_to(HERE).parts)}
 records=[];outcome='FAIL';artifacts={}
 try:
  commands=[[cmake,'-S',str(HERE),'-B',str(build),'-G','Visual Studio 17 2022','-A','x64'],[cmake,'--build',str(build),'--config','Release','--parallel','3']]+[[str(build/'Release'/name)] for name in ('controller_test.exe','adapter_test.exe','default_test.exe')]
  for cmd in commands:
   r=subprocess.run(cmd,cwd=HERE,text=True,encoding='utf8',capture_output=True,timeout=300);records.append(dict(command=cmd,exit=r.returncode,stdout=r.stdout,stderr=r.stderr))
   if r.returncode:raise RuntimeError(r.stdout+r.stderr)
  assert all(sha(HERE/name)==value for name,value in inputs.items());artifacts={name:sha(build/'Release'/name) for name in ('controller_test.exe','adapter_test.exe','default_test.exe','core.lib','finite_display.lib')};outcome='PASS';print(records[-3]['stdout']);print(records[-2]['stdout'].split('END_SYNTHETIC_DISPLAY_UART')[-1]);print(records[-1]['stdout'])
 finally:
  (out/'commands.jsonl').write_text(''.join(json.dumps(record)+'\n' for record in records),encoding='utf8')
  (out/'results.json').write_text(json.dumps(dict(outcome=outcome,scope='Fresh native controller/actual generated non-OTA main/macro-off; synthetic hardware timing/heap only',build=str(build),input_sha256=inputs,artifact_sha256=artifacts),indent=2)+'\n',encoding='utf8')
if __name__=='__main__':main()
