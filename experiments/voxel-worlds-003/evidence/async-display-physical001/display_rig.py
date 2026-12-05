"""Strict finite async-display replay. Imports and plans never open UART."""
from pathlib import Path
import importlib.util,json,re,sys
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[3]
_spec=importlib.util.spec_from_file_location('async_display_admission_guards',HERE.parent/'async-admission-physical001/admission_rig.py')
old=importlib.util.module_from_spec(_spec);sys.modules[_spec.name]=old;_spec.loader.exec_module(old)
base=old.base;core=old.core;digest=old.digest;atomic_json=old.atomic_json
demand=old.demand;equal_saved=old.equal_saved;preserve=old.preserve;marker=old.marker
MAC=old.MAC;ENV='cyd-serial-ota-async-display';STATUS=old.STATUS
PHASES=('before-release','released','back-allocated','engine-started','demo-complete','engine-stopped','back-freed','idle-grace','restored')
KINDS={'async_display_begin','async_display_resource','async_display_sample','async_display_end','async_display_reject'}|STATUS
TIMES=('queue_us','raster_us','advance_outside_present_us','submit_us','dma_wait_us','present_us','owner_cycle_us','owner_render_us','display_interval_us','transfer_ownership_us','completion_observed_us','prepare_us')
CONFIG=(('pause 1','paused',True),('hud 0','hud',False),('cap 30','cap_fps',30),('damage 0','damage',False),('pipeline 16','strip_rows',16),('prepare 1','prepare_before_wait',True))
def configuration(transport):return [*CONFIG,('transport '+transport,'transport',transport)]
def identity(bundle,p,healthy=True):
 s=old.identity(bundle,p,healthy)
 demand(type(s.get('arena_capacity')) is int and s['arena_capacity']>=101376 and s.get('strip_bytes')==20480,'primary/strip byte budget differs')
 demand(bundle['resource_status'].get('benchmark_static_bytes')==11776,'borrowed Sample byte budget differs')
 return s
def load_package(path):
 p=core.load_package(path);m=json.loads((Path(p['path'])/'manifest.json').read_text());b=m.get('build',{})
 demand(p['source_dirty'] is False,'clean new finite-display image required');demand(b.get('environment')==ENV,'finite-display environment required; old admission/D37 rejected')
 for f in ('-DVISIONS_ASYNC_DISPLAY_EXPERIMENT=1','-DDOUBLE_INDEX_FREERTOS=1','-DVISIONS_STORMGLASS_LMN_EXPERIMENT=1','-DVISIONS_AMBER003_EXPERIMENT=1','-DVISIONS_AMBER003_BOOT_SELF_TEST=1'):demand(f in b.get('resolved_build_flags',[]),'missing finite-display flag '+f)
 demand(b.get('optimization')=='O3' and b.get('dependency_optimization')=='O2','appO3/dependencyO2 required')
 demand(p['source_commit'] not in ('d37ada07f373afb637caaf85b8f28df4fee2aa23','3c8744f8eab50fea86a4654105c34ef2fd539aea'),'old pre-integration source')
 image=(Path(p['path'])/'firmware/firmware.bin').read_bytes();demand(image[:1]==b'\xe9' and marker(p).encode() in image,'image/full marker mismatch');return p
def plan(stage,transport):
 demand(stage in ('smoke','short','qualification') and transport in ('window','stream'),'stage/transport invalid')
 pairs={'smoke':[(1,1)],'short':[(8,1),(8,4)],'qualification':[(96,1),(96,4),(96,4),(96,1)]}[stage]
 return [dict(count=c,steps=n,transport=transport,ordinal=i,repeat=i//2 if stage=='qualification' else 0) for i,(c,n) in enumerate(pairs)]
def resource(r):
 demand(r.get('phase') in PHASES,'unknown resource phase')
 for k in ('free_internal8','largest_internal8','minimum_internal8','owner_stack_hwm_bytes','rx_pending_bytes'):demand(type(r.get(k)) is int and r[k]>=0,'bad resource '+k)
 demand(0<r['largest_internal8']<=r['free_internal8'] and r['minimum_internal8']<=r['free_internal8'] and r['owner_stack_hwm_bytes']>0,'resource/owner HWM bounds')
 demand(r['rx_pending_bytes']==0 and r.get('rtos_reclamation')=='not-proven','RX/reclamation mismatch')
def finite(rows,p,before,case):
 demand(before.get('paused') is True and before.get('hud') is False and before.get('cap_fps')==30,'paused/HUDoff/cap30 required')
 demand(rows and type(rows[0].get('request_id')) is int and rows[0]['request_id']>0 and all(r.get('request_id')==rows[0]['request_id'] for r in rows),'uncorrelated packet')
 if len(rows)==1 and rows[0].get('type')=='async_display_reject':
  demand(rows[0].get('reason') in ('application-not-idle-ready','normal-selected-VALID-first-frame-required'),'unknown rejection');return dict(classification='REJECTED_BEFORE_BEGIN',pass_finite=False,closure=True)
 demand(rows[0].get('type')=='async_display_begin','missing begin');begin=rows[0];ends=[r for r in rows if r.get('type')=='async_display_end'];demand(len(ends)==1,'one end required');end=ends[0];end_i=rows.index(end)
 quartet=rows[end_i+1:];demand(len(quartet)==4 and {r.get('type') for r in quartet}==STATUS,'post-end quartet required')
 body=rows[1:end_i];phases=[r for r in body if r.get('type')=='async_display_resource'];samples=[r for r in body if r.get('type')=='async_display_sample'];demand(body==phases+samples,'samples before complete resource/restore sequence')
 names=[r.get('phase') for r in phases];demand(all(n in PHASES for n in names) and names==sorted(set(names),key=PHASES.index),'phase duplicate/order')
 for r in phases:resource(r)
 count,n=case['count'],case['steps'];demand(1<=count<=128 and n in (1,4),'invalid case')
 expected=dict(scene='async-amber002',kernel='frozen-Engine002-current-M-not-Amber003',samples=count,warmup=0,contexts_per_job=n,private_seed=0x414d4252,preset=before['preset'],palette=before['palette'],horizon_override_row=before['horizon_override_row'],strip_rows=16,prepare_before_wait=True,raster='serial-owner-core1',producer_core=0,transport=case['transport'],sample_storage_bytes=11776,additional_sample_array=False,clock='esp_timer_get_time-us',interval_scope='owner-cycle;display-final-wait-interval-separate',phase_scope='overlapping;do-not-sum;no-projection-CPU-timer',revision_scope='per-job-fixed-controls')
 demand(begin.get('source')==p['source_commit'][:12] and begin.get('build_identity')==marker(p),'begin full source/tree mismatch')
 for k,v in expected.items():demand(type(begin.get(k)) is type(v) and begin[k]==v,'begin mismatch '+k)
 for k in ('x','y'):demand(type(begin.get(k)) is float and abs(begin[k]-before[k])<=.0000056,'copied parameter precision')
 for k in ('pass','released','back_allocated','started','stopped','restored','arena_quarantined','metadata_ok','observations_ok','job_info_valid','final_unshown_verified'):demand(type(end.get(k)) is bool,'end boolean '+k)
 for k in ('displayed','recorded','queued','contexts_per_job','accepted_jobs','completed_jobs','completed_contexts','promoted_jobs','sync_errors','producer_stack_hwm_bytes','last_displayed_sequence','last_displayed_frame','last_displayed_revision','final_prepared_sequence','final_prepared_frame','restored_step','telemetry_drops_before','telemetry_drops_end','rx_after_loan','rx_pending_bytes'):demand(type(end.get(k)) is int and end[k]>=0,'end unsigned '+k)
 demand(end['contexts_per_job']==n and len(samples)==end['recorded']<=end['displayed']<=count and end['queued']<=count,'count mismatch')
 demand(end.get('prepared_scope')=='last-promoted-front' and end.get('history')=='restart-frame0-force-horizon-refresh' and end.get('rtos_reclamation')=='not-proven','end scope')
 demand(end['rx_after_loan']==end['rx_pending_bytes']==0 and end['telemetry_drops_before']==end['telemetry_drops_end']==before['telemetry_drops'],'RX/telemetry loss')
 post={r['type']:r for r in quartet};after=identity(post,p,healthy=end['restored'] or not end['released'])
 if end['restored']:
  demand(end['released'] and end['stopped'] and not end['arena_quarantined'],'unsafe restore flags');preserve(before,after);demand(end.get('saved_scene')==before['scene'] and after['step']==end['restored_step']==0,'saved scene/frame0 mismatch')
 elif not end['released']:preserve(before,after);demand(after['step']==before['step'],'unreleased step changed')
 else:demand(after.get('ready') is False,'failed restore must disable app')
 for i,s in enumerate(samples):
  demand(s.get('i')==i and s.get('submitted_contexts')==n,'sample index/N')
  for k in (*TIMES,'presented_sequence','prepared_sequence','presented_frame','prepared_frame','presented_revision','prepared_revision','submitted_contexts','heap_free','largest_block','generated_pixels','transmitted_pixels','submissions'):demand(type(s.get(k)) is int and 0<=s[k]<=0xffffffff,'bad sample uint32 '+k)
  demand(type(s.get('prepared_valid')) is bool,'prepared validity missing');demand(s['presented_sequence']==s['presented_revision']==i and s['presented_frame']==i*n,'presented metadata')
  demand(s['generated_pixels']==s['transmitted_pixels']==76800 and s['submissions']==15,'not full native16-row frame');demand(0<s['largest_block']<=s['heap_free'],'sample heap')
  demand(s['owner_cycle_us']>0 and s['present_us']>0 and s['owner_cycle_us']==s['queue_us']+s['present_us']+s['advance_outside_present_us'],'owner timing partition')
  demand((i==0 and s['display_interval_us']==0) or (i>0 and s['display_interval_us']>0),'first/steady completion interval')
  if s['prepared_valid']:demand(s['prepared_sequence']==s['prepared_revision']==i+1 and s['prepared_frame']==(i+1)*n,'prepared metadata')
 if end['pass']:
  demand(names==list(PHASES),'all9resource phases required');demand(all(end[k] for k in ('released','back_allocated','started','stopped','restored','metadata_ok','observations_ok','job_info_valid','final_unshown_verified')) and not end['arena_quarantined'],'positive lifecycle')
  demand(end.get('outcome')=='completed' and end['displayed']==end['recorded']==end['queued']==count,'incomplete positive count')
  demand([end[k] for k in ('accepted_jobs','completed_jobs','completed_contexts','promoted_jobs','sync_errors')]==[count,count,count*n,count,0] and end['producer_stack_hwm_bytes']>0,'positive actor/HWM')
  demand(end['last_displayed_sequence']==end['last_displayed_revision']==count-1 and end['last_displayed_frame']==(count-1)*n and end['final_prepared_sequence']==count and end['final_prepared_frame']==count*n,'final display/unshown endpoint');demand(all(s['prepared_valid'] for s in samples),'positive unprepared sample');kind='FINITE_PASS'
 else:
  kind='NEGATIVE_RESTORED' if end['restored'] else 'NEGATIVE_QUARANTINED' if end['arena_quarantined'] else 'NEGATIVE_NOT_RELEASED'
  if end['arena_quarantined']:demand(not end['stopped'] and not end['restored'] and not any(k in names for k in ('engine-stopped','back-freed','restored')),'quarantine freed/restored storage')
 return dict(classification=kind,pass_finite=end['pass'],closure=True,begin=begin,resources=phases,samples=samples,end=end,post_status=post,scope='Private current-M counters/firmware timing, zero warmup; no target pixels/GRAM or cross-image speedup')

def complete(command,rows):
 if not command.startswith('asyncdisplay '):return len(rows)==4 and {r.get('type') for r in rows}==STATUS
 return (len(rows)==1 and rows[0].get('type')=='async_display_reject') or (len(rows)>=6 and sum(r.get('type')=='async_display_end' for r in rows)==1 and {r.get('type') for r in rows[-4:]}==STATUS)

def read_raw(path):
 transactions=[];pending=bytearray();last=-1
 for row in (json.loads(line) for line in Path(path).read_text(encoding='ascii').splitlines()):
  demand(type(row.get('t_ns')) is int and row['t_ns']>=last,'raw clock regresses');last=row['t_ns'];wire=bytes.fromhex(row['hex'])
  if row['direction']=='tx':
   demand(not pending.strip() and (not transactions or complete(transactions[-1]['command'],transactions[-1]['rows'])),'TX before loan/dump/end/quartet closure')
   match=re.fullmatch(rb'@([1-9][0-9]*) ([ -~]+)\n',wire);demand(match is not None,'malformed raw TX');rid=int(match[1]);command=match[2].decode()
   allowed={'status',*[c for c,_,_ in CONFIG],'transport window','transport stream'}
   demand(command in allowed or re.fullmatch(r'asyncdisplay (1|8|96) (1|4)',command),'unplanned finite TX')
   demand(rid<=0xffffffff and all(t['request_id']!=rid for t in transactions),'invalid/reused request ID');transactions.append(dict(request_id=rid,command=command,rows=[],tx_ns=last,last_rx_ns=last));continue
  demand(row['direction']=='rx' and transactions,'unexpected raw RX');pending.extend(wire)
  while b'\n' in pending:
   line,_,tail=pending.partition(b'\n');pending[:]=tail
   if not line.strip():continue
   event=json.loads(line);demand(isinstance(event,dict) and event.get('request_id')==transactions[-1]['request_id'],'uncorrelated/nonobject UART');transactions[-1]['rows'].append(event);transactions[-1]['last_rx_ns']=last
 demand(not pending.strip() and transactions and complete(transactions[-1]['command'],transactions[-1]['rows']),'incomplete raw closure');return transactions

def audit(data,p,raw):
 demand(data.get('rig_package')==p,'package differs');cases=plan(data['stage'],data['transport']);equal_saved(data.get('plan'),cases,'plan')
 commands=['status',*[c for c,_,_ in configuration(data['transport'])]];size=len(commands)
 demand([t['command'] for t in raw[:size]]==commands,'configuration order differs');demand(len(raw)==len(data['transactions']),'saved/raw transaction count differs')
 current=None;judgements=[];await_idle=False;last_finite=None;settled=[];reasons=[]
 for index,(tx,saved) in enumerate(zip(raw,data['transactions'])):
  equal_saved({k:tx[k] for k in ('request_id','command','rows')},saved,'transaction body/order')
  if tx['command'].startswith('asyncdisplay '):
   demand(index>=size and not await_idle and len(judgements)<len(cases),'unplanned finite command');case=cases[len(judgements)]
   demand(tx['command']==f"asyncdisplay {case['count']} {case['steps']}",'COUNT/N plan mismatch');checked=finite(tx['rows'],p,current,case);judgements.append(checked);last_finite=tx
   if checked['pass_finite']:current=checked['post_status']['status'];await_idle=True
   else:demand(index==len(raw)-1,'UART after finite negative/rejection')
  else:
   if index>=size:demand(await_idle and tx['command']=='status','unplanned status after configuration')
   demand(len(tx['rows'])==4 and {r.get('type') for r in tx['rows']}==STATUS,'status quartet invalid')
   bundle={r['type']:r for r in tx['rows']};post=identity(bundle,p)
   if current is not None:
    expected=dict(current)
    if index<size:_,key,value=configuration(data['transport'])[index-1];expected[key]=value
    preserve(expected,post)
   if index==0:equal_saved(data.get('initial_status'),bundle,'initial_status')
   if index==size-1:equal_saved(data.get('configured_status'),bundle,'configured_status')
   if await_idle:
    demand(tx['tx_ns']-last_finite['last_rx_ns']>=1000000000 and post['step']==0,'settled frame0/one-second barrier missing');await_idle=False
    settled.append((post['heap_free'],post['largest_block']));reasons=old.resource_trend(settled)
    if reasons:demand(index==len(raw)-1,'continued after resource loss')
   current=post
 demand(judgements and not await_idle,'missing finite/final settled closure');equal_saved(data.get('cohorts'),judgements,'cohorts');equal_saved(data.get('resource_stop_reasons',[]),reasons,'resource reasons')
 positive=sum(j['pass_finite'] for j in judgements);demand(positive<len(judgements) or reasons or len(judgements)==len(cases),'truncated successful plan')
 outcome='STOPPED_RESOURCE_TREND' if reasons else 'FINITE_PASS' if positive==len(judgements)==len(cases) else 'NEGATIVE_CLOSED'
 return dict(outcome=outcome,cohorts=len(judgements),positive_cohorts=positive,judgements=judgements,resource_stop_reasons=reasons,total_presents=sum(j.get('end',{}).get('displayed',0) for j in judgements),total_recorded_cycles=sum(len(j.get('samples',[])) for j in judgements),total_display_intervals=sum(max(0,len(j.get('samples',[]))-1) for j in judgements),scope='Private Engine002/current-M finite zero-warmup; reported displays/recorded cycles; no target pixels/GRAM or D37/Amber003 FPS improvement claim')

link_class=old.link_class
