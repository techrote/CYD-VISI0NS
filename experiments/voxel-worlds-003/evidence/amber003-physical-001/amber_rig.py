"""Strict update-batch plans, identities and raw UART; no module opens a port."""
from __future__ import annotations
from collections import defaultdict
import errno
import importlib.util
import json
import math
import os
from pathlib import Path
import re
import sys
import time
import uuid

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
OLD=ROOT/'experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001'
def load(name,path):
    spec=importlib.util.spec_from_file_location(name,path)
    module=importlib.util.module_from_spec(spec);sys.modules[name]=module
    spec.loader.exec_module(module);return module
core=load('batch_identity_core',OLD/'campaign.py')
native_helpers=load('batch_native_helpers',OLD/'host-oracles-001/generate.py')
REFERENCE='stormglass-v2m'
VARIANTS=('amber003-cache','amber003-math','amber003-worker')
SCENES=(REFERENCE,*VARIANTS)
PALETTES=(1,1,1,1)
BENCH_STEPS=(1,4)
STATUS_TYPES={'status','touch_status','resource_status','ota_status'}
PHASES=('sim_us','raster_us','compose_us','prepare_us','submit_us','wait_us','present_us',
        'main_render_us','worker_render_us','join_us','service_gap_us','service_us','compare_us',
        'transfer_ownership_us','completion_observed_us')
KEYS=('trial_variant','arm','scene','preset','palette','transport','parallel','compute','pipeline','param_x','param_y',
      'horizon_row','prepare_before_wait','batch_updates','bench_steps','cap_fps','repeat')
HEX64=re.compile('[0-9a-f]{16}')
def demand(condition,message):
    if not condition:raise ValueError(message)

def load_package(path):
    package=core.load_package(path)
    manifest=json.loads((Path(package['path'])/'manifest.json').read_text(encoding='utf-8'))
    build=manifest.get('build',{})
    demand(build.get('environment')=='cyd-serial-ota-amber003','Amber comparison environment required')
    flags=build.get('resolved_build_flags',[])
    for flag in ('-DVISIONS_STORMGLASS_LMN_EXPERIMENT=1','-DVISIONS_AMBER003_EXPERIMENT=1',
                 '-DVISIONS_AMBER003_BOOT_SELF_TEST=1'):
        demand(flag in flags,'missing comparison build flag: '+flag)
    demand(build.get('optimization')=='O3' and build.get('dependency_optimization')=='O2',
           'expected application O3 / dependency O2 scope')
    return package

def atomic_json(path,value):
    """Same-directory replace with at most three host-only I/O attempts."""
    payload=json.dumps(value,indent=2)+'\n'
    pending=path.with_name('.'+path.name+'.'+uuid.uuid4().hex+'.pending')
    for attempt in range(3):
        try:
            with pending.open('w',encoding='utf-8',newline='\n') as stream:
                stream.write(payload);stream.flush()
            os.replace(pending,path);return
        except OSError as error:
            transient=error.errno in (errno.EACCES,errno.EBUSY,errno.EINVAL) or getattr(error,'winerror',None) in (5,32,33)
            if attempt==2 or not transient:
                error.add_note('Old receipt preserved; pending snapshot may remain at '+str(pending));raise
            time.sleep(.05*(attempt+1))

def plan(profile):
    demand(profile in ('fixed','trace'),'unknown profile');cases=[]
    for variant in VARIANTS:
        for n in (BENCH_STEPS if profile=='fixed' else (0,30)):
            repeats={'reference':0,'candidate':0}
            for slot,arm in enumerate(('reference','candidate','candidate','reference')):
                scene=REFERENCE if arm=='reference' else variant
                cases.append(dict(trial_variant=variant,arm=arm,scene=scene,preset=0,palette=1,
                    transport='window',parallel=1,compute=1,pipeline=16,param_x=.5,param_y=.5,
                    horizon_row=-1,prepare_before_wait=True,batch_updates=True,
                    bench_steps=n if profile=='fixed' else 1,cap_fps=0 if profile=='fixed' else n,
                    repeat=repeats[arm],abba_slot=slot,ordinal=len(cases)))
                repeats[arm]+=1
    return cases

def identity(bundle,package,mode=None,steps=None,expected=None):
    core.verify_identity(bundle,package);s=bundle['status']
    marker=f"VISIONS_BUILD:{package['source_commit'][:12]}:{'dirty' if package['source_dirty'] else 'clean'}:{package['source_tree_sha256']}"
    demand(s.get('source')==package['source_commit'][:12] and s.get('build_identity')==marker,'live full build marker mismatch')
    demand(bundle['resource_status'].get('scene')==s.get('scene'),'resource/status scene mismatch')
    demand(s.get('failure')=='' and s.get('touch_ready') is True,'application failure/touch not ready')
    demand(type(s.get('prepare_before_wait')) is bool,'missing preparation mode')
    demand(type(s.get('batch_updates')) is bool,'missing batch mode')
    demand(type(s.get('bench_steps')) is int and 1<=s['bench_steps']<=4,'missing/bad bench step setting')
    if mode is not None:demand(s['batch_updates'] is mode,'effective batch mode mismatch')
    if steps is not None:demand(s['bench_steps']==steps,'effective bench step setting mismatch')
    for k,v in (expected or {}).items():
        demand(type(s.get(k)) is type(v) and s[k]==v,'effective configuration mismatch: '+k)
    for k in ('step','heap_free','heap_min','largest_block','loop_stack_hwm_bytes','worker_stack_hwm_bytes',
              'telemetry_drops','input_drops','dropped_steps','clamped_simulation_us'):
        demand(type(s.get(k)) is int and s[k]>=0,'invalid unsigned status metric '+k)
    demand(s['heap_free']>0 and s['largest_block']>0 and s['loop_stack_hwm_bytes']>0,'invalid memory observation')

def configured(bundle,package,case):
    expected=dict(scene=case['scene'],preset=0,palette=case['palette'],model='default',transport='window',
        parallel=True,compute=True,strip_rows=16,x=.5,y=.5,horizon_override_row=-1,
        prepare_before_wait=True,hud=False,damage=False,paused=False,cap_fps=case['cap_fps'])
    identity(bundle,package,case['batch_updates'],case['bench_steps'],expected)
    demand(bundle['status'].get('seed')==0x414d4252,'Amber reference/candidate seed mismatch')
    demand(bundle['resource_status'].get('compute_supported') is (case['scene']=='amber003-worker'),
           'untruthful Amber parallel-update capability metadata')

def status_rows(rows,rid):
    demand(len(rows)==4 and {r.get('type') for r in rows}==STATUS_TYPES,'incomplete/duplicate/noisy status response')
    demand(all(r.get('request_id')==rid for r in rows),'uncorrelated status response')

def raw_uart(path,profile):
    """Strict all-command order and no TX/noise during warmup/collect/dump."""
    begin_kind,end_kind=('bench_begin','bench_end') if profile=='fixed' else ('trace_begin','trace_end')
    active=None;pending=bytearray();completed={};statuses=defaultdict(list);transactions=[];last_ns=-1
    for row in (json.loads(l) for l in Path(path).read_text(encoding='ascii').splitlines()):
        demand(type(row.get('t_ns')) is int and row['t_ns']>=last_ns,'raw timestamps regressed/missing')
        last_ns=row['t_ns'];wire=bytes.fromhex(row['hex'])
        if row['direction']=='tx':
            demand(active is None,'TX inside timed window')
            demand(not pending.strip(),'TX while a partial RX line remained')
            if transactions:
                prior=transactions[-1]['request_id']
                demand(len(statuses[prior])==4,'TX before previous response/post-end status completed')
            match=re.fullmatch(rb'@([1-9][0-9]*) ([ -~]+)\n',wire)
            demand(match is not None,'malformed/multiple raw TX commands')
            rid=int(match[1]);demand(all(t['request_id']!=rid for t in transactions),'duplicate TX request ID')
            transactions.append(dict(request_id=rid,command=match[2].decode('ascii')));continue
        demand(row['direction']=='rx','unknown raw direction');pending.extend(wire)
        while b'\n' in pending:
            line,_,tail=pending.partition(b'\n');pending[:]=tail
            if not line.strip():continue
            try:event=json.loads(line)
            except (ValueError,UnicodeDecodeError) as error:raise ValueError('malformed/non-JSON raw RX') from error
            demand(isinstance(event,dict),'non-object raw RX');kind=event.get('type');rid=event.get('request_id')
            demand(transactions and transactions[-1]['request_id']==rid,'uncorrelated/out-of-order raw RX')
            if kind==begin_kind:
                demand(active is None and rid not in completed,'nested/duplicate timed begin')
                demand(transactions[-1]==dict(request_id=rid,command=('bench 96' if profile=='fixed' else 'trace 96')),'begin has no matching timed request')
                active=dict(begin=event,samples=[])
            elif kind in ('sample',end_kind):
                demand(active is not None and rid==active['begin']['request_id'],'timed row outside matching window')
                if kind=='sample':active['samples'].append(event)
                else:active['end']=event;completed[rid]=active;active=None
            else:
                demand(active is None,'unexpected event inside timed window')
                demand(kind in STATUS_TYPES,'unexpected/error/reset RX outside timed window')
                if transactions[-1]['command'] in ('bench 96','trace 96'):
                    demand(rid in completed,'status arrived before timed end')
                statuses[rid].append(event)
    demand(active is None and not pending.strip(),'raw ends active or with partial RX')
    for rid,rows in statuses.items():status_rows(rows,rid)
    demand(len(transactions)==len(statuses),'missing command/post-end response')
    return dict(cohorts=completed,statuses={rid:{r['type']:r for r in rows} for rid,rows in statuses.items()},transactions=transactions)

def cohort(c,package,profile):
    case,beg,end,samples=(c[k] for k in ('case','begin','end','samples'));configured(c['configured_status'],package,case)
    demand((beg.get('type'),end.get('type'))==(('bench_begin','bench_end') if profile=='fixed' else ('trace_begin','trace_end')),'wrong timed boundary types')
    rid=beg.get('request_id');demand(type(rid) is int and rid>0 and end.get('request_id')==rid,'bad timed request ID')
    expected=dict(scene=case['scene'],preset=0,palette=case['palette'],seed=case['seed'],model='default',
        source=package['source_commit'][:12],samples=96,warmup=30,x=.5,y=.5,horizon_override_row=-1,
        hud=False,damage=False,cap_fps=case['cap_fps'],strip_rows=16,parallel=True,compute=True,
        transport='window',prepare_before_wait=True,batch_updates=case['batch_updates'],bench_steps=case['bench_steps'])
    for k,v in expected.items():demand(type(beg.get(k)) is type(v) and beg[k]==v,'begin context mismatch: '+k)
    demand(len(samples)==96 and end.get('samples')==96,'incomplete 96-frame window')
    demand(end.get('external_commands')==0 and end.get('telemetry_drops')==case['telemetry_drops_baseline'],'commands/telemetry loss')
    demand(end.get('frame_hash_scope')=='post-window-software-raster','unsupported software hash scope')
    for field in ('frame_hash','state_hash'):demand(isinstance(end.get(field),str) and HEX64.fullmatch(end[field]),'missing/bad '+field)
    for i,s in enumerate(samples):
        demand(s.get('request_id')==rid and s.get('i')==i,'missing/duplicate/unordered sample')
        for field in PHASES+('interval_us','heap_free','largest_block','steps'):
            demand(type(s.get(field)) is int and s[field]>=0,'invalid/missing sample '+field)
        demand(s['interval_us']>0 and s['heap_free']>0 and s['largest_block']>0,'nonpositive interval/memory')
        demand(s.get('generated_pixels')==76800 and s.get('transmitted_pixels')==76800 and s.get('submissions')==15 and s.get('skipped_tiles')==0,'not native full-frame rows16')
        demand(s['steps']==case['bench_steps'] if profile=='fixed' else 0<=s['steps']<=4,'sample supplied steps mismatch')
    demand(end.get('batch_updates') is case['batch_updates'] and end.get('bench_steps')==case['bench_steps'],'end mode/steps mismatch')
    configured(c['post_status'],package,case)
    demand(c['post_status']['status']['request_id']==rid and c['post_status']['status']['step']==end.get('app_step_end'),'post-end App step/request mismatch')
    demand(c['post_status']['status']['worker_stack_hwm_bytes']>0,'worker stack observation missing after timed work')
    if profile=='fixed':
        demand(beg.get('simulation')==('one-fixed-step-per-present' if case['bench_steps']==1 else 'fixed-steps-per-present'),'fixed simulation contract mismatch')
        demand(beg.get('steps_per_present')==case['bench_steps'],'steps_per_present mismatch')
        demand(end.get('steps_per_present')==case['bench_steps'],'end steps_per_present mismatch')
        demand(end.get('app_step_end')==126*case['bench_steps'],'fixed final App step mismatch')
        return end['app_step_end']
    demand(beg.get('simulation')==end.get('simulation')=='interactive-accumulator' and 'steps_per_present' not in beg and 'steps_per_present' not in end,'trace simulation contract mismatch')
    for f in ('app_step_begin','dropped_steps_begin','clamped_simulation_us_begin','accumulator_us_begin'):
        demand(type(beg.get(f)) is int and beg[f]>=0,'missing/bad trace begin '+f)
    for f in ('app_step_collect_begin','app_step_end','dropped_steps_collect_begin','dropped_steps_end',
              'clamped_simulation_us_collect_begin','clamped_simulation_us_end','accumulator_us_collect_begin','accumulator_us_end'):
        demand(type(end.get(f)) is int and end[f]>=0,'missing/bad trace end '+f)
    demand(beg['app_step_begin']==0 and beg['accumulator_us_begin']==0,'trace did not reset scene/accumulator')
    demand(0<=end['app_step_collect_begin']<=120 and end['app_step_end']<=504,'trace step bounds exceeded')
    demand(end['app_step_end']-end['app_step_collect_begin']==sum(s['steps'] for s in samples),'trace measured step accounting mismatch')
    for base in ('dropped_steps','clamped_simulation_us'):
        demand(beg[base+'_begin']<=end[base+'_collect_begin']<=end[base+'_end'],'trace lifetime counter regressed')
        demand(beg[base+'_begin']>=c['configured_status']['status'][base],'trace begin counter before configured snapshot')
        demand(c['post_status']['status'][base]==end[base+'_end'],'post-end trace counter mismatch')
    demand(end['accumulator_us_collect_begin']<16667 and end['accumulator_us_end']<16667,'trace accumulator remainder out of bounds')
    return end['app_step_end']

def oracle_key(scene,preset,palette,seed,steps):return (scene,preset,palette,seed,steps)

def native_manifest(path,package):
    path=Path(path).resolve();m=json.loads(path.read_text(encoding='utf-8'))
    if 'native_commands_sha256' in m:
        demand(core.digest(path.parent/'native-commands.jsonl')==m['native_commands_sha256'],'native command receipt changed')
    for field,key in (('package_source_commit','source_commit'),('package_source_tree_sha256','source_tree_sha256'),
                      ('package_image_sha256','image_sha256'),('firmware_inputs_dirty','source_dirty')):
        demand(m.get(field)==package[key],'native manifest/package mismatch: '+field)
    index={}
    for row in m['records']:
        key=oracle_key(*(row[k] for k in ('scene','preset','palette','seed','steps')))
        demand(key not in index,'duplicate native oracle');index[key]=row
        demand(row.get('params')==[.5,.5] and row.get('horizon_row')==-1 and row.get('hud') is False and row.get('compute_modes_match')==[0,1],'native context/compute parity missing')
        for field in ('png','rgb565le'):demand(core.digest(path.parent/row[field])==row[field+'_sha256'],'native artifact hash changed')
        pixels=(path.parent/row['rgb565le']).read_bytes()
        demand(len(pixels)==153600 and native_helpers.fnv(pixels)==row['frame_hash'],'native raw frame/hash mismatch')
        from PIL import Image
        with Image.open(path.parent/row['png']) as image:
            demand(image.size==(320,240) and native_helpers.rgb565(image)==pixels,'native PNG/raw reconstruction differs')
    return m,index,dict(path=str(path),sha256=core.digest(path))

def check_native(c,steps,index):
    b,e=c['begin'],c['end'];key=oracle_key(b['scene'],b['preset'],b['palette'],b['seed'],steps)
    demand(key in index,'no exact native oracle for final App step')
    for field in ('frame_hash','state_hash'):demand(e[field]==index[key][field],'native/target '+field+' mismatch')

def rank(values,fraction):return sorted(values)[max(0,math.ceil(len(values)*fraction)-1)]
def summary(samples):
    intervals=[s['interval_us'] for s in samples]
    return dict(samples=len(samples),interval_p50_us=rank(intervals,.5),interval_p95_us=rank(intervals,.95),
        interval_p99_us=rank(intervals,.99),interval_max_us=max(intervals),
        median_fps=1000000/rank(intervals,.5),average_fps=1000000*len(intervals)/sum(intervals),
        peak_fps=1000000/min(intervals),passes_12fps=sum(n<=83333 for n in intervals),passes_28fps=sum(n<=35714 for n in intervals),
        min_heap_free=min(s['heap_free'] for s in samples),min_largest_block=min(s['largest_block'] for s in samples),
        supplied_simulation_steps=sum(s['steps'] for s in samples),
        **{field+'_'+label:fun([s[field] for s in samples]) for field in PHASES for label,fun in
           (('p50',lambda v:rank(v,.5)),('p95',lambda v:rank(v,.95)),('p99',lambda v:rank(v,.99)),('max',max))})
