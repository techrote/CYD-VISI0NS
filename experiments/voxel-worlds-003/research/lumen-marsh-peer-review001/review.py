"""Read-only frozen Marsh review; fresh native/geometry and extra GCC deps."""
from pathlib import Path
import hashlib,json,os,struct,subprocess
HERE=Path(__file__).resolve().parent;LAB=HERE.parents[1]/'prototype-lumen-marsh001';ROOT=HERE.parents[3]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 out=HERE/'evidence';out.mkdir(exist_ok=False);spec=json.loads((LAB/'evidence/provenance-001.json').read_text());assert len(spec['files'])==126
 for name,entry in spec['files'].items():assert sha(LAB/name)==entry['sha256'] and (LAB/name).stat().st_size==entry['bytes'],name
 tree=hashlib.sha256(json.dumps(spec['files'],sort_keys=True,separators=(',',':')).encode()).hexdigest();assert tree==spec['inventory_sha256']
 before={name:sha(LAB/name) for name in spec['files']};records=[]
 def run(cmd,timeout=180):
  p=subprocess.run(list(map(str,cmd)),cwd=ROOT,text=True,encoding='utf8',capture_output=True,timeout=timeout);records.append(dict(command=list(map(str,cmd)),exit=p.returncode,stdout=p.stdout,stderr=p.stderr));assert p.returncode==0,p.stdout+p.stderr;return p.stdout
 cmake=Path('C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe')
 for source,build in ((LAB,HERE/'build-native'),(HERE,HERE/'build-geometry')):
  assert not build.exists();run([cmake,'-S',source,'-B',build,'-G','Visual Studio 17 2022','-A','x64']);run([cmake,'--build',build,'--config','Release','--parallel','2'])
 native=run([HERE/'build-native/Release/lumen_tests.exe']);(out/'native.log').write_text(native,encoding='utf8')
 work=run([HERE/'build-native/Release/lumen_workload.exe']);fresh=[json.loads(line) for line in work.splitlines()];old=[json.loads(line) for line in (LAB/'evidence/workload-001.jsonl').read_text().splitlines()];assert fresh==old and len(fresh)==24
 (out/'workload.jsonl').write_text(work,encoding='utf8');geometry=run([HERE/'build-geometry/Release/geometry.exe']);(out/'geometry.log').write_text(geometry,encoding='utf8')
 # Extra target compile adds system-header/compiler binding absent from the
 # original no-depfile probe. -MD does not change executable code generation.
 tool=Path.home()/'.platformio/packages/toolchain-xtensa-esp32/bin';cc=tool/'xtensa-esp32-elf-g++.exe';target=out/'target';target.mkdir();deps={};objects={}
 flags=['-std=gnu++17','-O3','-fno-rtti','-fno-exceptions','-fstack-usage','-DARDUINO=10819','-DARDUINO_ARCH_ESP32=1','-DVISIONS_ESP32=1','-I',LAB/'include','-I',LAB/'frozen/include','-Wall','-Wextra']
 for name,source in [('lumen','src/lumen_marsh.cpp'),('sine','frozen/sine.cpp'),('size-probe','target/size_probe.cpp')]:
  run([cc,*flags,'-MD','-MF',target/(name+'.d'),'-c',LAB/source,'-o',target/(name+'.o')]);obj=target/(name+'.o');original=LAB/'evidence/retained-target-002'/(name+'.o');objects[name]=dict(fresh_sha256=sha(obj),retained_sha256=sha(original),byte_identical=obj.read_bytes()==original.read_bytes())
  assert obj.read_bytes()[:4]==b'\x7fELF' and struct.unpack_from('<H',obj.read_bytes(),16)[0]==1
  for token in (target/(name+'.d')).read_text().replace('\\\n',' ').split(': ',1)[1].replace('\\ ','\0').split():
   p=Path(token.replace('\0',' '));p=p if p.is_absolute() else ROOT/p;deps[str(p.resolve())]=sha(p)
 symbols=run([tool/'xtensa-esp32-elf-nm.exe','-C','-S',target/'lumen.o']);(out/'target-symbols.txt').write_text(symbols)
 for root in ('updateBatch','renderSpan','stateHash','makeLumenMarsh','project('):assert root in symbols,root
 size=run([tool/'xtensa-esp32-elf-size.exe',target/'lumen.o',target/'sine.o']);(out/'target-size.txt').write_text(size)
 for local,entry in json.loads((LAB/'frozen/origins.json').read_text()).items():
  raw=subprocess.check_output(['git','-C',str(ROOT),'show',entry['source_commit']+':'+entry['source_path']]);assert raw==(LAB/local).read_bytes()
 assert before=={name:sha(LAB/name) for name in before},'frozen specimen changed'
 (out/'commands.jsonl').write_text(''.join(json.dumps(record)+'\n' for record in records),encoding='utf8')
 receipt=dict(outcome='PASS',scope='Independent frozen source/native/geometry/real-GCC-object/dependency review; no ports, PIO or physical timing',frozen_files=126,frozen_tree=tree,original_hashes_unchanged=before,workload_pairs_reproduced=24,target_objects=objects,compiler_sha256=sha(cc),compiler_dependencies=deps,dependency_count=len(deps),review_inputs={p.name:sha(p) for p in (HERE/'review.py',HERE/'geometry.cpp',HERE/'CMakeLists.txt')},nonblocking_note='Horizontal constant256 uses doubled pixel offset: effective focal128px; vertical quarter-height focal64 implies256px physical. Preserve visuals, clarify documentation.',artifacts={str(p.relative_to(out)):sha(p) for p in out.rglob('*') if p.is_file()})
 (out/'results.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8');print('PASS126 frozenfiles, native+24workload pairs, fullQ8route/coverage/concurrentrender and targetobjects;',len(deps),'dependencies')
if __name__=='__main__':main()
