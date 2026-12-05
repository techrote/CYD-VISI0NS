"""Freeze/recheck isolated Lumen source/artifacts, never shared firmware inputs."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
HERE=Path(__file__).resolve().parents[1];ROOT=HERE.parents[2]
BASE='3c8744f8eab50fea86a4654105c34ef2fd539aea'
ORIGINS={
 'frozen/include/visions/scene.h':'include/visions/scene.h',
 'frozen/include/visions/compute.h':'include/visions/compute.h',
 'frozen/include/visions/build.h':'include/visions/build.h',
 'frozen/include/visions/population/common.h':'include/visions/population/common.h',
 'frozen/include/visions/population/voxel_projection.h':'include/visions/population/voxel_projection.h',
 'frozen/sine.cpp':'src/population/sine.cpp',
}
def digest(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def observe(path):return dict(bytes=Path(path).stat().st_size,sha256=digest(path))
def main():
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--check',action='store_true');args=parser.parse_args();receipt=HERE/'evidence/provenance-001.json'
 if args.check:
  old=json.loads(receipt.read_text())
  for name,expected in old['files'].items():assert observe(HERE/name)==expected,name
  assert hashlib.sha256(json.dumps(old['files'],sort_keys=True,separators=(',',':')).encode()).hexdigest()==old['inventory_sha256']
  print(f"PASS {len(old['files'])} retained files; {old['inventory_sha256']}; no hardware/FPS claim");return
 assert not receipt.exists(),'Never rewrite a frozen checkpoint; make a separate receipt'
 origins={}
 for local,source in ORIGINS.items():
  original=subprocess.run(['git','show',BASE+':'+source],cwd=ROOT,capture_output=True,check=True).stdout
  assert original==(HERE/local).read_bytes(),local
  origins[local]=dict(source_commit=BASE,source_path=source,bytes=len(original),sha256=hashlib.sha256(original).hexdigest(),comparison='RAW BYTES IDENTICAL')
 (HERE/'frozen/origins.json').write_text(json.dumps(origins,indent=2)+'\n')
 artifact_map={}
 for source in [*sorted((HERE/'build/target-002').glob('*.o')),*sorted((HERE/'build/target-002').glob('*.su')),HERE/'build/Release/lumen_tests.exe',HERE/'build/Release/lumen_workload.exe']:
  folder='retained-native-003' if source.suffix=='.exe' else 'retained-target-002'
  destination=HERE/'evidence'/folder/source.name;destination.parent.mkdir(exist_ok=True);shutil.copyfile(source,destination);assert observe(source)==observe(destination)
  artifact_map[str(destination.relative_to(HERE)).replace('\\','/')]=dict(generated_path=str(source),**observe(source))
 files={str(p.relative_to(HERE)).replace('\\','/'):observe(p) for p in sorted(HERE.rglob('*')) if p.is_file() and 'build' not in p.relative_to(HERE).parts and '__pycache__' not in p.parts and p!=receipt}
 tree=hashlib.sha256(json.dumps(files,sort_keys=True,separators=(',',':')).encode()).hexdigest()
 result=dict(schema=1,scope='ISOLATED NATIVE/CLASSIC OBJECT SPECIMEN; physically unqualified; no FPS claim',
  git_head_at_checkpoint=subprocess.run(['git','rev-parse','HEAD'],cwd=ROOT,text=True,capture_output=True,check=True).stdout.strip(),
  source_status='New isolated work; HEAD alone does not reproduce it; exact source inputs retained here',
  snapshot_base=BASE,files=files,retained_artifacts=artifact_map,inventory_sha256=tree,
  qualification=dict(native='ctest001 PASS; 1782 state+918 full RGB565 pairs; 24 extra workload pairs',target='GCC8.4 O3 ET_REL compile/ABI only',sanitizers='NOT RUN on Windows',physical='NOT RUN',fps='NOT MEASURED'))
 receipt.write_text(json.dumps(result,indent=2)+'\n');print(f"FROZEN {len(files)} files; {tree}; six raw-identical snapshots; no hardware")
if __name__=='__main__':main()
