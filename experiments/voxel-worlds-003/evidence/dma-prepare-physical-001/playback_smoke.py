"""Normal-playback transitions/liveness only; plan is offline, run owns COM28."""
from __future__ import annotations
import argparse
from datetime import datetime, timezone
import errno
import json
import os
from pathlib import Path
import sys
import time
import uuid
import rig

CONFIG = ('scene','preset','palette','model','x','y','horizon_override_row',
          'paused','hud','damage','strip_rows','parallel','compute','transport','cap_fps')
COUNTERS = ('dropped_steps','clamped_simulation_us','input_drops','telemetry_drops')
MEMORY = ('heap_free','heap_min','largest_block','loop_stack_hwm_bytes','worker_stack_hwm_bytes')
SCOPE = ('Normal-playback software transition/readiness/step advancement; '
         'no FPS, frame-hash, LCD GRAM, optical, touch-contact or endurance claim')

def atomic_receipt(path,value):
    """Retry host file I/O only; keep the previous complete receipt on failure."""
    payload=json.dumps(value,indent=2)+'\n'
    pending=path.with_name('.'+path.name+'.'+uuid.uuid4().hex+'.pending')
    for attempt in range(3):
        try:
            with pending.open('w',encoding='utf-8',newline='\n') as stream:
                stream.write(payload);stream.flush()
            os.replace(pending,path)
            return
        except OSError as error:
            transient=error.errno in (errno.EACCES,errno.EBUSY,errno.EINVAL) or getattr(error,'winerror',None) in (5,32,33)
            if attempt==2 or not transient:
                error.add_note('Previous receipt was not truncated; pending snapshot may remain at '+str(pending))
                raise
            time.sleep(.05*(attempt+1))

def plan():
    return [dict(scene=scene,preset=p,palette=rig.core.PALETTES[scene][p],
                 transport=('window','stream')[(i*3+p)%2])
            for i,scene in enumerate(rig.SCENES) for p in range(3)]

def check_records(rows, request_id):
    expected={'status','touch_status','resource_status','ota_status'}
    if len(rows)!=4 or {r.get('type') for r in rows}!=expected:
        raise ValueError('unexpected, duplicate or incomplete status response')
    if any(r.get('request_id')!=request_id for r in rows):
        raise ValueError('uncorrelated status response')

def check_status(bundle, package, mode, expected, previous=None, require_worker=False):
    rig.identity(bundle,package,mode)
    s=bundle['status']
    if s.get('failure')!='' or s.get('touch_ready') is not True:
        raise ValueError('application failure or touch not ready')
    for field in CONFIG:
        if field not in s:raise ValueError('missing configuration field '+field)
    for field,value in expected.items():
        if type(s.get(field)) is not type(value) or s[field]!=value:
            raise ValueError(f'configuration {field}: {s.get(field)!r} != {value!r}')
    for field in COUNTERS+MEMORY+('step','arena_capacity','arena_used','strip_bytes','transition_us'):
        if type(s.get(field)) is not int or s[field]<0:
            raise ValueError('missing/invalid unsigned status metric '+field)
    if any(s[field]<=0 for field in ('heap_free','heap_min','largest_block','loop_stack_hwm_bytes')):
        raise ValueError('nonpositive heap or loop stack observation')
    if require_worker and s.get('compute') is True and s['worker_stack_hwm_bytes']<=0:
        raise ValueError('enabled worker has no positive stack observation')
    if previous is not None:
        if any(s[f]<previous['status'][f] for f in COUNTERS):
            raise ValueError('lifetime counter regressed; possible restart')
        if s['telemetry_drops']!=previous['status']['telemetry_drops']:
            raise ValueError('telemetry lost during playback smoke')
    resource=bundle['resource_status']
    if resource.get('scene')!=s['scene']:
        raise ValueError('resource/status scene mismatch')

def advancement(before,after):
    a,b=before['status'],after['status']
    if any(a.get(k)!=b.get(k) for k in CONFIG+('seed',)):
        raise ValueError('configuration changed during no-command playback window')
    delta=(b['step']-a['step'])&0xffffffff
    if not 0<delta<0x80000000:
        raise ValueError('simulation step counter did not advance')
    return dict(simulation_steps_advanced=delta,
                counter_deltas={k:b[k]-a[k] for k in COUNTERS},
                minimum_observed_heap=min(a['heap_free'],b['heap_free']),
                minimum_observed_largest_block=min(a['largest_block'],b['largest_block']),
                scope='Step advancement is software liveness, not a displayed-frame/FPS observation')

def quiet(link,seconds):
    start=len(link.records); deadline=time.monotonic()+seconds
    while time.monotonic()<deadline:
        link.pump()
        if len(link.records)!=start or link.buffer:
            raise ValueError('unsolicited/incomplete UART traffic during playback window')

def run(args,package,installation):
    legacy=rig.core.load_legacy()
    args.output.mkdir(parents=True,exist_ok=False)
    result=dict(schema=1,outcome='RUNNING',profile='dma-normal-playback-smoke-001',
        scope=SCOPE,package=package,installation=installation,plan=plan(),
        port='COM28',dtr=False,rts=False,wait_seconds=args.wait_seconds,
        started_utc=datetime.now(timezone.utc).isoformat(),events=[],cases=[])
    def save():
        atomic_receipt(args.output/'results.json',result)
    link=None;rid=60000;previous=None;expected={};mode=None
    def query(command='status',changes=None,new_mode=None,require_worker=False):
        nonlocal rid,previous,mode
        result['pending_command']=dict(request_id=rid,command=command);save()
        start=len(link.records);bundle=link.status_bundle(rid,command)
        result['events'].append(dict(request_id=rid,command=command,bundle=bundle));save()
        check_records(link.records[start:],rid)
        if link.buffer:raise ValueError('partial UART traffic after complete status')
        if new_mode is not None:mode=new_mode
        if changes:expected.update(changes)
        check_status(bundle,package,mode,expected,previous,require_worker)
        previous=bundle;rid+=1;result.pop('pending_command',None);save()
        return bundle
    save()
    try:
        link=legacy.Link('COM28',args.output/'uart.jsonl')
        initial=query();result['initial_status']=initial
        expected.update({k:initial['status'][k] for k in CONFIG})
        mode=initial['status']['prepare_before_wait']
        # A finished benchmark/OTA transfer must be quiet before any mutation.
        quiet(link,.4)
        query('prepare 1',new_mode=True)
        commands=(('hud 0',{'hud':False}),('cap 30',{'cap_fps':30}),
            ('damage 0',{'damage':False}),('pipeline 16',{'strip_rows':16}),
            ('parallel 1',{'parallel':True}),('compute 1',{'compute':True}),
            ('pause 0',{'paused':False}),('horizon auto',{'horizon_override_row':-1}),
            ('params 0.500000 0.500000',{'x':.5,'y':.5}))
        for command,changes in commands:query(command,changes)
        def configure(case):
            query('transport '+case['transport'],{'transport':case['transport']})
            query('scene '+case['scene'],dict(scene=case['scene'],preset=0,model='default',x=.5,y=.5))
            query('preset '+str(case['preset']),dict(preset=case['preset'],x=.5,y=.5))
            return query('palette '+str(case['palette']),{'palette':case['palette']})
        for case in result['plan']:
            before=configure(case);quiet(link,args.wait_seconds);after=query(require_worker=True)
            record=dict(case=case,before=before,after=after,**advancement(before,after))
            result['cases'].append(record);save()
            print(f"[{len(result['cases'])}/9] {case['scene']} p{case['preset']} {case['transport']}: "
                  f"steps advanced {record['simulation_steps_advanced']}",flush=True)
        final_case=dict(scene='stormglass-v2n-interleaved',preset=0,palette=2,transport='stream')
        configure(final_case)
        before=query();quiet(link,args.wait_seconds);after=query(require_worker=True)
        result['final_playback']=dict(case=final_case,before=before,after=after,**advancement(before,after))
        result['final_status']=after
        snapshots=[e['bundle']['status'] for e in result['events']]
        result['observations']=dict(
            minimum_observed_heap_free=min(s['heap_free'] for s in snapshots),
            minimum_observed_largest_block=min(s['largest_block'] for s in snapshots),
            minimum_observed_loop_stack_hwm_bytes=min(s['loop_stack_hwm_bytes'] for s in snapshots),
            minimum_observed_enabled_worker_stack_hwm_bytes=min(s['worker_stack_hwm_bytes'] for s in snapshots if s['compute']),
            lifetime_counter_deltas={k:after['status'][k]-initial['status'][k] for k in COUNTERS})
        result['outcome']='PLAYBACK_LIVENESS_PASS'
    except Exception as error:
        result.update(outcome='FAILED_PLAYBACK_SMOKE',error=f'{type(error).__name__}: {error}',
                      recovery='No restoration sent. Start a fresh identity/status preflight before mutations.')
        raise
    finally:
        if link is not None:link.close()
        result['finished_utc']=datetime.now(timezone.utc).isoformat()
        result['tool_sha256']={str(p.resolve().relative_to(rig.ROOT)).replace('\\','/'):rig.core.digest(p)
            for p in (Path(__file__),rig.HERE/'rig.py',Path(rig.core.__file__),Path(legacy.__file__))}
        if (args.output/'uart.jsonl').exists():result['raw_uart_sha256']=rig.core.digest(args.output/'uart.jsonl')
        try:save()
        except OSError as write_error:
            if result['outcome']!='FAILED_PLAYBACK_SMOKE':raise
            # Preserve the original failure and pending receipt; no UART retry.
            print('Final failure receipt could not be published: '+repr(write_error),file=sys.stderr)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('command',choices=('plan','run'))
    p.add_argument('--package',type=Path,required=True)
    p.add_argument('--install-receipt',type=Path,required=True)
    p.add_argument('--output',type=Path)
    p.add_argument('--wait-seconds',type=float,default=2.0,help='No-command playback dwell, 1..10 seconds')
    args=p.parse_args()
    if not 1<=args.wait_seconds<=10:p.error('--wait-seconds must be finite and within 1..10')
    package=rig.core.load_package(args.package);installation=rig.core.verify_install(args.install_receipt,package)
    if args.command=='plan':
        print(json.dumps(dict(scope='OFFLINE PLAN; no UART access',package=package,installation=installation,
            cases=plan(),prepare_before_wait=True,cap_fps=30,strip_rows=16,parallel=True,compute=True,
            hud=False,damage=False,params=[.5,.5],horizon_row=-1,wait_seconds=args.wait_seconds,
            final=dict(scene='stormglass-v2n-interleaved',preset=0,palette=2,transport='stream'),
            result_scope=SCOPE),indent=2));return
    if args.output is None:p.error('run requires a fresh --output directory')
    args.output=args.output.resolve();run(args,package,installation)

if __name__=='__main__':main()
