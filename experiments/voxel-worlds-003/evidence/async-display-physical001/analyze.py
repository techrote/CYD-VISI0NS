"""Strict offline finite display timing/resource analysis; never opens UART."""
import argparse,csv,json,math,statistics
from pathlib import Path
import display_rig as rig
capture=rig.base.load('async_display_capture_controller',rig.HERE/'capture.py')
def distribution(values):
 if not values:return None
 values=sorted(values)
 def q(p):
  position=(len(values)-1)*p;left=int(position);right=min(left+1,len(values)-1);return values[left]+(values[right]-values[left])*(position-left)
 return dict(count=len(values),mean_us=statistics.mean(values),minimum_us=min(values),p50_us=q(.5),p95_us=q(.95),p99_us=q(.99),maximum_us=max(values))
def analyze(path,p,installation):
 path=Path(path);d=json.loads((path/'results.json').read_text());rig.demand(d.get('outcome') in ('FINITE_PASS','NEGATIVE_CLOSED','STOPPED_RESOURCE_TREND') and d.get('finished_utc'),'closed terminal capture required')
 rig.demand(d.get('rig_installation')==installation and d.get('raw_uart_sha256')==rig.digest(path/'uart.jsonl'),'install/raw differs')
 raw=rig.read_raw(path/'uart.jsonl');checked=rig.audit(d,p,raw);rig.demand(d['outcome']==checked['outcome'],'saved outcome differs')
 prior=capture.prior_pass(d.get('prior_pass',{}).get('path') if d.get('prior_pass') else None,p,installation,d['stage'],d['transport']);rig.equal_saved(d.get('prior_pass'),prior,'prior binding')
 if prior:rig.preserve(prior['settings'],d['configured_status']['status']);rig.demand(d['initial_status']['status']['paused'] is True and d['initial_status']['status']['step']==0,'prior paused frame0')
 summaries=[];samples=[];resources=[]
 for i,j in enumerate(checked['judgements']):
  case=d['plan'][i];ss=j.get('samples',[]);intervals=[s['display_interval_us'] for s in ss[1:]]
  summaries.append(dict(case=case,classification=j['classification'],owner_cycles=distribution([s['owner_cycle_us'] for s in ss]),completion_intervals=distribution(intervals),completion_average_fps=len(intervals)*1e6/sum(intervals) if intervals else None,
   cadence_floor_counts={str(fps):sum(v<=1e6/fps for v in intervals) for fps in (12,20,24,28,30)} if intervals else None,
   phases={k:distribution([s[k] for s in ss]) for k in rig.TIMES if k not in ('owner_cycle_us','display_interval_us')},end=j.get('end')))
  samples.extend(dict(case_ordinal=i,**case,**s) for s in ss);resources.extend(dict(case_ordinal=i,**case,**r) for r in j.get('resources',[]))
 return dict(**checked,package=p,installation=installation,results_sha256=rig.digest(path/'results.json'),uart_sha256=rig.digest(path/'uart.jsonl'),summaries=summaries,samples=samples,resources=resources,
  cadence_scope='COUNT ownercycles/unique displays; only COUNT-1 final-wait completion intervals, row0 undefined/omitted; no optical refresh',
  initialization_scope='Engine/world bake/initial front precede measured owner loop; zero warmup does not prove cold caches',
  workload_scope='N1vs4 is different supplied work/camera endpoints; zero warmup/private older current-M kernel, not D37/Amber003/ordinary speedup',
  restoration_scope='Public controls/frame0 only, parameters UART precision; target restored/private pixels and LCD GRAM NOT PROVEN',
  resource_scope='Actual snapshots/HWM remaining; regional low sums are historical, not simultaneous peak; deferred RTOS reclamation NOT PROVEN')
def main():
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--capture',type=Path,required=True);parser.add_argument('--package',type=Path,required=True);parser.add_argument('--install-receipt',type=Path,required=True);parser.add_argument('--output',type=Path,required=True);a=parser.parse_args()
 p=rig.load_package(a.package);installation=rig.core.verify_install(a.install_receipt,p);value=analyze(a.capture,p,installation);a.output.mkdir(parents=True,exist_ok=False)
 for name in ('samples','resources'):
  rows=value[name]
  if rows:
   with (a.output/(name+'.csv')).open('x',newline='',encoding='utf-8') as stream:
    writer=csv.DictWriter(stream,fieldnames=list(dict.fromkeys(k for r in rows for k in r)));writer.writeheader();writer.writerows(rows)
 rig.atomic_json(a.output/'analysis.json',value);print(value['outcome']+f"; {value['total_presents']} displays/{value['total_display_intervals']} completion intervals; no cross-image speedup")
if __name__=='__main__':main()
