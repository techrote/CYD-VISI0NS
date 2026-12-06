"""Compile exact PR scene TUs/ABI probes with classic LX6 O3, without PIO/ports."""
import hashlib,json,re,subprocess
from pathlib import Path
BASE=Path('C:/cyd-diviner/CYD-VISI0NS-pr-review-b')
OUT=Path(__file__).resolve().parent
BIN=Path.home()/'.platformio/packages/toolchain-xtensa-esp32/bin'
compiler=BIN/'xtensa-esp32-elf-g++.exe';nm=BIN/'xtensa-esp32-elf-nm.exe';size=BIN/'xtensa-esp32-elf-size.exe'
specs=((32,'kinetic','Kinetic'),(33,'aether','Aether'),(34,'hydro','Hydro'))
def observed(p):return dict(path=str(p),bytes=p.stat().st_size,sha256=hashlib.sha256(p.read_bytes()).hexdigest())
for n,name,cls in specs:
 root=BASE/f'pr-{n}';dest=root/'review/target-001';dest.mkdir(parents=True,exist_ok=False)
 source=root/f'src/population/{name}_voxel.cpp';probe=dest/'size_probe.cpp'
 probe.write_text(f'#include "{source.as_posix()}"\nnamespace visions {{ namespace population {{ extern "C" {{ unsigned char Pr{n}ObjectSizeProbe[sizeof({cls})]; }} }} }}\n')
 commands=[]
 for src,out in ((source,dest/'scene.o'),(probe,dest/'size_probe.o')):
  cmd=[str(compiler),'-std=gnu++17','-O3','-fno-rtti','-fno-exceptions','-fstack-usage','-DARDUINO=10819','-DARDUINO_ARCH_ESP32=1','-DVISIONS_ESP32=1','-I',str(root/'include'),'-Wall','-Wextra','-c',str(src),'-o',str(out)]
  result=subprocess.run(cmd,capture_output=True,text=True);commands.append(dict(command=cmd,exit=result.returncode,stdout=result.stdout,stderr=result.stderr));assert result.returncode==0,result.stderr
 syms=subprocess.run([str(nm),'-S','--size-sort',str(dest/'size_probe.o')],capture_output=True,text=True,check=True).stdout
 match=re.search(r'\S+\s+([0-9a-f]+)\s+B\s+Pr\d+ObjectSizeProbe',syms);assert match
 listing=subprocess.run([str(nm),'-C','-S',str(dest/'scene.o')],capture_output=True,text=True,check=True).stdout
 for method in ('update(', 'renderSpan(', 'stateHash(', 'init('):assert method in listing,method
 sizes=subprocess.run([str(size),str(dest/'scene.o')],capture_output=True,text=True,check=True).stdout
 (dest/'symbols.txt').write_text(listing);(dest/'commands.json').write_text(json.dumps(commands,indent=2)+'\n')
 receipt=dict(scope='Exact-head classic LX6 O3 ET_REL/ABI/static frames only; no full firmware/physical result',pr=n,head=json.loads((root/'SNAPSHOT-INPUTS.json').read_text())['exact_head'],object_bytes=int(match[1],16),size_output=sizes,static_frames=(dest/'scene.su').read_text().splitlines(),compiler=observed(compiler),source=observed(source),files=[observed(p) for p in sorted(dest.iterdir()) if p.is_file()])
 (OUT/f'pr-{n}-target-001.json').write_text(json.dumps(receipt,indent=2)+'\n');print(f'PR{n} target PASS object={receipt["object_bytes"]}B\n{sizes}')
