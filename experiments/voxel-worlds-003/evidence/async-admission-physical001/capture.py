"""Root-only admission capture. Plan is offline; no reset/flash/bench commands."""
import argparse
from datetime import datetime,timezone
import json
from pathlib import Path
import time
import admission_rig as rig

def transact(link,rid,command):
    start=len(link.records);link.send(rid,command)
    def done(records):
        rows=records[start:];rig.demand(all(r.get('request_id')==rid for r in rows),'uncorrelated/noisy UART')
        allowed=rig.STATUS if command!='asyncprobe 1' else rig.STATUS|{'async_probe_begin','async_probe_resource','async_probe_end','async_probe_reject'}
        rig.demand(all(r.get('type') in allowed for r in rows),'unexpected UART record')
        rig.demand(len(rows)<=(4 if command!='asyncprobe 1' else 15),'overlong response')
        return list(rows) if rig.complete(command,rows) else None
    rows=link.wait(done,60,'complete '+command+' closure');rig.demand(not link.buffer,'partial UART after closure');return rows

def prior_pass(path,p,installation,count):
    if count==1:return None
    rig.demand(path is not None,'repeats require prior same-image PASS')
    path=Path(path);data=json.loads((path/'results.json').read_text())
    rig.demand(data.get('outcome')=='ADMISSION_PASS' and data.get('rig_installation')==installation,'prior PASS/installation differs')
    rig.demand(data.get('raw_uart_sha256')==rig.digest(path/'uart.jsonl'),'prior raw changed')
    raw=rig.read_raw(path/'uart.jsonl');checked=rig.audit(data,p,raw)
    rig.demand(checked['outcome']=='ADMISSION_PASS' and checked['positive_probes']>=(1 if count==3 else 3),'prior progression insufficient')
    configured=next(r for r in raw[3]['rows'] if r['type']=='status')
    settings={k:configured[k] for k in (*rig.SCALARS,'telemetry_drops','input_drops')}
    return dict(path=str(path.resolve()),sha256=rig.digest(path/'results.json'),probes=checked['positive_probes'],settings=settings)

def run(args,p,installation,prior):
    rig.demand(args.repeats==1 or prior is not None,'prior PASS required before repeated probes')
    args.output.mkdir(parents=True,exist_ok=False)
    data=dict(schema=1,outcome='RUNNING',rig_package=p,rig_installation=installation,requested_repeats=args.repeats,prior_pass=prior,
        port='COM28',dtr=False,rts=False,transactions=[],probes=[],resource_stop_reasons=[],started_utc=datetime.now(timezone.utc).isoformat(),
        scope='Admission/lifecycle/public scalar frame0 only; no physical pixels/GRAM/FPS')
    link=None;rid=90000;pending=None;record_start=0
    def save():rig.atomic_json(args.output/'results.json',data)
    def issue(command):
        nonlocal rid,pending,record_start
        pending=dict(request_id=rid,command=command,rows=[]);data['transactions'].append(pending);save();record_start=len(link.records)
        pending['rows']=transact(link,rid,command);rid+=1;save();return pending['rows']
    def status(command='status'):
        rows=issue(command);bundle={r['type']:r for r in rows};rig.identity(bundle,p);return bundle
    save()
    try:
        link=rig.link_class()('COM28',args.output/'uart.jsonl')
        initial=status();data['initial_status']=initial;expected=dict(initial['status'])
        for command,key,value in (('pause 1','paused',True),('hud 0','hud',False),('cap 30','cap_fps',30)):
            bundle=status(command);expected[key]=value;rig.preserve(expected,bundle['status']);expected=dict(bundle['status'])
        data['configured_status']=bundle;baseline=bundle['status'];settled=[]
        if prior:
            rig.preserve(prior['settings'],baseline)
            rig.demand(initial['status']['paused'] is True and initial['status']['step']==0,'series must continue same paused frame0')
        for _ in range(args.repeats):
            check=rig.probe(issue('asyncprobe 1'),p,baseline);data['probes'].append(check);save()
            if not check['pass_admission']:data['outcome']='NEGATIVE_CLOSED';break
            time.sleep(1)
            bundle=status();rig.preserve(baseline,bundle['status']);rig.demand(bundle['status']['step']==0,'paused restored frame advanced')
            baseline=bundle['status'];settled.append((baseline['heap_free'],baseline['largest_block']))
            data['resource_stop_reasons']=rig.resource_trend(settled)
            if data['resource_stop_reasons']:
                data['outcome']='STOPPED_RESOURCE_TREND';break
        else:data['outcome']='CLOSED_PENDING_AUDIT'
    except Exception as error:
        if pending is not None and link is not None:pending['rows']=list(link.records[record_start:])
        data.update(outcome='FAILED_UNCERTAIN',error=f'{type(error).__name__}: {error}',
            recovery='No retry/reset/cleanup sent. Root must inspect closure and obtain fresh identity before further operation.')
        raise
    finally:
        if link is not None:link.close()
        data['finished_utc']=datetime.now(timezone.utc).isoformat()
        if (args.output/'uart.jsonl').exists():data['raw_uart_sha256']=rig.digest(args.output/'uart.jsonl')
        save()
    try:data['outcome']=rig.audit(data,p,rig.read_raw(args.output/'uart.jsonl'))['outcome']
    except Exception as error:
        data.update(outcome='FAILED_OFFLINE_AUDIT',error=f'{type(error).__name__}: {error}');save();raise
    data['tool_sha256']={str(Path(f).resolve().relative_to(rig.ROOT)):rig.digest(f) for f in (__file__,rig.__file__)}
    save();return data

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('command',choices=('plan','status','capture'))
    parser.add_argument('--package',type=Path);parser.add_argument('--install-receipt',type=Path);parser.add_argument('--output',type=Path)
    parser.add_argument('--repeats',type=int,choices=(1,3,10),default=1);parser.add_argument('--prior-pass',type=Path);args=parser.parse_args()
    if args.command=='plan':
        package=rig.load_package(args.package) if args.package else None
        print(json.dumps(dict(scope='OFFLINE; no UART',package=package,environment=rig.ENV,port='COM28',mac=rig.MAC,repeats=args.repeats,
          commands=['status','pause 1','hud 0','cap 30','asyncprobe 1','idle at least1 second','status'],phases=rig.PHASES,
          unknowns=['restored first pixels','optical cadence','RTOS deferred reclamation','FPS/endurance']),indent=2));return
    if not args.package or not args.install_receipt or not args.output:parser.error('package/install/fresh output required')
    p=rig.load_package(args.package);installation=rig.core.verify_install(args.install_receipt,p)
    if args.command=='status':
        args.output.mkdir(parents=True,exist_ok=False);link=None
        try:
            link=rig.link_class()('COM28',args.output/'uart.jsonl');rows=transact(link,89999,'status');rig.identity({r['type']:r for r in rows},p)
            rig.atomic_json(args.output/'results.json',dict(outcome='STATUS_VERIFIED',rig_package=p,rig_installation=installation,rows=rows))
        finally:
            if link is not None:link.close()
        return
    args.output=args.output.resolve();prior=prior_pass(args.prior_pass,p,installation,args.repeats)
    print(run(args,p,installation,prior)['outcome']+'; COM28 closed; no pixels/FPS claim')

if __name__=='__main__':main()
