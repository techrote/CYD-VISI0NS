"""Read exact PR commits into new isolated snapshots; no checkout/ports/push."""
from pathlib import Path
import hashlib,io,json,subprocess,zipfile
REPO=Path('C:/cyd-diviner/CYD-VISI0NS-voxel-worlds-001')
OUT=Path('C:/cyd-diviner/CYD-VISI0NS-pr-review-b')
SPECS={32:('60cf14aea9d004315f367162cea8a3aaa0145b9f','kinetic'),33:('da539f625b7120abe6fd1323ebb758536d8bdb67','aether'),34:('4a9e3046ae5a0edf4e09d3192f1298301ceb6339','hydrosphere')}
for number,(commit,family) in SPECS.items():
 target=OUT/f'pr-{number}';target.mkdir(parents=True,exist_ok=False)
 paths=['AGENTS.md','README.md','CMakeLists.txt','cmake','include','src','tests','tools','platformio.ini','partitions.csv','docs/ROADMAP.md','docs/QUALIFICATION.md',f'experiments/{family}-expansion-001']
 data=subprocess.run(['git','archive','--format=zip',commit,'--',*paths],cwd=REPO,capture_output=True,check=True).stdout
 with zipfile.ZipFile(io.BytesIO(data)) as archive:
  for item in archive.infolist():assert (target/item.filename).resolve().is_relative_to(target.resolve()),item.filename
  archive.extractall(target)
 files={str(p.relative_to(target)).replace('\\','/'):dict(bytes=p.stat().st_size,sha256=hashlib.sha256(p.read_bytes()).hexdigest()) for p in sorted(target.rglob('*')) if p.is_file()}
 receipt=dict(pr=number,exact_head=commit,scope='Exact read-only Git archive subset; no .git/no clean firmware qualification',paths=paths,files=files)
 (target/'SNAPSHOT-INPUTS.json').write_text(json.dumps(receipt,indent=2)+'\n')
 print(f'PR{number} {commit}: {len(files)} exact source/test/tool files -> {target}')
