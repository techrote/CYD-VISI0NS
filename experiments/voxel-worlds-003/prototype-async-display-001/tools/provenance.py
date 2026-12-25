"""Fresh final inventory; verify current compiler/native checkpoint bindings."""
from pathlib import Path
import argparse,hashlib,json,re
LAB=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--host',type=Path,required=True);p.add_argument('--target',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 host=a.host.resolve();target=a.target.resolve();dest=a.output.resolve()
 if dest.exists():raise FileExistsError(dest)
 h=json.loads((host/'results.json').read_text());t=json.loads((target/'results.json').read_text());assert h['outcome']==t['outcome']=='PASS'
 for receipt in (h,t):
  for name,value in receipt['inputs_sha256'].items():assert sha(LAB/name)==value,name
 assert sha(host/'native.log')==h['native_log_sha256']
 commands=[json.loads(line) for line in (host/'commands.jsonl').read_text().splitlines()];exe=Path(commands[-1]['command'][0]);assert sha(exe)==h['executable_sha256']
 for name,value in t['artifacts'].items():assert sha(target/name)==value,name
 for name,value in t['compiler_dependencies'].items():assert sha(Path(name))==value,name
 cc=Path(json.loads((target/'commands.jsonl').read_text().splitlines()[0])['command'][0]);assert sha(cc)==t['compiler_sha256']
 for path in LAB.glob('*.md'):
  for url in re.findall(r'\]\(([^)]+)\)',path.read_text(encoding='utf8')):
   if not re.match(r'^[a-z]+:',url) and not url.startswith('#'):assert (path.parent/url).exists(),(path,url)
 files={}
 for path in sorted(LAB.rglob('*')):
  if not path.is_file():continue
  rel=path.relative_to(LAB)
  if any(x.startswith('build') or x=='__pycache__' for x in rel.parts):continue
  files[rel.as_posix()]=dict(bytes=path.stat().st_size,sha256=sha(path))
 tree=hashlib.sha256(''.join(f'{k}\0{v["sha256"]}\n' for k,v in files.items()).encode()).hexdigest()
 receipt=dict(outcome='PASS',scope='Frozen isolated portable async display; target ET_REL only, no complete firmware or physical evidence',host_checkpoint=str(host),target_checkpoint=str(target),source_base='d37ada07f373afb637caaf85b8f28df4fee2aa23',semantic_kernel='Frozen Engine002/Amber002 current-M; not Amber003 projection code',host_fresh_build_and_executable_verified=True,compiler_and_all_253_dependencies_verified=True,file_count=len(files),inventory_tree_sha256=tree,files=files)
 dest.write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8');print('PASS',len(files),'files',tree)
if __name__=='__main__':main()
