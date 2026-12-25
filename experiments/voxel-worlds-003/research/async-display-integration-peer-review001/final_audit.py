"""Bind final frozen wrapper inventory and replay generator in private storage."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import sys

HERE=Path(__file__).resolve().parent
SOURCE=HERE.parents[3]/'experiments/voxel-worlds-003/prototype-async-display-integration-001'
CORE=SOURCE.parent/'prototype-async-display-001'

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    inventory=SOURCE/'evidence/provenance-002.json'
    value=json.loads(inventory.read_text())
    assert len(value['files'])==value['file_count']==484
    for name,row in value['files'].items():
        path=SOURCE/name
        assert dict(bytes=path.stat().st_size,sha256=sha(path))==row,name
    tree=hashlib.sha256(''.join(f'{name}\0{row["sha256"]}\n' for name,row in value['files'].items()).encode()).hexdigest()
    assert tree==value['inventory_tree_sha256']=='ce0f63a43151952e4df5f698089947a4fc6452b271b5e5e2cb746e3b84344bea'
    public=CORE/'frozen/shared/include';count=0
    for path in public.rglob('*'):
        if path.is_file():assert sha(path)==sha(SOURCE/'base/include'/path.relative_to(public));count+=1
    assert count==value['public_headers_byte_identical_to_core']==27
    assert json.loads((SOURCE/'evidence/bounds-002/results.json').read_text())==json.loads((HERE/'bounds-replay001/results.json').read_text())
    host=json.loads((SOURCE/'evidence/host-002/results.json').read_text())
    for name,expected in host['input_sha256'].items():assert sha(SOURCE/name)==expected,name
    for name,expected in host['artifact_sha256'].items():assert sha(Path(host['build'])/'Release'/name)==expected,name
    # Explicit actual saved-scene string-width regression in the final output.
    bound=json.loads((SOURCE/'evidence/bounds-002/results.json').read_text())
    end=next(json.loads(line) for line in bound['bounded_lines'] if json.loads(line)['type']=='async_display_end')
    assert end['saved_scene']=='s'*47 and all(k in end for k in ('released','back_allocated','started'))
    # Replaying the author's generator never writes its frozen source folder.
    copy=HERE/'build-generator001';assert not copy.exists() and copy.is_relative_to(HERE)
    copy.mkdir()
    for name in ('base','overlay'):shutil.copytree(SOURCE/name,copy/name)
    for name in ('generate.py','base-inputs.json','main-adapter.inc'):shutil.copyfile(SOURCE/name,copy/name)
    run=subprocess.run([sys.executable,str(copy/'generate.py')],cwd=copy,capture_output=True,text=True,encoding='utf-8',
                       env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1'),timeout=60)
    assert run.returncode==0,run.stdout+run.stderr
    for name in ('async-display.patch','overlay-inputs.json'):assert (copy/name).read_bytes()==(SOURCE/name).read_bytes(),name
    for name,row in value['files'].items():assert sha(SOURCE/name)==row['sha256'],name
    result=dict(result='PASS',scope='Final484-file frozen inventory,27 unchanged public headers and isolated generator replay; no ports/candidate writes',
                provenance_path=str(inventory),provenance_sha256=sha(inventory),inventory_tree_sha256=tree,
                files_verified=484,public_headers_verified=count,generator_command=[sys.executable,str(copy/'generate.py')],
                generator_stdout=run.stdout,generator_stderr=run.stderr,
                bounds_replay_byte_values_equal=True,saved_scene_47B_regression=True,
                nonblocking_note='Frozen README has mojibake in COUNT multiplication/minus typography; adopt ASCII formulas when integrating docs; no compiled issue')
    (HERE/'final-checks.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
    print('PASS final484 inventory/27 public headers/host artifacts/bounds equality/47-byte saved scene/isolated byte-identical generator replay')

if __name__=='__main__':main()
