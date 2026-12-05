"""Real classic ESP32 O3 ET_REL source/ABI/stack check; no PIO/port/image."""
from pathlib import Path
import argparse,hashlib,json,struct,subprocess
LAB=Path(__file__).resolve().parents[1]
FIELDS=('session_bytes','start_bytes','packet_bytes','frame_bytes','finite_result_bytes','sink_bridge_bytes','control_bytes','control_alignment','producer_stack_request','tcb_api_bytes','primary_bytes','back_bytes')
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=False)
 packages=Path.home()/'.platformio/packages';sdk=packages/'framework-arduinoespressif32/tools/sdk/esp32';tool=packages/'toolchain-xtensa-esp32/bin';cc=tool/'xtensa-esp32-elf-g++.exe'
 includes=[LAB/'include',LAB/'private',LAB/'private/frozen/include',LAB/'frozen/shared/include',sdk/'qio_qspi/include']
 includes+=sorted(d for d in (sdk/'include').rglob('*') if d.is_dir() and d.name in ('include','platform_include','esp32'))
 for name in ('FreeRTOSConfig.h','portmacro.h'):
  for path in (sdk/'include').rglob(name):includes.extend((path.parent,path.parent.parent))
 flags=['-std=gnu++17','-O3','-mlongcalls','-mtext-section-literals','-fno-exceptions','-fno-rtti','-ffunction-sections','-fdata-sections','-fstack-usage','-DARDUINO=10819','-DARDUINO_ARCH_ESP32=1','-DESP32=1','-DESP_PLATFORM=1','-DDOUBLE_INDEX_FREERTOS=1','-DVISIONS_ASYNC_DISPLAY_EXPERIMENT=1']+[x for path in dict.fromkeys(includes) for x in ('-I',str(path))]
 records=[];deps={};outcome='FAIL';resources={}
 def run(cmd):
  r=subprocess.run(list(map(str,cmd)),cwd=LAB,text=True,encoding='utf8',capture_output=True);records.append(dict(command=list(map(str,cmd)),exit=r.returncode,stdout=r.stdout,stderr=r.stderr))
  if r.returncode:raise RuntimeError(r.stdout+r.stderr)
  return r.stdout+r.stderr
 try:
  for name,source in [('session','src/session.cpp'),('finite','src/finite.cpp'),('engine','src/engine.cpp'),('pipeline','private/frozen/pipeline.cpp'),('resource','target/resource.cpp')]:
   run([cc,*flags,'-MD','-MF',out/(name+'.d'),'-c',LAB/source,'-o',out/(name+'.o')])
  symbols=run([tool/'xtensa-esp32-elf-nm.exe','-C','-S',out/'session.o',out/'finite.o',out/'engine.o',out/'pipeline.o']);(out/'symbols.txt').write_text(symbols)
  for root in ('Session::begin','Session::prepare','Session::presentAndPromote','Session::stop','runFinite','Engine::present','Pipeline::present'):
   assert root in symbols,root
  run([tool/'xtensa-esp32-elf-objcopy.exe','--dump-section','.lab_sizes='+str(out/'sizes.bin'),out/'resource.o'])
  resources=dict(zip(FIELDS,struct.unpack('<'+'I'*len(FIELDS),(out/'sizes.bin').read_bytes())))
  assert resources['control_bytes']==2272 and resources['primary_bytes']==101376 and resources['back_bytes']==76800
  for depfile in out.glob('*.d'):
   for token in depfile.read_text().replace('\\\n',' ').split(': ',1)[1].replace('\\ ','\0').split():
    path=Path(token.replace('\0',' '));path=path if path.is_absolute() else LAB/path;deps[str(path.resolve())]=sha(path)
  assert any('toolchain-xtensa-esp32' in k and '/include/' in k.replace('\\','/') for k in deps),'system header dependencies missing'
  (out/'session-disassembly.txt').write_text(run([tool/'xtensa-esp32-elf-objdump.exe','-d','-C',out/'session.o',out/'finite.o']))
  outcome='PASS';print(json.dumps(resources,indent=2))
 finally:
  (out/'commands.jsonl').write_text(''.join(json.dumps(r)+'\n' for r in records),encoding='utf8')
  inputs={p.relative_to(LAB).as_posix():sha(p) for p in LAB.rglob('*') if p.is_file() and not any(x.startswith('build') or x in ('evidence','__pycache__') for x in p.relative_to(LAB).parts)}
  receipt=dict(outcome=outcome,scope='Classic ESP32 real SDK/GCC O3 ET_REL objects only; no full app/link, allocation, installation or timing',resources=resources,compiler_sha256=sha(cc),compiler_dependencies=deps,inputs_sha256=inputs,artifacts={p.name:sha(p) for p in out.iterdir() if p.is_file()})
  (out/'results.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8')
if __name__=='__main__':main()
