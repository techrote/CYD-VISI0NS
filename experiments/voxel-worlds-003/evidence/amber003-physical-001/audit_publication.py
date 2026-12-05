"""Offline image/source/staged-artifact audit before publishing this checkpoint."""
import argparse,hashlib,json,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[4]
sys.path.insert(0,str(ROOT/'tools'))
from source_tree_fingerprint import source_tree_sha256,source_tree_dirty,PREFIXES,EXACT_PATHS
def sha(data):return hashlib.sha256(data).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True)
    args=p.parse_args();assert not args.output.exists(),'Use fresh output'
    lab=Path(__file__).resolve().parent;package=lab/'installed-image-001/ota-app-only'
    manifest=json.loads((package/'manifest.json').read_text(encoding='utf-8'));tree=source_tree_sha256(ROOT)
    assert tree==manifest['source_tree_sha256'] and not source_tree_dirty(ROOT)
    image=(package/'firmware/firmware.bin').read_bytes()
    assert sha(image)==manifest['files']['firmware/firmware.bin']['sha256']
    assert len(image)==manifest['files']['firmware/firmware.bin']['bytes']
    source_names=[n for n in subprocess.check_output(['git','ls-files','-z','--cached','--others','--exclude-standard'],cwd=ROOT).decode().split('\0') if n and (n.startswith(PREFIXES) or n in EXACT_PATHS)]
    staged=[n for n in subprocess.check_output(['git','diff','--cached','--name-only','-z'],cwd=ROOT).decode().split('\0') if n]
    archives=tuple('experiments/voxel-worlds-003/'+n for n in ('evidence/','prototype-voxel-double-index-002/','prototype-async-admission-001/','research/next-voxel-headroom-001/'))
    artifacts=[n for n in staged if n.startswith(archives)];names=sorted(set(source_names+artifacts))
    data=subprocess.run(['git','cat-file','--batch'],cwd=ROOT,input=''.join(':'+n+'\n' for n in names).encode(),stdout=subprocess.PIPE,check=True).stdout
    offset=0;checked={}
    for n in names:
        end=data.index(b'\n',offset);header=data[offset:end].split();assert len(header)==3 and header[1]==b'blob',n
        size=int(header[2]);blob=data[end+1:end+1+size];offset=end+2+size
        working=(ROOT/n).read_bytes();assert working==blob,n
        checked[n]=sha(working)
    assert offset==len(data)
    analyses={};outputs=0
    for profile in ('fixed','trace'):
        folder=lab/(profile+'-abba-001');a=json.loads((folder/'analysis.json').read_text(encoding='utf-8'))
        assert a['outcome']=='TIMING_AND_NATIVE_EVIDENCE_VALID' and a['cohorts']==24 and a['samples']==2304
        assert sha((folder/'results.json').read_bytes())==a['results_sha256'] and sha((folder/'uart.jsonl').read_bytes())==a['uart_sha256']
        assert a['package']['source_tree_sha256']==tree and a['package']['image_sha256']==sha(image)
        analyses[profile]=sha((folder/'analysis.json').read_bytes())
        report=lab/(profile+'-report-001');r=json.loads((report/'report-manifest.json').read_text(encoding='utf-8'))
        assert r['outcome']=='VERIFIED_OFFLINE_REPORT'
        for key in ('input_sha256','reporter_sha256'):
            for n,h in r[key].items():assert sha(Path(n).read_bytes())==h,n
        for n,h in r['output_sha256'].items():
            assert sha((report/n).read_bytes())==h,n
            outputs+=1
    result={'outcome':'PASS','scope':'Offline stage/source/image/closed-analysis/report binding; no new hardware result','installed_source_commit':manifest['source_commit'],'source_tree_sha256':tree,'source_dirty':False,'app_sha256':sha(image),'firmware_input_count':len(source_names),'staged_archive_count':len(artifacts),'report_output_hash_checks':outputs,'analyses_sha256':analyses,'staged_byte_sha256':checked}
    with args.output.open('x',encoding='utf-8',newline='\n') as f:json.dump(result,f,indent=2);f.write('\n')
    print(json.dumps({k:v for k,v in result.items() if k!='staged_byte_sha256'},indent=2))
if __name__=='__main__':main()
