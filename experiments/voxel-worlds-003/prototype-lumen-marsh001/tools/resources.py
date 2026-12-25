"""Record object/ABI/count evidence; no firmware or runtime/FPS inference."""
import csv
import hashlib
import json
from pathlib import Path
import re
import subprocess

HERE=Path(__file__).resolve().parents[1]
def digest(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def observed(p):return dict(path=str(Path(p).resolve()),bytes=Path(p).stat().st_size,sha256=digest(p))
def main():
 target=HERE/'build/target-002';tool=Path.home()/'.platformio/packages/toolchain-xtensa-esp32/bin'
 nm=subprocess.run([str(tool/'xtensa-esp32-elf-nm.exe'),'-S','--size-sort',str(target/'size-probe.o')],capture_output=True,text=True,check=True).stdout
 sizes={name:int(size,16) for size,name in re.findall(r'^\S+\s+([0-9a-f]+)\s+B\s+(Lumen\w+SizeProbe)$',nm,re.M)}
 assert sizes==dict(LumenPointerJobSizeProbe=4,LumenReciprocalSizeProbe=218,LumenSkySizeProbe=240,LumenObjectSizeProbe=300,LumenArenaSizeProbe=101376)
 symbols=(HERE/'evidence/target-symbols-002.txt').read_text()
 for name in ('updateBatch(', 'renderSpan(', 'stateHash(', 'init(', 'makeLumenMarsh(', 'project('):assert name in symbols,name
 workload=[json.loads(row) for row in (HERE/'evidence/workload-001.jsonl').read_text().splitlines()]
 assert len(workload)==24 and {(r['preset'],r['pose']) for r in workload}=={(p,i) for p in range(3) for i in range(8)}
 assert all(r['pixel_writes']==76800 and r['optimized_samples']<=11520 and r['scope']=='NATIVE OPERATIONS NOT TARGET TIMING' for r in workload)
 with (HERE/'evidence/workload-001.csv').open('x',newline='') as stream:
  writer=csv.DictWriter(stream,fieldnames=list(workload[0]));writer.writeheader();writer.writerows(workload)
 samples=[(1-r['optimized_samples']/r['reference_samples'])*100 for r in workload]
 quotients=[(1-r['optimized_quotients']/r['reference_quotients'])*100 for r in workload]
 result=dict(scope='CLASSIC LX6 OBJECT/ABI + HOST OPERATION EVIDENCE ONLY; physically unqualified',
  arena=dict(height_bytes=16384,packed_material_bytes=8192,native_index_bytes=76800,total_bytes=101376),
  abi=sizes,native_object_bytes=328,target_size_columns=dict(lumen_text=13817,sine_text=512,data=0,bss=0,
    meaning='ET_REL size text includes readonly data; not linked firmware size; size-probe BSS arrays never linked/allocated'),
  stacks=(target/'lumen.su').read_text().splitlines(),
  operations=dict(cases=24,max_depth=108,step=3,columns=320,worst_sample_bound=11520,pixels_written=76800,
    observed_samples_min=min(r['optimized_samples'] for r in workload),observed_samples_max=max(r['optimized_samples'] for r in workload),
    sample_visits_avoided_percent_min=min(samples),sample_visits_avoided_percent_max=max(samples),
    quotient_calculations_avoided_percent_min=min(quotients),quotient_calculations_avoided_percent_max=max(quotients),
    meaning='Same final native pixels/state in each compared case; operation reductions are not cycle/FPS measurements'),
  files=[observed(p) for p in [target/'lumen.o',target/'sine.o',target/'size-probe.o',target/'lumen.su',tool/'xtensa-esp32-elf-g++.exe',HERE/'evidence/workload-001.jsonl']])
 (HERE/'evidence/resources-001.json').write_text(json.dumps(result,indent=2)+'\n')
 print('PASS target ABI300B/arena101376B and24 exact native workload cases; no FPS claim')
if __name__=='__main__':main()
