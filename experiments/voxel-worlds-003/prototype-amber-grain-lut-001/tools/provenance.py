"""Freeze current host/compiler receipts and isolated specimen inventory."""
from pathlib import Path
import argparse,hashlib,json,re
LAB=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser();p.add_argument('--host',required=True);p.add_argument('--target',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    destination=LAB/a.output
    if destination.exists():raise FileExistsError(destination)
    host=json.loads((LAB/a.host/'receipt.json').read_text());target=json.loads((LAB/a.target/'receipt.json').read_text())
    assert host['result']==target['result']=='PASS'
    for receipt in (host,target):
        for name,value in receipt['inputs'].items():assert sha(LAB/name)==value,name
    for name,value in host['artifacts'].items():assert sha(LAB/name)==value,name
    for name,value in host['local_output_hashes'].items():assert sha(LAB/a.host/name)==value,name
    for name,value in target['artifacts'].items():assert sha(LAB/a.target/name)==value,name
    for name,value in target['compiler_dependencies'].items():assert sha(Path(name))==value,name
    source=json.loads((LAB/'source-inputs.json').read_text())
    for name,value in source['files_sha256'].items():assert sha(LAB/'frozen'/name)==value,name
    for path in LAB.rglob('*.md'):
        if any(x.startswith('build') for x in path.relative_to(LAB).parts):continue
        for url in re.findall(r'\]\(([^)]+)\)',path.read_text(encoding='utf8')):
            if not re.match(r'^[a-z]+:',url) and not url.startswith('#'):
                assert (path.parent/url.split('#')[0]).exists(),(path,url)
    files={}
    for path in sorted(LAB.rglob('*')):
        if not path.is_file():continue
        rel=path.relative_to(LAB)
        if any(x.startswith('build') or x in {'__pycache__','.git'} for x in rel.parts):continue
        files[rel.as_posix()]={'bytes':path.stat().st_size,'sha256':sha(path)}
    encoded=''.join(f'{name}\0{info["sha256"]}\n' for name,info in files.items()).encode()
    result=dict(result='PASS',scope='Isolated exact grain candidate; no physical result',source_commit=source['source_commit'],source_tree_sha256=source['source_tree_sha256'],host_checkpoint=a.host,target_checkpoint=a.target,host_current_inputs_verified=True,target_current_inputs_and_dependencies_verified=True,generator_replay='byte-identical per host receipt',file_count=len(files),inventory_tree_sha256=hashlib.sha256(encoded).hexdigest(),files=files,notes=['First target probe negative retained; final receipt validates optimized callback retention.','Host oracles and GCC object/stack evidence are not a linked or executed firmware.'])
    destination.write_text(json.dumps(result,indent=2)+'\n',encoding='utf8');print('PASS final inventory',len(files),result['inventory_tree_sha256'])
if __name__=='__main__':main()
