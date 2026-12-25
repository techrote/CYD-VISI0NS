"""Sole-owner COM28 fixed-N/interactive ABBA capture; plan never opens a port."""
import argparse
from datetime import datetime,timezone
from pathlib import Path
import json
import sys
import batch_rig as rig

def timed(link,rid,profile):
    start=len(link.records);begin_kind,end_kind=('bench_begin','bench_end') if profile=='fixed' else ('trace_begin','trace_end')
    link.send(rid,'bench 96' if profile=='fixed' else 'trace 96')
    def complete(records):
        rows=records[start:]
        if any(r.get('type') not in (begin_kind,'sample',end_kind,*rig.STATUS_TYPES) or r.get('request_id')!=rid for r in rows):
            raise ValueError('unexpected/noisy/uncorrelated row in timed window')
        begins=[r for r in rows if r['type']==begin_kind];ends=[r for r in rows if r['type']==end_kind]
        if len(begins)>1 or len(ends)>1:raise ValueError('duplicate timed begin/end')
        statuses=[r for r in rows if r['type'] in rig.STATUS_TYPES]
        if statuses:
            rig.demand(ends and rows.index(ends[0])<rows.index(statuses[0]),'status arrived before timed end')
            rig.demand(len(statuses)<=4 and len({r['type'] for r in statuses})==len(statuses),'duplicate post-end status')
        if begins and ends and len(statuses)==4:
            end_index=rows.index(ends[0]);rig.demand(rows[0]['type']==begin_kind and all(r['type']=='sample' for r in rows[1:end_index]) and all(r['type'] in rig.STATUS_TYPES for r in rows[end_index+1:]),'misordered timed boundaries')
            rig.status_rows(statuses,rid)
            return dict(begin=begins[0],samples=[r for r in rows if r['type']=='sample'],end=ends[0],post_status={r['type']:r for r in statuses})
        return None
    return link.wait(complete,180,'complete batch '+profile+' window')

def run(args,package,installation,index,native_record):
    legacy=rig.core.load_legacy();args.output.mkdir(parents=True,exist_ok=False)
    result=dict(schema=1,outcome='RUNNING',profile=args.profile,rig_package=package,rig_installation=installation,
        native_oracles=native_record,rig_plan=rig.plan(args.profile),source_tree_sha256=package['source_tree_sha256'],
        firmware_sha256=package['image_sha256'],port='COM28',dtr=False,rts=False,samples_per_cohort=96,
        started_utc=datetime.now(timezone.utc).isoformat(),transactions=[],cohorts=[],invalid_attempts=[],
        scope='Software supplied-step/update and UART render/submit/transfer timing; no LCD GRAM or optical result')
    def save():rig.atomic_json(args.output/'results.json',result)
    link=None;rid=70000;expected={};mode=None;n=None;previous=None
    def query(command='status',changes=None):
        nonlocal rid,mode,n,previous
        entry=dict(request_id=rid,command=command,kind='status');result['transactions'].append(entry);save()
        start=len(link.records);bundle=link.status_bundle(rid,command);entry['bundle']=bundle
        rig.status_rows(link.records[start:],rid);rig.demand(not link.buffer,'partial UART after complete status')
        if changes:expected.update(changes)
        if command.startswith('batch '):mode=bool(int(command.split()[1]))
        if command.startswith('benchsteps '):n=int(command.split()[1])
        rig.identity(bundle,package,mode,n,expected)
        if previous is not None:
            rig.demand(bundle['status']['telemetry_drops']==previous['status']['telemetry_drops'],'telemetry dropped between commands')
            for f in ('dropped_steps','clamped_simulation_us','input_drops'):
                rig.demand(bundle['status'][f]>=previous['status'][f],'lifetime counter regressed')
        previous=bundle;rid+=1;save();return bundle
    save()
    try:
        link=legacy.Link('COM28',args.output/'uart.jsonl')
        initial=query();result['initial_status']=initial
        mode=initial['status']['batch_updates'];n=initial['status']['bench_steps']
        if args.command=='status':result['final_status']=initial;result['outcome']='STATUS_VERIFIED';return
        globals=(('prepare 1',{'prepare_before_wait':True}),('hud 0',{'hud':False}),
            ('cap 0',{'cap_fps':0}),('damage 0',{'damage':False}),('transport window',{'transport':'window'}),
            ('pipeline 16',{'strip_rows':16}),('parallel 1',{'parallel':True}),('compute 1',{'compute':True}),
            ('pause 0',{'paused':False}),('horizon auto',{'horizon_override_row':-1}),
            ('params 0.500000 0.500000',{'x':.5,'y':.5}))
        for command,changes in globals:query(command,changes)
        for planned in result['rig_plan']:
            case=dict(planned)
            query('cap '+str(case['cap_fps']),{'cap_fps':case['cap_fps']})
            query('batch '+str(int(case['batch_updates'])))
            query('benchsteps '+str(case['bench_steps']))
            query('scene '+case['scene'],dict(scene=case['scene'],preset=0,model='default',x=.5,y=.5))
            bundle=query('palette '+str(case['palette']),{'palette':case['palette']})
            rig.configured(bundle,package,case)
            case.update(seed=bundle['status']['seed'],telemetry_drops_baseline=bundle['status']['telemetry_drops'])
            result['transactions'].append(dict(request_id=rid,kind='timed',command='bench 96' if args.profile=='fixed' else 'trace 96'));save()
            value=timed(link,rid,args.profile);rid+=1;value.update(case=case,configured_status=bundle)
            steps=rig.cohort(value,package,args.profile)
            if index is not None:rig.check_native(value,steps,index)
            value['final_App_steps']=steps;result['cohorts'].append(value);save()
            print(f"[{len(result['cohorts'])}/{len(result['rig_plan'])}] {case['scene']} "
                f"{args.profile} batch={int(case['batch_updates'])} N={case['bench_steps']} "
                f"cap={case['cap_fps']} final_App_steps={steps}",flush=True)
        for command,changes in (('benchsteps 1',{}),('batch 1',{}),('cap 30',{'cap_fps':30}),
            ('scene stormglass-v2n-interleaved',dict(scene='stormglass-v2n-interleaved',preset=0,model='default',x=.5,y=.5)),
            ('palette 2',{'palette':2})):
            final=query(command,changes)
        result['final_status']=final
        result['outcome']='MEASURED' if args.profile=='fixed' else 'CAPTURED_PENDING_NATIVE'
    except Exception as error:
        result.update(outcome='FAILED_CAPTURE',error=f'{type(error).__name__}: {error}',
            recovery='No restoration after failure. Fresh package/source/VALID status preflight required.')
        raise
    finally:
        if link is not None:link.close()
        result['finished_utc']=datetime.now(timezone.utc).isoformat()
        result['tool_sha256']={str(p.resolve().relative_to(rig.ROOT)).replace('\\','/'):rig.core.digest(p)
            for p in (Path(__file__),Path(rig.__file__),Path(rig.core.__file__),Path(legacy.__file__))}
        if (args.output/'uart.jsonl').exists():result['raw_uart_sha256']=rig.core.digest(args.output/'uart.jsonl')
        try:save()
        except OSError as write_error:
            if result['outcome']!='FAILED_CAPTURE':raise
            print('Final failure receipt unpublished: '+repr(write_error),file=sys.stderr)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('command',choices=('plan','status','capture'))
    p.add_argument('--profile',choices=('fixed','trace'),default='fixed')
    p.add_argument('--package',type=Path,required=True);p.add_argument('--install-receipt',type=Path,required=True)
    p.add_argument('--oracle-manifest',type=Path);p.add_argument('--output',type=Path)
    args=p.parse_args();package=rig.core.load_package(args.package);installation=rig.core.verify_install(args.install_receipt,package)
    native,index,native_record=rig.native_manifest(args.oracle_manifest,package) if args.oracle_manifest else (None,None,None)
    if args.profile=='fixed' and index is not None:
        rig.demand(native.get('profile')=='fixed' and len(index)==12,'fresh fixed-profile 12-key native manifest required')
        for scene,palette in zip(rig.SCENES,rig.PALETTES):
            for n in (1,2,3,4):
                rig.demand(any(k[0:3]==(scene,0,palette) and k[-1]==126*n for k in index),'missing fixed-N native coverage')
    if args.profile=='trace' and args.oracle_manifest:p.error('trace native references are generated after the closed capture')
    if args.command=='plan':
        print(json.dumps(dict(scope='OFFLINE PLAN; no UART',package=package,installation=installation,
            native_oracles=native_record,profile=args.profile,cohorts=len(rig.plan(args.profile)),
            measured_presents=96*len(rig.plan(args.profile)),cases=rig.plan(args.profile)),indent=2));return
    if args.output is None:p.error('status/capture require fresh --output')
    if args.command=='capture' and args.profile=='fixed' and index is None:p.error('fixed capture requires fresh exact-image --oracle-manifest')
    args.output=args.output.resolve();run(args,package,installation,index,native_record)

if __name__=='__main__':main()
