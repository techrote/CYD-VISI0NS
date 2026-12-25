"""Root-only finite-display capture. plan/import are offline; never resets."""
import argparse,json,time
from datetime import datetime,timezone
from pathlib import Path
import display_rig as rig

def transact(link,rid,command):
 start=len(link.records);link.send(rid,command)
 def done(records):
  rows=records[start:];rig.demand(all(r.get('request_id')==rid for r in rows),'uncorrelated/noisy UART')
  allowed=rig.KINDS if command.startswith('asyncdisplay ') else rig.STATUS
  rig.demand(all(r.get('type') in allowed for r in rows),'unexpected UART record');rig.demand(len(rows)<=143 if command.startswith('asyncdisplay ') else len(rows)<=4,'overlong response')
  return list(rows) if rig.complete(command,rows) else None
 rows=link.wait(done,180,'full finite loan/dump/end/quartet');rig.demand(not link.buffer,'partial UART after closure');return rows

def prior_pass(path,p,installation,stage,transport):
 if stage=='smoke':rig.demand(path is None,'smoke starts a new explicit chain');return None
 rig.demand(path is not None,'same-image prior PASS required');path=Path(path).resolve();d=json.loads((path/'results.json').read_text())
 expected='smoke' if stage=='short' else 'short'
 rig.demand(d.get('outcome')=='FINITE_PASS' and d.get('stage')==expected and d.get('transport')==transport and d.get('rig_installation')==installation,'prior stage/transport/install PASS differs')
 rig.demand(d.get('raw_uart_sha256')==rig.digest(path/'uart.jsonl'),'prior raw changed');raw=rig.read_raw(path/'uart.jsonl');checked=rig.audit(d,p,raw);rig.demand(checked['outcome']=='FINITE_PASS','prior replay not PASS')
 if expected=='smoke':rig.demand(d.get('prior_pass') is None,'smoke cannot hide an earlier chain')
 else:
  ancestor=d.get('prior_pass');rig.demand(isinstance(ancestor,dict),'missing earlier smoke chain')
  approved=prior_pass(ancestor.get('path'),p,installation,'short',transport);rig.equal_saved(ancestor,approved,'recursive prior binding')
  rig.preserve(approved['settings'],d['configured_status']['status']);rig.demand(d['initial_status']['status']['paused'] is True and d['initial_status']['status']['step']==0,'prior short did not begin paused frame0')
 configured=next(r for r in raw[len(rig.configuration(transport))]['rows'] if r['type']=='status')
 return dict(path=str(path),sha256=rig.digest(path/'results.json'),stage=expected,transport=transport,settings={k:configured[k] for k in (*rig.old.SCALARS,'telemetry_drops','input_drops')})

def run(args,p,installation,prior):
 rig.demand(args.stage=='smoke' or prior is not None,'prior PASS required before larger run');args.output.mkdir(parents=True,exist_ok=False)
 d=dict(schema=1,outcome='RUNNING',stage=args.stage,transport=args.transport,plan=rig.plan(args.stage,args.transport),prior_pass=prior,
  rig_package=p,rig_installation=installation,port='COM28',dtr=False,rts=False,transactions=[],cohorts=[],resource_stop_reasons=[],started_utc=datetime.now(timezone.utc).isoformat(),
  tool_sha256={str(Path(f).resolve().relative_to(rig.ROOT)):rig.digest(f) for f in (__file__,rig.__file__)},
  scope='Finite private Engine002/current-M zero-warmup timing; target pixels/GRAM and cross-image speedup NOT PROVEN')
 link=None;rid=95000;pending=None;record_start=0
 def save():rig.atomic_json(args.output/'results.json',d)
 def issue(command):
  nonlocal rid,pending,record_start
  pending=dict(request_id=rid,command=command,rows=[]);d['transactions'].append(pending);save();record_start=len(link.records)
  pending['rows']=transact(link,rid,command);rid+=1;save();return pending['rows']
 def status(command='status'):
  rows=issue(command);bundle={r['type']:r for r in rows};rig.identity(bundle,p);return bundle
 save()
 try:
  link=rig.link_class()('COM28',args.output/'uart.jsonl');initial=status();d['initial_status']=initial;expected=dict(initial['status'])
  for command,key,value in rig.configuration(args.transport):
   bundle=status(command);expected[key]=value;rig.preserve(expected,bundle['status']);expected=dict(bundle['status'])
  d['configured_status']=bundle;current=bundle['status'];settled=[]
  if prior:
   rig.preserve(prior['settings'],current);rig.demand(initial['status']['paused'] is True and initial['status']['step']==0,'larger stage must start same paused frame0')
  for case in d['plan']:
   checked=rig.finite(issue(f"asyncdisplay {case['count']} {case['steps']}"),p,current,case);d['cohorts'].append(checked);save()
   if not checked['pass_finite']:d['outcome']='NEGATIVE_CLOSED';break
   time.sleep(1);bundle=status();rig.preserve(current,bundle['status']);rig.demand(bundle['status']['step']==0,'paused restore advanced');current=bundle['status']
   settled.append((current['heap_free'],current['largest_block']));d['resource_stop_reasons']=rig.old.resource_trend(settled)
   if d['resource_stop_reasons']:d['outcome']='STOPPED_RESOURCE_TREND';break
  else:d['outcome']='CLOSED_PENDING_AUDIT'
 except Exception as error:
  if pending is not None and link is not None:pending['rows']=list(link.records[record_start:])
  d.update(outcome='FAILED_UNCERTAIN',error=f'{type(error).__name__}: {error}',recovery='No retry/status/cleanup/reset/OTA sent. Establish completion deliberately before another operation.');raise
 finally:
  if link is not None:link.close()
  d['finished_utc']=datetime.now(timezone.utc).isoformat()
  if (args.output/'uart.jsonl').exists():d['raw_uart_sha256']=rig.digest(args.output/'uart.jsonl')
  save()
 try:d['outcome']=rig.audit(d,p,rig.read_raw(args.output/'uart.jsonl'))['outcome']
 except Exception as error:d.update(outcome='FAILED_OFFLINE_AUDIT',error=f'{type(error).__name__}: {error}');save();raise
 save();return d

def main():
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('command',choices=('plan','status','capture'))
 parser.add_argument('--stage',choices=('smoke','short','qualification'),default='smoke');parser.add_argument('--transport',choices=('window','stream'),default='window')
 parser.add_argument('--package',type=Path);parser.add_argument('--install-receipt',type=Path);parser.add_argument('--prior-pass',type=Path);parser.add_argument('--output',type=Path);args=parser.parse_args()
 if args.command=='plan':
  package=rig.load_package(args.package) if args.package else None
  print(json.dumps(dict(scope='OFFLINE ONLY; no UART',environment=rig.ENV,package=package,stage=args.stage,transport=args.transport,plan=rig.plan(args.stage,args.transport),configuration=rig.configuration(args.transport),phases=rig.PHASES,warmup=0,interval_rule='COUNT displays/ownercycles, COUNT-1 completion intervals; first0 omitted; N1vs4 different endpoints, not speedup A/B',unknowns=['target pixel/hash/GRAM parity','optical refresh','RTOS reclamation','cross-image gain']),indent=2));return
 if not args.package or not args.install_receipt or not args.output:parser.error('package/install/fresh output required')
 p=rig.load_package(args.package);installation=rig.core.verify_install(args.install_receipt,p)
 if args.command=='status':
  args.output.mkdir(parents=True,exist_ok=False);link=None;data=dict(outcome='RUNNING',rig_package=p,rig_installation=installation)
  try:
   link=rig.link_class()('COM28',args.output/'uart.jsonl');rows=transact(link,94999,'status');rig.identity({r['type']:r for r in rows},p);data.update(outcome='STATUS_VERIFIED',rows=rows)
  except Exception as error:data.update(outcome='FAILED_UNCERTAIN',error=f'{type(error).__name__}: {error}');raise
  finally:
   if link is not None:link.close()
   if (args.output/'uart.jsonl').exists():data['raw_uart_sha256']=rig.digest(args.output/'uart.jsonl')
   rig.atomic_json(args.output/'results.json',data)
  return
 prior=prior_pass(args.prior_pass,p,installation,args.stage,args.transport);print(run(args,p,installation,prior)['outcome']+'; COM28closed; finite timing only')
if __name__=='__main__':main()
