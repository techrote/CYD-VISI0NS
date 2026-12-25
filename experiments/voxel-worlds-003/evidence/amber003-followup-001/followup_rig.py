"""Fixed same-image Amber studies; pinned prior guards, no UART on import."""
from pathlib import Path
import hashlib
import importlib.util
import json
import re
import sys

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
lineage=json.loads((HERE/'source-lineage.json').read_text(encoding='utf-8'))
for relative,expected in lineage['base_inputs_sha256'].items():
    if hashlib.sha256((ROOT/relative).read_bytes()).hexdigest()!=expected:
        raise ValueError('frozen follow-up guard input changed: '+relative)
spec=importlib.util.spec_from_file_location('amber_followup_frozen_guards',HERE.parent/'amber003-physical-001/amber_rig.py')
base=importlib.util.module_from_spec(spec);sys.modules[spec.name]=base;spec.loader.exec_module(base)
core=base.core;native_helpers=base.native_helpers
load_package=base.load_package;atomic_json=base.atomic_json;identity=base.identity
status_rows=base.status_rows;raw_uart=base.raw_uart;check_native=base.check_native
oracle_key=base.oracle_key;summary=base.summary;demand=base.demand
PHASES=base.PHASES;STATUS_TYPES=base.STATUS_TYPES;HEX64=base.HEX64
SCENES=base.SCENES;PRESETS=(0,1,2);BENCH_STEPS=(1,4);SEED=0x414d4252
STUDIES=('cache-to-math','worker-compute')
KEYS=('study','arm','scene','preset','palette','transport','parallel','compute','pipeline','param_x','param_y',
      'horizon_row','prepare_before_wait','batch_updates','bench_steps','cap_fps','repeat')


def plan(profile='fixed'):
    demand(profile=='fixed','follow-up supports fixed supplied work only');cases=[]
    for study in STUDIES:
        for preset in PRESETS:
            for n in BENCH_STEPS:
                repeats={'reference':0,'candidate':0}
                for slot,arm in enumerate(('reference','candidate','candidate','reference')):
                    if study=='cache-to-math':scene='amber003-cache' if arm=='reference' else 'amber003-math';compute=0
                    else:scene='amber003-worker';compute=int(arm=='candidate')
                    cases.append(dict(study=study,arm=arm,scene=scene,preset=preset,palette=1,
                        transport='window',parallel=1,compute=compute,pipeline=16,param_x=.5,param_y=.5,
                        horizon_row=-1,prepare_before_wait=True,batch_updates=True,bench_steps=n,cap_fps=0,
                        repeat=repeats[arm],abba_slot=slot,ordinal=len(cases)))
                    repeats[arm]+=1
    return cases


def configuration_commands(case):
    return ['cap 0','batch 1','benchsteps '+str(case['bench_steps']),'scene '+case['scene'],
            'preset '+str(case['preset']),'compute '+str(case['compute']),'palette 1']


def configured(bundle,package,case):
    expected=dict(scene=case['scene'],preset=case['preset'],palette=case['palette'],model='default',transport='window',
        parallel=bool(case['parallel']),compute=bool(case['compute']),strip_rows=16,x=.5,y=.5,horizon_override_row=-1,
        prepare_before_wait=True,hud=False,damage=False,paused=False,cap_fps=0)
    identity(bundle,package,True,case['bench_steps'],expected)
    demand(bundle['status'].get('seed')==SEED,'follow-up default seed differs')
    demand(bundle['resource_status'].get('compute_supported') is (case['scene']=='amber003-worker'),
           'untruthful follow-up update capability')


def cohort(c,package,profile='fixed'):
    demand(profile=='fixed','follow-up supports fixed supplied work only')
    case,beg,end,samples=(c[k] for k in ('case','begin','end','samples'))
    configured(c['configured_status'],package,case)
    demand((beg.get('type'),end.get('type'))==('bench_begin','bench_end'),'wrong timed boundary types')
    rid=beg.get('request_id');demand(type(rid) is int and rid>0 and end.get('request_id')==rid,'bad timed request ID')
    expected=dict(scene=case['scene'],preset=case['preset'],palette=case['palette'],seed=case['seed'],model='default',
        source=package['source_commit'][:12],samples=96,warmup=30,x=.5,y=.5,horizon_override_row=-1,
        hud=False,damage=False,cap_fps=0,strip_rows=16,parallel=bool(case['parallel']),compute=bool(case['compute']),
        transport='window',prepare_before_wait=True,batch_updates=True,bench_steps=case['bench_steps'])
    for k,v in expected.items():demand(type(beg.get(k)) is type(v) and beg[k]==v,'begin context mismatch: '+k)
    demand(len(samples)==96 and end.get('samples')==96,'incomplete 96-present window')
    demand(end.get('external_commands')==0 and end.get('telemetry_drops')==case['telemetry_drops_baseline'],'commands/telemetry loss')
    demand(end.get('frame_hash_scope')=='post-window-software-raster','unsupported software hash scope')
    for field in ('frame_hash','state_hash'):demand(isinstance(end.get(field),str) and HEX64.fullmatch(end[field]),'missing/bad '+field)
    for i,s in enumerate(samples):
        demand(s.get('request_id')==rid and s.get('i')==i,'missing/duplicate/unordered sample')
        for field in PHASES+('interval_us','heap_free','largest_block','steps'):
            demand(type(s.get(field)) is int and s[field]>=0,'invalid/missing sample '+field)
        demand(s['interval_us']>0 and s['heap_free']>0 and s['largest_block']>0,'nonpositive interval/memory')
        demand(s.get('generated_pixels')==76800 and s.get('transmitted_pixels')==76800 and s.get('submissions')==15 and s.get('skipped_tiles')==0,'not native full-frame rows16')
        demand(s['steps']==case['bench_steps'],'sample supplied steps mismatch')
    demand(end.get('batch_updates') is True and end.get('bench_steps')==case['bench_steps'],'end mode/steps mismatch')
    configured(c['post_status'],package,case)
    demand(c['post_status']['status']['request_id']==rid and c['post_status']['status']['step']==end.get('app_step_end'),'post-end step/request mismatch')
    demand(c['post_status']['status']['worker_stack_hwm_bytes']>0,'worker stack observation missing')
    demand(beg.get('simulation')==('one-fixed-step-per-present' if case['bench_steps']==1 else 'fixed-steps-per-present'),'simulation contract mismatch')
    demand(beg.get('steps_per_present')==end.get('steps_per_present')==case['bench_steps'],'steps_per_present differs')
    demand(end.get('app_step_end')==126*case['bench_steps'],'fixed final App step differs')
    return end['app_step_end']


def validate_native_coverage(manifest,index):
    demand(manifest.get('profile')=='fixed','fresh fixed follow-up native manifest required')
    wanted={oracle_key(scene,preset,1,SEED,126*n) for scene in SCENES for preset in PRESETS for n in BENCH_STEPS}
    demand(set(index)==wanted and len(manifest.get('records',[]))==24,'exact 24-key follow-up native coverage required')
    for preset in PRESETS:
        for n in BENCH_STEPS:
            rows=[index[oracle_key(scene,preset,1,SEED,126*n)] for scene in SCENES]
            demand(len({(r['seed'],r['frame_hash'],r['state_hash']) for r in rows})==1,
                   'four aliases differ at same preset/native endpoint')
            for row in rows:
                demand(row.get('arena_bytes')==101376 and row.get('compute_modes_match')==[0,1],
                       'native arena/compute parity missing')


def native_manifest(path,package):
    manifest,index,record=base.native_manifest(path,package)
    validate_native_coverage(manifest,index)
    return manifest,index,record
