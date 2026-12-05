"""Archive independent PR alternatives without selecting their renderer defaults."""
import hashlib
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
LAB = 'experiments/physical-envelope-001/'
INPUTS = json.loads((ROOT / 'docs/merge-inputs.json').read_text())
OUT = ROOT / 'experiments/alternatives'
OUT.mkdir(parents=True, exist_ok=True)
records = []
for item in INPUTS:
    if item['number'] not in (13, 15, 17):
        continue
    number, commit = item['number'], item['head_sha']
    destination = OUT / ('pr-%d' % number)
    destination.mkdir(exist_ok=True)
    archive = destination / 'source.zip'
    paths = subprocess.check_output(['git', 'ls-tree', '-r', '--name-only', commit], cwd=ROOT, text=True).splitlines()
    selected = [p for p in paths if p.startswith(LAB) and not p.startswith(LAB+'evidence/') and not p.startswith(LAB+'package/')]
    subprocess.run(['git', 'archive', '--format=zip', '--output='+str(archive), commit, '--', *selected], cwd=ROOT, check=True)
    record = dict(pr=number,commit=commit,branch=item['head'],archive=archive.relative_to(ROOT).as_posix(),bytes=archive.stat().st_size,sha256=hashlib.sha256(archive.read_bytes()).hexdigest(),files=len(selected),status='INDEPENDENT_SOURCE_NOT_ACTIVE_RENDERER')
    (destination/'provenance.json').write_text(json.dumps(record,indent=2)+'\n')
    records.append(record)
(OUT/'manifest.json').write_text(json.dumps(records,indent=2)+'\n')
print(json.dumps(records,indent=2))
