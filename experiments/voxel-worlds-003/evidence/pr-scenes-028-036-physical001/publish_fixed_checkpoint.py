"""Stage closed research/evidence only; prove exact index bytes before publication.

The running ordinary capture and its tool receipt are deliberately excluded.
This script does not commit, open UART or modify firmware inputs.
"""
from datetime import datetime,timezone
from pathlib import Path
import argparse,hashlib,json,subprocess,sys
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[3]
sys.path.insert(0,str(ROOT/'tools'))
from source_tree_fingerprint import source_tree_sha256,source_tree_dirty

def git(*args):return subprocess.check_output(['git',*args],cwd=ROOT)
def sha(data):return hashlib.sha256(data).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--stage',action='store_true');a=p.parse_args()
    if not a.stage:p.error('explicit --stage required; no index changes made')
    assert not git('diff','--cached','--name-only','-z'),'Existing staged work must be reviewed first'
    tree=source_tree_sha256(ROOT);assert tree=='718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410' and not source_tree_dirty(ROOT)
    paths=['.gitattributes','README.md','docs/CURRENT-STATE.md',
       'tests/population/test_amber003.cpp','tests/population/test_stormglass_lmn.cpp',
       'experiments/voxel-worlds-003/serial-ota-prototype/LUNA-HANDOVER.md',
       'experiments/voxel-worlds-003/evidence/async-display-physical001',
       'experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001',
       'experiments/voxel-worlds-003/research/pr-scenes-028-036',
       'experiments/voxel-worlds-003/research/async-display-rig-peer-review001',
       'experiments/voxel-worlds-003/research/lumen-marsh-peer-review001',
       'experiments/voxel-worlds-003/prototype-lumen-marsh001/PROJECTION-NOTE-001.md',
       'experiments/voxel-worlds-003/prototype-lumen-marsh001/evidence/projection-note-001.json']
    exclusions=[(HERE/'trace-072-001').relative_to(ROOT).as_posix(),(HERE/'trace-072-001-tools').relative_to(ROOT).as_posix()]
    names=sorted({n for n in git('ls-files','--cached','--others','--exclude-standard','-z','--',*paths).decode().split('\0')
                  if n and not any(n==e or n.startswith(e+'/') for e in exclusions)})
    for offset in range(0,len(names),50):subprocess.run(['git','add','--',*names[offset:offset+50]],cwd=ROOT,check=True,stdout=subprocess.DEVNULL)
    staged=[n for n in git('diff','--cached','--name-only','-z').decode().split('\0') if n]
    assert not any(any(n==e or n.startswith(e+'/') for e in exclusions) for n in staged)
    raw=subprocess.run(['git','cat-file','--batch'],cwd=ROOT,input=''.join(':'+n+'\n' for n in staged).encode(),stdout=subprocess.PIPE,check=True).stdout
    pos=0;records={}
    for n in staged:
        end=raw.index(b'\n',pos);header=raw[pos:end].split();assert len(header)==3 and header[1]==b'blob',n
        size=int(header[2]);blob=raw[end+1:end+1+size];pos=end+2+size
        assert blob==(ROOT/n).read_bytes(),'Index/working bytes differ: '+n
        records[n]=dict(bytes=size,sha256=sha(blob))
    assert pos==len(raw) and source_tree_sha256(ROOT)==tree and not source_tree_dirty(ROOT)
    out=HERE/'publication-fixed-checkpoint-001.json';assert not out.exists()
    result=dict(outcome='PASS',scope='Closed fixed72/reviews/host research exact-byte publication; active trace excluded',
       checked_utc=datetime.now(timezone.utc).isoformat(),head_before=git('rev-parse','HEAD').decode().strip(),
       installed_source_commit='7d9446cfb691287efe4ccadb7727d6bf0a9dd15c',firmware_source_tree_sha256=tree,
       firmware_inputs_unchanged=True,excluded_active_paths=exclusions,staged_file_count_before_receipt=len(records),staged_files=records)
    out.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
    subprocess.run(['git','add','--',str(out.relative_to(ROOT))],cwd=ROOT,check=True)
    assert git('show',':'+out.relative_to(ROOT).as_posix())==out.read_bytes()
    print('PASS: '+str(len(records))+' staged artifacts byte-exact; current firmware tree unchanged; active trace excluded')

if __name__=='__main__':main()
