"""Full classic OTA compile in an isolated Git/index/PIO shadow; never upload."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,shutil,subprocess
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[2];ENV='cyd-serial-ota-async-display'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);p.add_argument('--shadow',required=True);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=False);shadow=HERE/a.shadow
 if shadow.exists() or not shadow.resolve().is_relative_to(HERE) or not shadow.name.startswith('shadow'):raise ValueError('fresh isolated shadow required')
 base=json.loads((HERE/'base-inputs.json').read_text());overlay=json.loads((HERE/'overlay-inputs.json').read_text())
 for prefix,mapping in [('base',base['files']),('overlay',overlay['overlay_sha256'])]:
  for name,value in mapping.items():assert sha(HERE/prefix/name)==value,(prefix,name)
 shutil.copytree(HERE/'base',shadow);shutil.copytree(HERE/'overlay',shadow,dirs_exist_ok=True)
 records=[];outcome='FAIL';tree=None;marker=None
 def run(cmd,timeout=120):
  r=subprocess.run(list(map(str,cmd)),cwd=shadow,text=True,encoding='utf8',capture_output=True,timeout=timeout);records.append(dict(command=list(map(str,cmd)),exit=r.returncode,stdout=r.stdout,stderr=r.stderr))
  if r.returncode:raise RuntimeError(r.stdout+r.stderr)
  return r.stdout.strip()
 try:
  common=Path(subprocess.check_output(['git','-C',str(ROOT),'rev-parse','--path-format=absolute','--git-common-dir'],text=True).strip())
  run(['git','init']);(shadow/'.git/objects/info/alternates').write_bytes(((common/'objects').as_posix()+'\n').encode())
  run(['git','update-ref','refs/heads/finite-base',base['commit']]);run(['git','symbolic-ref','HEAD','refs/heads/finite-base']);run(['git','read-tree',base['commit']])
  run(['git','apply','--check','--reverse',HERE/'async-display.patch'])
  deps=ROOT/'.pio/libdeps/cyd-serial-ota-amber003'
  if deps.exists():shutil.copytree(deps,shadow/'.pio/libdeps'/ENV)
  pio=shutil.which('pio') or str(Path.home()/'.platformio/penv/Scripts/platformio.exe');run([pio,'run','-e',ENV],timeout=600)
  spec=importlib.util.spec_from_file_location('finite_tree',shadow/'tools/source_tree_fingerprint.py');mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod);tree=mod.source_tree_sha256(shadow)
  marker='VISIONS_BUILD:'+base['commit'][:12]+':dirty:'+tree
  assert marker.encode() in (shadow/'.pio/build'/ENV/'firmware.bin').read_bytes(),'full embedded identity mismatch'
  for name,value in overlay['overlay_sha256'].items():assert sha(shadow/name)==value,name
  stack={}
  for path in (shadow/'.pio/build'/ENV).rglob('*.su'):
   rel=path.relative_to(shadow/'.pio/build'/ENV).as_posix()
   if '/async_display/' in rel or rel.endswith('/main.cpp.su'):
    target=out/'stack'/rel;target.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(path,target);stack[rel]=sha(target)
  assert stack,'target stack metadata missing'
  (out/'stack-inputs.json').write_text(json.dumps(stack,indent=2)+'\n',encoding='utf8')
  outcome='PASS';print('PASS private full target compile',tree,marker)
 finally:
  artifacts={p.relative_to(shadow).as_posix():sha(p) for p in (shadow/'.pio/build'/ENV).rglob('*') if p.is_file() and p.suffix in ('.elf','.bin','.map','.a')}
  (out/'commands.jsonl').write_text(''.join(json.dumps(r)+'\n' for r in records),encoding='utf8')
  receipt=dict(outcome=outcome,scope='Isolated complete target compile/link only; no physical admission/display/timing',base_commit=base['commit'],source_dirty=True,source_tree_sha256=tree,embedded_marker=marker,shadow=str(shadow),base_inputs_sha256=sha(HERE/'base-inputs.json'),overlay_inputs_sha256=sha(HERE/'overlay-inputs.json'),patch_sha256=sha(HERE/'async-display.patch'),overlay_sha256=overlay['overlay_sha256'],artifacts=artifacts)
  (out/'results.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8')
if __name__=='__main__':main()
