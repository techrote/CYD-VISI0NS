"""Compile and execute compact VCR and retained native lab gates."""
import argparse,hashlib,json,os,platform,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CHECKS={
 'lab':['src/lab_kernels.cpp','src/life_bits.cpp','tools/native_check.cpp'],
 'life':['src/life_bits.cpp','tools/life_bits_check.cpp'],
 'composite':['src/composite_kernels.cpp','tools/composite_check.cpp'],
 'mask':['src/mask_kernels.cpp','tools/mask_check.cpp'],
 'oil_operators':['src/oil_kernels.cpp','tools/oil_check.cpp'],
 'flow_legacy':['src/oil_flow.cpp','src/visual_noise.cpp','tools/oil_flow_check.cpp'],
 'visual_noise':['src/visual_noise.cpp','tools/visual_noise_check.cpp'],
 'vcr_oil':['src/oil_flow.cpp','src/visual_noise.cpp','tools/reference/oil_flow_predecessor.cpp','tools/vcr_oil_check.cpp'],
 'vcr_pipeline':['tools/vcr_pipeline_check.cpp'],
}
def run(cmd,path,env):
 with path.open('w') as stream:subprocess.run(cmd,cwd=ROOT,env=env,stdout=stream,stderr=subprocess.STDOUT,check=True)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--compiler',default='g++');p.add_argument('--opt',choices=('2','3'),default='2')
 p.add_argument('--sanitize',action='store_true');p.add_argument('--disable-leak-check',action='store_true')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=False)
 flags=['-std=c++17','-O'+a.opt,'-Wall','-Wextra','-Werror','-Wno-class-memaccess','-pthread','-DVLAB_HOST','-DVL_OIL_TEST_ALLOCATOR','-Isrc']
 if a.sanitize:flags+=['-fsanitize=address,undefined','-fno-omit-frame-pointer']
 env=dict(os.environ)
 if a.sanitize:
  env['ASAN_OPTIONS']='detect_leaks='+('0' if a.disable_leak_check else '1')
  env['UBSAN_OPTIONS']='halt_on_error=1:print_stacktrace=1'
 paths=sorted(set(p for sources in CHECKS.values() for p in sources))
 paths+=[p.relative_to(ROOT).as_posix() for p in sorted((ROOT/'src').glob('*.h'))]
 paths+=[p.relative_to(ROOT).as_posix() for p in sorted((ROOT/'tools').rglob('*.py'))]
 paths=sorted(set(paths))
 receipt=dict(classification='HOST_NATIVE; no physical performance claim',
  source_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
  compiler=subprocess.check_output([a.compiler,'--version'],text=True).splitlines()[0],
  machine=platform.machine(),system=platform.system(),flags=flags,sanitizer=a.sanitize,
  leak_check=a.sanitize and not a.disable_leak_check,
  source_sha256={p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest() for p in paths},checks=[],status='incomplete')
 path=out/'qualification.json'
 try:
  run([sys.executable,'-m','compileall','-q','tools'],out/'python-syntax.log',env)
  print('PASS Python syntax',flush=True)
  for name,sources in CHECKS.items():
   exe=out/name;run([a.compiler,*flags,*sources,'-o',str(exe)],out/(name+'-build.log'),env)
   log=out/(name+'.log');run([str(exe)],log,env)
   receipt['checks'].append(dict(name=name,status='PASS',log=log.name,sha256=hashlib.sha256(log.read_bytes()).hexdigest()))
   path.write_text(json.dumps(receipt,indent=2)+'\n');print('PASS',name,flush=True)
  for optimized in (False,True):
   cmd=[sys.executable]+(['-O'] if optimized else [])+['-m','unittest','discover','-s','tools','-v']
   log=out/('python-optimized.log' if optimized else 'python.log');run(cmd,log,env)
   receipt['checks'].append(dict(name=log.stem,status='PASS',log=log.name,sha256=hashlib.sha256(log.read_bytes()).hexdigest()))
  if any(hashlib.sha256((ROOT/p).read_bytes()).hexdigest()!=h for p,h in receipt['source_sha256'].items()):
   raise RuntimeError('Source changed during qualification')
  receipt['status']='PASS'
 finally:path.write_text(json.dumps(receipt,indent=2)+'\n')
 print(path)
if __name__=='__main__':main()
