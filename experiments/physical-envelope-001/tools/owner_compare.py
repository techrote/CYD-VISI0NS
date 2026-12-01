"""Run an explicit-device VCR comparison using an already installed owner image. Never flashes."""
import argparse,hashlib,json,subprocess,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent

def plan(rows,models,modes,snapshots):
 commands=['ID','LCD','MEM']
 for row in rows:
  for mode in modes:
   # Production MODE resets strip height to 16; select ROWS afterwards.
   commands+=['MODE '+str(mode),'ROWS '+str(row)]
   for model in models:
    commands+=['FLOWMODEL '+model,'VCRCHECK','VCRCOMPUTE','VCRFRAMES']
    if snapshots:
     commands+=['SNAP vcr-oil'+str(p+2)+' 17' for p in range(3)]
 commands+=['MODE 3','ROWS 8','FLOWMODEL rich','DEMO oil2']
 return commands

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--bundle',type=Path,default=HERE.parent)
 p.add_argument('--port',required=True,help='One explicit serial port; no probing')
 p.add_argument('--expected-mac',required=True,help='Expected owner MAC, e.g. b8:bb:11:82:b2:24')
 p.add_argument('--profile',choices=('O2','O3'),default='O3')
 p.add_argument('--output',type=Path,required=True)
 p.add_argument('--rows',type=int,nargs='+',choices=(4,8,16),default=[8])
 p.add_argument('--models',nargs='+',choices=('reference','exact','fast','rich'),default=['reference','exact','fast','rich'])
 p.add_argument('--modes',type=int,nargs='+',choices=(2,3),default=[2,3])
 p.add_argument('--snapshots',action='store_true',help='Include LCD-GRAM readbacks; substantially increases serial time')
 p.add_argument('--plan-only',action='store_true',help='Print commands and image identities; do not open serial')
 a=p.parse_args();root=a.bundle.resolve();env='cyd-renaissance-'+a.profile.lower()
 folder=root/'firmware'/env;manifest=json.loads((folder/'build-manifest.json').read_text())
 image=folder/'firmware.bin';digest=hashlib.sha256(image.read_bytes()).hexdigest()
 if manifest['environment']!=env or manifest['files']['firmware.bin']['sha256']!=digest:raise ValueError('Image/manifest mismatch')
 oracle=root/'qualification/native-O2/vcr_oil.log'
 if not oracle.is_file():raise ValueError('Missing native oracle')
 commands=plan(a.rows,a.models,a.modes,a.snapshots)
 print(json.dumps(dict(environment=env,image_sha256=digest,source_commit=manifest['source_commit'],source_digest=manifest['source_digest'],port=a.port,expected_mac=a.expected_mac,commands=commands,flashing=False),indent=2))
 if a.plan_only:return
 output=a.output.resolve()
 if output.exists():raise FileExistsError('Choose a new output directory: '+str(output))
 capture=output/'capture';report=output/'report'
 cmd=[sys.executable,str(HERE/'capture.py'),'--output',str(capture),'--port',a.port,'--expected-mac',a.expected_mac,'--source-digest',manifest['source_digest'],'--firmware',str(image),'--profile',a.profile,'--timeout','1800','--demo-seconds','2','--leave-demo','--commands',*commands]
 subprocess.run(cmd,check=True)
 subprocess.run([sys.executable,str(HERE/'vcr_report.py'),str(capture),str(report),'--firmware',str(image),'--native-log',str(oracle),'--native-images',str(root/'qualification/native-images')],check=True)
 print('Validated report:',report/'report.md')
 print('Rich oil remains running. No firmware was written.')
if __name__=='__main__':main()
