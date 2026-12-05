"""Offline ready-image and staged byte proof; no UART."""
import argparse,hashlib,json,subprocess,sys,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[4];sys.path.insert(0,str(ROOT/'tools'))
from source_tree_fingerprint import source_tree_sha256,source_tree_dirty,PREFIXES,EXACT_PATHS
def sha(data):return hashlib.sha256(data).hexdigest()
def read(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def git(*args):return subprocess.check_output(['git',*args],cwd=ROOT)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True);args=p.parse_args();assert not args.output.exists()
 lab=Path(__file__).resolve().parent;m=read(lab/'candidate-image-001/ota-app-only/manifest.json');tree=source_tree_sha256(ROOT);assert tree==m['source_tree_sha256'] and not source_tree_dirty(ROOT)
 image=(lab/'candidate-image-001/ota-app-only/firmware/firmware.bin').read_bytes();assert sha(image)==m['files']['firmware/firmware.bin']['sha256']
 staged=[n for n in git('diff','--cached','--name-only','-z').decode().split('\0') if n]
 sources=[n for n in git('ls-files','-z','--cached','--others','--exclude-standard').decode().split('\0') if n and (n.startswith(PREFIXES) or n in EXACT_PATHS)]
 names=sorted(set(staged+sources));raw=subprocess.run(['git','cat-file','--batch'],cwd=ROOT,input=''.join(':'+n+'\n' for n in names).encode(),stdout=subprocess.PIPE,check=True).stdout;pos=0;checked={}
 for n in names:
  end=raw.index(b'\n',pos);head=raw[pos:end].split();assert len(head)==3 and head[1]==b'blob',n;size=int(head[2]);blob=raw[end+1:end+1+size];pos=end+2+size;assert blob==(ROOT/n).read_bytes(),n;checked[n]=sha(blob)
 assert pos==len(raw)
 prototype=ROOT/'experiments/voxel-worlds-003/prototype-async-display-001';inventory=read(prototype/'evidence/provenance-001.json');assert inventory['outcome']=='PASS' and inventory['file_count']==124
 for n,r in inventory['files'].items():
  data=((prototype/'evidence/publication-attributes001/original-gitattributes') if n=='.gitattributes' else prototype/n).read_bytes();assert sha(data)==r['sha256'] and len(data)==r['bytes'],n
 attrs=read(prototype/'evidence/publication-attributes001/receipt.json');assert sha((prototype/'.gitattributes').read_bytes())==attrs['published_attribute_sha256']
 archive=lab/'debug-symbols-001';receipt=read(archive/'receipt.json');assert receipt['app_sha256']==sha(image) and receipt['archive_sha256']==sha((archive/'elf-map.zip').read_bytes())
 with zipfile.ZipFile(archive/'elf-map.zip') as z:
  for n,r in receipt['files'].items():assert sha(z.read(n))==r['sha256']
 retained=read(lab/'target-retention-001.json');assert retained['outcome']=='PASS' and sha(Path(retained['compiler_binary']).read_bytes())==retained['compiler_binary_sha256']
 result=dict(outcome='PASS',scope='Ready-image source/staged/prototype/compiler/archive proof; NOT installed or physically admitted',source_commit=m['source_commit'],source_tree_sha256=tree,source_dirty=False,app_sha256=sha(image),app_bytes=len(image),firmware_input_count=len(sources),staged_file_count=len(staged),prototype_original_inventory_files=124,prototype_current_original_files=123,prototype_archived_original_attributes=1,staged_and_source_sha256=checked)
 args.output.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps({k:v for k,v in result.items() if k!='staged_and_source_sha256'},indent=2))
if __name__=='__main__':main()
