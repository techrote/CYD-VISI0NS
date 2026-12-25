"""Stage completed reboot work and prove every staged byte; never opens UART."""
from datetime import datetime, timezone
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(ROOT/'tools'))
from source_tree_fingerprint import source_tree_sha256, source_tree_dirty


def git(*args):
    return subprocess.check_output(['git', *args], cwd=ROOT)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--stage', action='store_true')
    a = p.parse_args()
    assert a.stage, 'explicit --stage required'
    assert not git('diff', '--cached', '--name-only', '-z'), 'review existing index first'
    assert git('rev-parse', 'HEAD').decode().strip() == '244194ff7912dbb7edfe845def887e81677a584f'
    tree = source_tree_sha256(ROOT)
    assert tree == 'ab697dc6183abf5b348d0bda85ec775162ea962fce87491e0096a0e1f24bd24b'
    assert not source_tree_dirty(ROOT)
    checkpoint = json.loads((HERE/'checkpoint.json').read_text(encoding='utf-8'))
    assert checkpoint['outcome'] == 'CLOSED_FOR_OWNER_REBOOT_PAUSE'
    allowed = ['README.md', 'docs/CURRENT-STATE.md', 'docs/PERFORMANCE.md', 'docs/voxel-techniques/',
       'experiments/voxel-worlds-003/serial-ota-prototype/LUNA-HANDOVER.md',
       'experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001/',
       'experiments/voxel-worlds-003/evidence/pr-scenes-batch-integration001/',
       'experiments/voxel-worlds-003/evidence/pr-scenes-batch-comparison001/',
       'experiments/voxel-worlds-003/evidence/reboot-checkpoint-2026-12-05-001/',
       'experiments/voxel-worlds-003/research/pr-scenes-028-036/']
    names = sorted(set(n for output in (git('diff','--name-only','-z'),
                       git('ls-files','--others','--exclude-standard','-z'))
                       for n in output.decode().split('\0') if n))
    assert names
    for name in names:
        assert any(name == prefix or (prefix.endswith('/') and name.startswith(prefix)) for prefix in allowed), name
        assert (ROOT/name).is_file(), 'unexpected deletion: '+name
        assert (ROOT/name).stat().st_size < 100_000_000, 'oversized GitHub artifact: '+name
    for offset in range(0,len(names),40):
        subprocess.run(['git','add','--',*names[offset:offset+40]],cwd=ROOT,check=True,stdout=subprocess.DEVNULL)
    staged = [n for n in git('diff','--cached','--name-only','-z').decode().split('\0') if n]
    assert staged == names
    raw = subprocess.run(['git','cat-file','--batch'], cwd=ROOT,
        input=''.join(':'+name+'\n' for name in staged).encode(), stdout=subprocess.PIPE, check=True).stdout
    pos = 0
    records = {}
    for name in staged:
        end = raw.index(b'\n',pos)
        header = raw[pos:end].split()
        assert len(header) == 3 and header[1] == b'blob', name
        size = int(header[2])
        blob = raw[end+1:end+1+size]
        pos = end+2+size
        assert blob == (ROOT/name).read_bytes(), 'index/working bytes differ: '+name
        records[name] = dict(bytes=size,sha256=hashlib.sha256(blob).hexdigest())
    assert pos == len(raw)
    assert source_tree_sha256(ROOT) == tree and not source_tree_dirty(ROOT)
    result = dict(outcome='PASS',scope='All closed recent reboot-checkpoint files byte-exact in Git index; firmware unchanged',
        checked_utc=datetime.now(timezone.utc).isoformat(),head_before=git('rev-parse','HEAD').decode().strip(),
        installed_source_commit='244194ff7912dbb7edfe845def887e81677a584f',firmware_source_tree_sha256=tree,
        staged_file_count_before_receipt=len(records),staged_bytes_before_receipt=sum(r['bytes'] for r in records.values()),
        staged_files=records)
    receipt = HERE/'publication-001.json'
    assert not receipt.exists()
    receipt.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
    subprocess.run(['git','add','--',str(receipt.relative_to(ROOT))],cwd=ROOT,check=True)
    assert git('show',':'+receipt.relative_to(ROOT).as_posix()) == receipt.read_bytes()
    print('PASS: '+str(len(records))+' files byte-exact before receipt; firmware tree remains '+tree)


if __name__ == '__main__':
    main()
