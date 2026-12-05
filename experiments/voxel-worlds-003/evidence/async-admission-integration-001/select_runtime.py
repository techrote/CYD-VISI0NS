"""Root-only non-resetting fast audition setup after closed admission PASS."""
import argparse,json,sys,time
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/'async-admission-physical001'))
import admission_rig as rig
import capture
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--package',type=Path,required=True);p.add_argument('--install-receipt',type=Path,required=True);p.add_argument('--prior-pass',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
package=rig.load_package(a.package);installation=rig.core.verify_install(a.install_receipt,package)
prior=json.loads((a.prior_pass/'results.json').read_text());rig.demand(prior['outcome']=='ADMISSION_PASS' and prior['rig_installation']==installation,'closed same-image admission PASS required')
rig.demand(rig.audit(prior,package,rig.read_raw(a.prior_pass/'uart.jsonl'))['outcome']=='ADMISSION_PASS','prior strict replay failed')
a.output.mkdir(parents=True,exist_ok=False);data=dict(outcome='RUNNING',package=package,installation=installation,transactions=[],scope='Control/liveness only; no new FPS or optical evidence',port='COM28',dtr=False,rts=False);link=None;rid=95000
def save():rig.atomic_json(a.output/'results.json',data)
def command(text):
 global rid
 rows=capture.transact(link,rid,text);data['transactions'].append(dict(request_id=rid,command=text,rows=rows));rid+=1
 bundle={r['type']:r for r in rows};rig.identity(bundle,package);save();return bundle['status']
save()
try:
 link=rig.link_class()('COM28',a.output/'uart.jsonl');current=command('status');rig.demand(current['paused'] and current['step']==0,'expected paused restored frame0')
 for text,key,value in [('palette 1','palette',1),('parallel 1','parallel',True),('prepare 1','prepare_before_wait',True),('batch 1','batch_updates',True),('pause 0','paused',False)]:
  expected=dict(current);expected[key]=value;current=command(text);rig.preserve(expected,current)
 time.sleep(2);after=command('status');rig.preserve(current,after);rig.demand(after['step']>current['step'],'resumed App did not advance')
 data.update(outcome='AUDITION_CONFIGURED_AND_ADVANCING',final_status=after)
except Exception as error:
 data.update(outcome='FAILED',error=f'{type(error).__name__}: {error}');raise
finally:
 if link is not None:link.close()
 if (a.output/'uart.jsonl').exists():data['uart_sha256']=rig.digest(a.output/'uart.jsonl')
 data['tool_sha256']={str(Path(f).resolve().relative_to(rig.ROOT)):rig.digest(f) for f in (__file__,rig.__file__,capture.__file__)};save()
print(data['outcome']+'; COM28 closed')
