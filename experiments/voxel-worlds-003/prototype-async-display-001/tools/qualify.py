"""Freeze current native Session/bridge checks and private input replay."""
from pathlib import Path
import argparse,hashlib,json,subprocess,shutil
LAB=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);p.add_argument('--build',required=True);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=False)
 build=LAB/a.build
 if not build.resolve().is_relative_to(LAB) or not build.name.startswith('build'):raise ValueError('isolated build path required')
 if build.exists():raise FileExistsError('Use fresh native build path')
 spec=json.loads((LAB/'source-inputs.json').read_text());replayed=0
 for source in (LAB/'frozen/actor').rglob('*'):
  if not source.is_file():continue
  rel=source.relative_to(LAB/'frozen/actor').as_posix();name=rel.replace('async_probe_kernel','async_display_kernel');expected=source.read_text().replace('async_probe_kernel','async_display_kernel').replace('VISIONS_ASYNC_ADMISSION_EXPERIMENT','VISIONS_ASYNC_DISPLAY_EXPERIMENT').replace('VISIONS_ASYNC_ADMISSION_HOST_MODEL','VISIONS_ASYNC_DISPLAY_HOST_MODEL')
  assert sha(source)==spec['inputs_sha256']['experiments/voxel-worlds-003/prototype-async-admission-001/overlay/src/platform/esp32/async_admission/private/'+rel]
  assert (LAB/'private'/name).read_bytes()==expected.encode();assert sha(LAB/'private'/name)==spec['generated_sha256']['private/'+name];replayed+=1
 for source in (LAB/'frozen/shared/include').rglob('*'):
  if source.is_file():assert sha(source)==spec['inputs_sha256']['experiments/voxel-worlds-003/prototype-amber-grain-lut-001/frozen/include/'+source.relative_to(LAB/'frozen/shared/include').as_posix()]
 inputs={p.relative_to(LAB).as_posix():sha(p) for p in LAB.rglob('*') if p.is_file() and not any(x.startswith('build') or x in ('evidence','__pycache__') for x in p.relative_to(LAB).parts)}
 cmake=shutil.which('cmake') or 'C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
 commands=[]
 for command in ([cmake,'-S',str(LAB),'-B',str(build),'-G','Visual Studio 17 2022','-A','x64'],[cmake,'--build',str(build),'--config','Release','--parallel','3']):
  r=subprocess.run(command,cwd=LAB,text=True,encoding='utf8',capture_output=True,timeout=120);commands.append(dict(command=command,exit=r.returncode,stdout=r.stdout,stderr=r.stderr));assert r.returncode==0,r.stdout+r.stderr
 exe=build/'Release/display_tests.exe';r=subprocess.run([str(exe)],cwd=LAB,text=True,encoding='utf8',capture_output=True,timeout=120);commands.append(dict(command=[str(exe)],exit=r.returncode,stdout=r.stdout,stderr=r.stderr))
 (out/'commands.jsonl').write_text(''.join(json.dumps(command)+'\n' for command in commands),encoding='utf8')
 (out/'native.log').write_text(r.stdout+r.stderr,encoding='utf8');assert r.returncode==0,r.stdout+r.stderr
 assert 'full_RGB565_frames=240 supplied_contexts=600 held-strip-lease-checks=8400 sink_failure_routes=7' in r.stdout
 assert all(sha(LAB/name)==value for name,value in inputs.items())
 receipt=dict(outcome='PASS',scope='Native real host producer, frozen slow sequential oracle and fieldwise real-Sink interface; not target execution',inputs_sha256=inputs,private_replayed_files=replayed,executable_sha256=sha(exe),native_log_sha256=sha(out/'native.log'),source_base=spec['base_commit'],full_rgb565_frames=240,supplied_contexts=600,held_strip_lease_checks=8400,io_failure_routes=7,finite_demo_frames=16)
 (out/'results.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8');print('PASS exact native display, private replay',replayed)
if __name__=='__main__':main()
