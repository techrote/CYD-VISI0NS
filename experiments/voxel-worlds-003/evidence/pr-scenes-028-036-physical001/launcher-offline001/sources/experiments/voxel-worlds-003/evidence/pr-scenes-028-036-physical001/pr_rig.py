"""New clean 72-preset fixed-work/ordinary-cadence lane; imports never use UART."""
from pathlib import Path
import importlib.util,json,sys

HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[3]
OLD=HERE.parent/'voxel-update-batch-physical-001'
spec=importlib.util.spec_from_file_location('pr_scenes_frozen_batch_contract',OLD/'batch_rig.py')
old=importlib.util.module_from_spec(spec);sys.modules[spec.name]=old;spec.loader.exec_module(old)
core=old.core;native_helpers=old.native_helpers;demand=old.demand;atomic_json=old.atomic_json
digest=core.digest;STATUS_TYPES=old.STATUS_TYPES;PHASES=old.PHASES
HEX64=old.HEX64
native_manifest=old.native_manifest;oracle_key=old.oracle_key;check_native=old.check_native;summary=old.summary
ENV='cyd-serial-ota-pr-scenes-028-036';MAC='b8:bb:11:82:b2:24'
CATALOG=json.loads((HERE/'catalog.json').read_text(encoding='utf-8'))
KEYS=('scene','preset','palette','seed','transport','parallel','compute','pipeline','param_x','param_y','horizon_row','prepare_before_wait','batch_updates','bench_steps','cap_fps','repeat','ordinal')
GLOBALS=(('prepare 1',{'prepare_before_wait':True}),('hud 0',{'hud':False}),('damage 0',{'damage':False}),
 ('transport window',{'transport':'window'}),('pipeline 16',{'strip_rows':16}),('parallel 1',{'parallel':True}),
 ('compute 1',{'compute':True}),('pause 0',{'paused':False}),('horizon auto',{'horizon_override_row':-1}),
 ('params 0.500000 0.500000',{'x':.5,'y':.5}),('batch 0',{'batch_updates':False}),('benchsteps 1',{'bench_steps':1}))

def equal_saved(a,b,label):
 demand(json.dumps(a,sort_keys=True,separators=(',',':'),allow_nan=False)==json.dumps(b,sort_keys=True,separators=(',',':'),allow_nan=False),'saved/raw derived mismatch '+label)

def protocol(profile):
 demand(profile in ('smoke','fixed','trace'),'unknown profile');return 'trace' if profile=='trace' else 'fixed'

def marker(p):return f"VISIONS_BUILD:{p['source_commit'][:12]}:clean:{p['source_tree_sha256']}"

def load_package(path):
 p=core.load_package(path);m=json.loads((Path(p['path'])/'manifest.json').read_text());b=m.get('build',{})
 demand(p['source_dirty'] is False and b.get('environment')==ENV,'new clean PR-scene environment required')
 for flag in ('-DVISIONS_PR_SCENES_028_036=1','-DVISIONS_STORMGLASS_LMN_EXPERIMENT=1','-DVISIONS_AMBER003_EXPERIMENT=1','-DVISIONS_AMBER003_BOOT_SELF_TEST=1'):
  demand(flag in b.get('resolved_build_flags',[]),'missing PR-scene flag '+flag)
 demand(not any(flag in b.get('resolved_build_flags',[]) for flag in ('-DVISIONS_ASYNC_ADMISSION_EXPERIMENT=1','-DVISIONS_ASYNC_DISPLAY_EXPERIMENT=1')),'private async environments excluded')
 demand(b.get('optimization')=='O3' and b.get('dependency_optimization')=='O2','appO3/dependencyO2 required')
 image=(Path(p['path'])/'firmware/firmware.bin').read_bytes();demand(image[:1]==b'\xe9' and marker(p).encode() in image,'image/full marker mismatch')
 return p

def plan(profile,repeats=1):
 protocol(profile);demand(type(repeats) is int and 1<=repeats<=3,'repeat count must be1..3')
 entries=CATALOG['presets'][:1] if profile=='smoke' else CATALOG['presets']
 demand(len(CATALOG['presets'])==72 and len({(x['scene'],x['preset']) for x in CATALOG['presets']})==72,'complete72 catalog required')
 return [dict(**entry,transport='window',parallel=1,compute=1,pipeline=16,param_x=.5,param_y=.5,horizon_row=-1,
     prepare_before_wait=True,batch_updates=False,bench_steps=1,cap_fps=30 if profile=='trace' else 0,repeat=r,ordinal=r*len(entries)+i)
     for r in range(repeats) for i,entry in enumerate(entries)]

def identity(bundle,p,mode=None,steps=None,expected=None):
 old.identity(bundle,p,mode,steps,expected=expected)
 s=bundle['status'];demand(type(s.get('arena_capacity')) is int and s['arena_capacity']>=101376 and s.get('strip_bytes')==20480,'arena/strip budget mismatch')
 demand(bundle['resource_status'].get('benchmark_static_bytes')==11776,'Sample budget mismatch')

def configured(bundle,p,case):
 expected=dict(scene=case['scene'],preset=case['preset'],palette=case['palette'],seed=case['seed'],model='default',transport='window',
  parallel=True,compute=True,strip_rows=16,x=.5,y=.5,horizon_override_row=-1,prepare_before_wait=True,batch_updates=False,
  bench_steps=1,hud=False,damage=False,paused=False,cap_fps=case['cap_fps'])
 identity(bundle,p,expected=expected);s=bundle['status']
 demand(type(s.get('arena_used')) is int and 0<s['arena_used']<=case['arena_bytes'],'scene arena exceeds catalog bound')

def status_rows(rows,rid):return old.status_rows(rows,rid)
def raw_uart(path,profile):return old.raw_uart(path,protocol(profile))

def link_class():
 legacy=core.load_legacy()
 class StrictLink(legacy.Link):
  def send(self,rid,command):
   wire=f'@{rid} {command}\n'.encode('ascii');self.log('tx',wire)
   demand(self.port.write(wire)==len(wire),'short UART write; no retry');self.port.flush()
  def pump(self):
   wire=self.port.read(512)
   if wire:self.log('rx',wire);self.buffer.extend(wire)
   while b'\n' in self.buffer:
    line,_,tail=self.buffer.partition(b'\n');self.buffer[:]=tail
    if not line.strip():continue
    event=json.loads(line);demand(isinstance(event,dict),'nonobject UART');self.records.append(event)
  def status_bundle(self,rid,command='status'):
   start=len(self.records);self.send(rid,command)
   def done(records):
    rows=records[start:];demand(len(rows)<=4 and all(r.get('type') in STATUS_TYPES and r.get('request_id')==rid for r in rows),'noisy/uncorrelated status')
    if len(rows)==4:status_rows(rows,rid);return {r['type']:r for r in rows}
   result=self.wait(done,30,'complete correlated status');demand(not self.buffer,'partial UART after status');return result
 return StrictLink

# Copied strict cohort contract from frozen batch rig; only preset and sample-index typing adapted.
def _cohort_core(c,package,profile):
    case,beg,end,samples=(c[k] for k in ('case','begin','end','samples'));configured(c['configured_status'],package,case)
    demand((beg.get('type'),end.get('type'))==(('bench_begin','bench_end') if profile=='fixed' else ('trace_begin','trace_end')),'wrong timed boundary types')
    rid=beg.get('request_id');demand(type(rid) is int and rid>0 and end.get('request_id')==rid,'bad timed request ID')
    expected=dict(scene=case['scene'],preset=case['preset'],palette=case['palette'],seed=case['seed'],model='default',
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
        for field in PHASES+('i','interval_us','heap_free','largest_block','steps'):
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

def cohort(c,p,profile):
 steps=_cohort_core(c,p,protocol(profile))
 for field in ('telemetry_drops','input_drops'):
  demand(c['post_status']['status'][field]==c['configured_status']['status'][field],'loss counter changed '+field)
 return steps
