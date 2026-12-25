"""Offline guards for the reviewed admission-only resident command; no UART."""
from pathlib import Path
import importlib.util
import hashlib
import json
import math
import re
import sys

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
BASE=HERE.parent/'amber003-physical-001'
spec=importlib.util.spec_from_file_location('async_admission_base_guards',BASE/'amber_rig.py')
base=importlib.util.module_from_spec(spec);sys.modules[spec.name]=base;spec.loader.exec_module(base)
core=base.core;digest=core.digest;atomic_json=base.atomic_json
MAC='b8:bb:11:82:b2:24'
ENV='cyd-serial-ota-async-admission'
PHASES=('before-release','released','back-allocated','engine-started','job-promoted','engine-stopped','back-freed','idle-grace','restored')
STATUS=base.STATUS_TYPES
SCALARS=('scene','preset','model','palette','seed','x','y','horizon_override_row','paused','hud','compute','parallel','transport',
         'strip_rows','cap_fps','damage','prepare_before_wait','batch_updates','bench_steps')
MODEL={'default':0,'q15':0,'float':1,'maccormack':0,'first-order':2}

def demand(value,message):
    if not value:raise ValueError(message)

def load_package(path):
    p=core.load_package(path);m=json.loads((Path(p['path'])/'manifest.json').read_text())
    demand(p['source_dirty'] is False,'clean new admission image required')
    build=m.get('build',{})
    demand(build.get('environment')==ENV,'new admission environment required')
    for flag in ('-DVISIONS_ASYNC_ADMISSION_EXPERIMENT=1','-DDOUBLE_INDEX_FREERTOS=1','-DVISIONS_STORMGLASS_LMN_EXPERIMENT=1','-DVISIONS_AMBER003_EXPERIMENT=1','-DVISIONS_AMBER003_BOOT_SELF_TEST=1'):
        demand(flag in build.get('resolved_build_flags',[]),'missing admission flag '+flag)
    demand(build.get('optimization')=='O3' and build.get('dependency_optimization')=='O2','appO3/dependencyO2 required')
    demand(p['source_tree_sha256']!='501db7c670e64a313c1cf9c655aed040c8476057d8e8e08def924d14530c6a48','D37 is not the admission image')
    image=(Path(p['path'])/'firmware/firmware.bin').read_bytes()
    demand(image[:1]==b'\xe9' and marker(p).encode() in image,'ESP image/full embedded marker mismatch')
    return p

def marker(p):return f"VISIONS_BUILD:{p['source_commit'][:12]}:clean:{p['source_tree_sha256']}"

def identity(bundle,p,healthy=True):
    demand(set(bundle)==STATUS,'complete four-record status required')
    rows=list(bundle.values());rid=bundle['status'].get('request_id')
    demand(type(rid) is int and rid>0 and all(r.get('request_id')==rid for r in rows),'uncorrelated quartet')
    s,o=bundle['status'],bundle['ota_status']
    fields=dict(mac=MAC,board='ESP32-2432S028R-ILI9341',chip='ESP32-D0WD-V3',cores=2,cpu_mhz=240,lcd_hz=40000000,
                flash_hz=40000000,flash_bytes=4194304,psram_bytes=0,width=320,height=240,rotation=5,source_dirty=False)
    for k,v in fields.items():demand(type(s.get(k)) is type(v) and s[k]==v,'board/status mismatch '+k)
    demand(s.get('source')==p['source_commit'][:12] and s.get('build_identity')==marker(p),'full live source marker mismatch')
    demand(o.get('source_commit')==p['source_commit'] and o.get('source_tree_sha256')==p['source_tree_sha256'],'live source/tree mismatch')
    demand(o.get('image_state')==2 and o.get('state_result')==0 and o.get('qualification_reject') is False,'normal VALID required')
    running,selected,inactive=(o.get(k) for k in ('running_offset','selected_offset','inactive_offset'))
    demand(running==selected and {running,inactive}=={0x10000,0x190000} and o.get('slot_bytes')==1572864,'slot selection/layout mismatch')
    if healthy:demand(s.get('ready') is True and s.get('failure')=='' and s.get('touch_ready') is True,'healthy/touch-ready application required')
    if healthy:
        demand(s.get('model') in MODEL,'unknown numerical model')
        for key in ('x','y'):demand(type(s.get(key)) in (int,float) and math.isfinite(s[key]) and 0<=s[key]<=1,'invalid public parameter')
    demand(bundle['resource_status'].get('scene')==s.get('scene'),'resource scene mismatch')
    for k in ('step','heap_free','heap_min','largest_block','loop_stack_hwm_bytes','worker_stack_hwm_bytes','telemetry_drops','input_drops'):
        demand(type(s.get(k)) is int and s[k]>=0,'unsigned status field missing '+k)
    demand(s['heap_free']>0 and s['largest_block']>0 and s['loop_stack_hwm_bytes']>0,'invalid heap/stack observation')
    return s

def preserve(before,after):
    for key in SCALARS:demand(type(after.get(key)) is type(before.get(key)) and after[key]==before[key],'scalar changed '+key)
    for key in ('x','y'):
        if before[key]==after[key]==0:demand(math.copysign(1,before[key])==math.copysign(1,after[key]),'signed zero changed')
    for k in ('telemetry_drops','input_drops'):demand(after[k]==before[k],'loss counter changed '+k)

def resource(row):
    demand(row.get('phase') in PHASES,'unknown resource phase')
    for k in ('free_internal8','largest_internal8','minimum_internal8','owner_stack_hwm_bytes','rx_pending_bytes'):
        demand(type(row.get(k)) is int and row[k]>=0,'bad resource field '+k)
    demand(0<row['largest_internal8']<=row['free_internal8'] and row['minimum_internal8']<=row['free_internal8'] and row['owner_stack_hwm_bytes']>0,'invalid resource bounds')
    demand(row['rx_pending_bytes']==0 and row.get('rtos_reclamation')=='not-proven','pending RX/reclamation overclaim')

def probe(rows,p,before):
    demand(before.get('paused') is True and before.get('hud') is False and before.get('cap_fps')==30,'paused/HUDoff/cap30 baseline required')
    demand(rows and all(r.get('request_id')==rows[0].get('request_id') for r in rows),'uncorrelated probe')
    if len(rows)==1 and rows[0].get('type')=='async_probe_reject':
        demand(rows[0].get('reason') in ('application-not-idle-ready','normal-selected-VALID-first-frame-required'),'unknown rejection')
        return dict(classification='REJECTED_BEFORE_BEGIN',pass_admission=False,closure=True)
    demand(rows[0].get('type')=='async_probe_begin','missing probe begin')
    beg=rows[0];ends=[r for r in rows if r.get('type')=='async_probe_end']
    demand(len(ends)==1,'missing/duplicate probe end');end=ends[0];position=rows.index(end)
    phases=rows[1:position];quartet=rows[position+1:]
    demand(all(r.get('type')=='async_probe_resource' for r in phases),'unexpected probe event')
    demand(len(quartet)==4 and {r.get('type') for r in quartet}==STATUS,'complete post-end quartet required')
    bundle={r['type']:r for r in quartet};post=identity(bundle,p,healthy=end.get('restored') is True or end.get('released') is False)
    demand(beg.get('source')==p['source_commit'][:12] and beg.get('build_identity')==marker(p),'begin full marker mismatch')
    expected=dict(scope='admission-lifecycle-no-display-no-FPS',scene=before['scene'],prior_step=before['step'],
        primary_bytes=101376,back_request_bytes=76800,engine_static_bytes=4,driver_static_bytes=64,control_request_bytes=2272,
        control_alignment=8,producer_stack_request_bytes=8192,tcb_api_bytes=344,producer_core=0,owner_core=1,contexts=3,strategy='batched-final-only',hash_audit=False)
    for k,v in expected.items():demand(type(beg.get(k)) is type(v) and beg[k]==v,'begin contract mismatch '+k)
    names=[r.get('phase') for r in phases]
    demand(names==sorted(set(names),key=PHASES.index),'duplicate/out-of-order phase')
    for r in phases:resource(r)
    demand(end.get('prepared_not_displayed') is True and end.get('rtos_reclamation')=='not-proven','async-display/reclamation overclaim')
    demand(end.get('history')=='restart-frame0-force-horizon-refresh' and end.get('job_counter_scope')=='after-joined-stop-or-pre-stop-quarantine','restore/job scope mismatch')
    for k in ('pass','released','back_allocated','started','submitted','stopped','restored','arena_quarantined','telemetry_ok','job_info_valid'):
        demand(type(end.get(k)) is bool,'missing boolean '+k)
    for k in ('accepted_jobs','completed_jobs','completed_contexts','promoted_jobs','front_sequence','prepared_frame','producer_stack_hwm_bytes','sync_errors','telemetry_drops_before','telemetry_drops_end','rx_pending_bytes','prior_step','restored_step','saved_model_enum','preset','palette','seed'):
        demand(type(end.get(k)) is int and end[k]>=0,'missing unsigned end '+k)
    demand(end['rx_pending_bytes']==0 and end['telemetry_drops_before']==end['telemetry_drops_end']==before['telemetry_drops'],'pending RX/telemetry loss')
    if end['restored']:
        demand(end['released'] and end['stopped'] and not end['arena_quarantined'],'restore without safe stopped ownership')
        preserve(before,post);demand(post['step']==end.get('restored_step')==0,'explicit frame0 restore missing')
        for key in ('scene','preset','palette','seed','horizon_override_row'):demand(end.get(key)==before[key],'saved scalar mismatch '+key)
        demand(end.get('saved_model_enum')==MODEL[before['model']] and end.get('saved_paused') is before['paused'] and end.get('saved_hud') is before['hud'],'saved model/pause/HUD mismatch')
        demand(end.get('prior_step')==before['step'],'saved prior step differs')
        for key in ('x','y'):demand(type(end.get(key)) is float and abs(end[key]-before[key])<=.0000056,'saved parameter differs beyond UART precision')
    elif not end['released']:
        preserve(before,post);demand(post['step']==before['step'],'not-released app step changed')
    else:
        demand(post.get('ready') is False,'failed restore/quarantine must disable normal application')
    if end['pass']:
        demand(names==list(PHASES),'all nine phases required')
        demand(all(end[k] for k in ('released','back_allocated','started','submitted','stopped','restored','telemetry_ok','job_info_valid')) and not end['arena_quarantined'],'positive lifecycle flags invalid')
        demand(end.get('outcome')=='completed' and [end[k] for k in ('accepted_jobs','completed_jobs','completed_contexts','promoted_jobs','front_sequence','prepared_frame','sync_errors')]==[1,1,3,1,1,3,0] and end['producer_stack_hwm_bytes']>0,'positive job counters invalid')
        kind='ADMISSION_PASS'
    else:
        kind='NEGATIVE_RESTORED' if end['restored'] else 'NEGATIVE_QUARANTINED' if end['arena_quarantined'] else 'NEGATIVE_NOT_RELEASED'
        if end['arena_quarantined']:demand(not end['stopped'] and not end['restored'] and not any(n in names for n in ('engine-stopped','back-freed','restored')),'quarantine freed/restored storage')
    return dict(classification=kind,pass_admission=end['pass'],closure=True,begin=beg,resources=phases,end=end,post_status=bundle,
        scalar_scope='All public scalar fields; x/y pre/post at five decimals, saved end at six decimals, not raw float bits',
        pixel_scope='No physical restored frame0 hash, LCD GRAM or optical proof')

def complete(command,rows):
    if command!='asyncprobe 1':return len(rows)==4 and {r.get('type') for r in rows}==STATUS
    return (len(rows)==1 and rows[0].get('type')=='async_probe_reject') or (
        len(rows)>=6 and len([r for r in rows if r.get('type')=='async_probe_end'])==1 and {r.get('type') for r in rows[-4:]}==STATUS)

def resource_trend(settled):
    """Stop on either monotonic total loss or monotonic fragmentation evidence."""
    if len(settled)<3:return []
    tail=settled[-3:]
    return [name for column,name in enumerate(('heap_free_progressive_loss','largest_block_progressive_loss'))
        if all(tail[i][column]>tail[i+1][column] for i in range(2))]

def equal_saved(saved,derived,label):
    # Canonical JSON preserves numeric types and signed zero unlike dict equality.
    demand(json.dumps(saved,sort_keys=True,separators=(',',':'),allow_nan=False)==
        json.dumps(derived,sort_keys=True,separators=(',',':'),allow_nan=False),'saved/raw derived mismatch '+label)

def read_raw(path):
    transactions=[];pending=bytearray();last=-1
    for row in (json.loads(line) for line in Path(path).read_text(encoding='ascii').splitlines()):
        demand(type(row.get('t_ns')) is int and row['t_ns']>=last,'raw timestamps regress')
        last=row['t_ns'];wire=bytes.fromhex(row['hex'])
        if row['direction']=='tx':
            demand(not pending.strip() and (not transactions or complete(transactions[-1]['command'],transactions[-1]['rows'])),'TX before complete closure')
            match=re.fullmatch(rb'@([1-9][0-9]*) ([ -~]+)\n',wire);demand(match is not None,'malformed raw TX')
            rid=int(match[1]);command=match[2].decode()
            demand(command in ('status','pause 1','hud 0','cap 30','asyncprobe 1'),'unplanned UART command')
            demand(all(t['request_id']!=rid for t in transactions),'reused request ID')
            transactions.append(dict(request_id=rid,command=command,rows=[],tx_ns=last,last_rx_ns=last));continue
        demand(row['direction']=='rx' and transactions,'unexpected raw RX');pending.extend(wire)
        while b'\n' in pending:
            line,_,tail=pending.partition(b'\n');pending[:]=tail
            if not line.strip():continue
            event=json.loads(line);demand(isinstance(event,dict) and event.get('request_id')==transactions[-1]['request_id'],'uncorrelated/non-object RX')
            transactions[-1]['rows'].append(event);transactions[-1]['last_rx_ns']=last
    demand(not pending.strip() and transactions and complete(transactions[-1]['command'],transactions[-1]['rows']),'incomplete raw closure')
    return transactions

def audit(data,p,raw):
    demand(data.get('rig_package')==p and data.get('requested_repeats') in (1,3,10),'package/repeat mismatch')
    saved=data['transactions'];demand(len(raw)==len(saved),'transaction count mismatch')
    demand([t['command'] for t in raw[:4]]==['status','pause 1','hud 0','cap 30'],'paused configuration sequence missing')
    current=None;judgements=[];await_idle=False;previous_probe=None;settled=[];resource_stop_reasons=[]
    for index,(tx,record) in enumerate(zip(raw,saved)):
        demand((tx['request_id'],tx['command'],tx['rows'])==(record['request_id'],record['command'],record['rows']),'saved/raw body/order mismatch')
        if tx['command']=='asyncprobe 1':
            demand(current is not None and not await_idle,'probe before complete settled status')
            judgement=probe(tx['rows'],p,current);judgements.append(judgement);previous_probe=tx
            if judgement['pass_admission']:current=judgement['post_status']['status'];await_idle=True
            else:demand(index==len(raw)-1,'UART after negative/uncertain probe')
        else:
            if index>=4:demand(await_idle and tx['command']=='status','unplanned UART outside probe closure')
            demand(len(tx['rows'])==4 and {r.get('type') for r in tx['rows']}==STATUS,'status quartet invalid')
            bundle={r['type']:r for r in tx['rows']};post=identity(bundle,p)
            if index==0:equal_saved(data.get('initial_status'),bundle,'initial_status')
            if index==3:equal_saved(data.get('configured_status'),bundle,'configured_status')
            if current is not None:
                wanted=dict(current)
                if tx['command']!='status':
                    key,value={'pause 1':('paused',True),'hud 0':('hud',False),'cap 30':('cap_fps',30)}[tx['command']]
                    wanted[key]=value
                preserve(wanted,post)
            if await_idle:
                demand(tx['command']=='status' and tx['tx_ns']-previous_probe['last_rx_ns']>=1000000000,'one-second idle status barrier missing')
                demand(post['step']==0,'paused restored frame advanced');await_idle=False
                settled.append((post['heap_free'],post['largest_block']))
                resource_stop_reasons=resource_trend(settled)
                if resource_stop_reasons:demand(index==len(raw)-1,'continued after monotonic resource loss')
            current=post
    demand(judgements and not await_idle,'missing probe/final settled status')
    equal_saved(data.get('probes'),judgements,'probes')
    equal_saved(data.get('resource_stop_reasons',[]),resource_stop_reasons,'resource_stop_reasons')
    positive=sum(j['pass_admission'] for j in judgements)
    demand(len(judgements)<=data['requested_repeats'],'too many probes')
    outcome='STOPPED_RESOURCE_TREND' if resource_stop_reasons else 'ADMISSION_PASS' if positive==len(judgements)==data['requested_repeats'] else 'NEGATIVE_CLOSED'
    return dict(outcome=outcome,probes=len(judgements),positive_probes=positive,judgements=judgements,
        resource_stop_reasons=resource_stop_reasons,
        scope='Heap/task admission and public scalar frame0 restore only; no physical pixel/hash/FPS/optical/endurance proof')

def link_class():
    legacy=core.load_legacy()
    class StrictLink(legacy.Link):
        def pump(self):
            wire=self.port.read(512)
            if wire:self.log('rx',wire);self.buffer.extend(wire)
            while b'\n' in self.buffer:
                line,_,tail=self.buffer.partition(b'\n');self.buffer[:]=tail
                if not line.strip():continue
                event=json.loads(line);demand(isinstance(event,dict),'non-object/malformed UART');self.records.append(event)
        def send(self,rid,command):
            wire=f'@{rid} {command}\n'.encode('ascii');self.log('tx',wire)
            demand(self.port.write(wire)==len(wire),'short UART write; no retry');self.port.flush()
    return StrictLink
