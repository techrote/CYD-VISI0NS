"""Freeze exact3c base and import unchanged core into an isolated overlay."""
from pathlib import Path
import hashlib,io,json,subprocess,tarfile
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[2]
BASE='3c8744f8'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 if (HERE/'base').exists() or (HERE/'overlay').exists():raise FileExistsError('preserve existing snapshot')
 commit=subprocess.check_output(['git','-C',str(ROOT),'rev-parse',BASE+'^{commit}'],text=True).strip()
 names=subprocess.check_output(['git','-C',str(ROOT),'ls-tree','-r','--name-only',commit],text=True).splitlines()
 exact={'platformio.ini','partitions.csv','CMakeLists.txt','.gitignore','.gitattributes','AGENTS.md'}
 exact|={n for n in names if n.startswith('experiments/voxel-worlds-003/serial-ota-prototype/') and n.rsplit('/',1)[1] in {'README.md','partitions-dual-ota.csv','protocol.py','uploader.py','test_protocol.py','test_uploader.py','test_partition_layout.py','package_candidate.py'}}
 exact.add('experiments/voxel-worlds-003/research/serial-ota-loader.md')
 selected=[n for n in names if n.startswith(('src/','include/','tools/','tests/')) or n in exact]
 archive=subprocess.check_output(['git','-C',str(ROOT),'archive',commit,*selected]);base=HERE/'base';base.mkdir()
 with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
  for item in tar:
   if not item.isfile():continue
   path=(base/item.name).resolve();assert path.is_relative_to(base.resolve());path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(tar.extractfile(item).read())
 inputs={p.relative_to(base).as_posix():sha(p) for p in base.rglob('*') if p.is_file()}
 (HERE/'base-inputs.json').write_text(json.dumps({'commit':commit,'files':inputs},indent=2)+'\n',encoding='utf8')
 core=ROOT/'experiments/voxel-worlds-003/prototype-async-display-001';dest=HERE/'overlay/src/platform/esp32/async_display';sources={}
 paths=[core/'include/session.h',core/'src/session.cpp',core/'src/engine.cpp',*sorted((core/'private').rglob('*'))]
 for source in paths:
  if not source.is_file():continue
  rel=source.relative_to(core).as_posix();name=rel.split('/',1)[1] if rel.startswith(('include/','src/')) else rel
  path=dest/name;path.parent.mkdir(parents=True,exist_ok=True);raw=source.read_bytes()
  if path.suffix=='.cpp' and not raw.startswith(b'#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT)'):
   raw=b'#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT) || defined(VISIONS_ASYNC_DISPLAY_HOST_MODEL)\n'+raw+b'\n#endif\n'
  path.write_bytes(raw);sources[rel]={'sha256':sha(source),'overlay':path.relative_to(HERE/'overlay').as_posix(),'overlay_sha256':sha(path),'change':'outer macro guard only when needed'}
 (HERE/'core-inputs.json').write_text(json.dumps({'source_core_provenance_sha256':sha(core/'evidence/provenance-001.json'),'source_core_publication_note':'metadata-only attributes correction; source core unchanged','files':sources},indent=2)+'\n',encoding='utf8');print('FROZEN base',commit,len(inputs),'files; imported',len(sources),'core files')
if __name__=='__main__':main()
