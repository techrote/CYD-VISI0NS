"""Strict closed72-preset/raw/native audit. No UART or evidence mutation."""
from pathlib import Path
import argparse,csv,json
import pr_rig as rig

def command_changes(command):
 parts=command.split();name=parts[0]
 fields={'prepare':'prepare_before_wait','hud':'hud','cap':'cap_fps','damage':'damage','transport':'transport','pipeline':'strip_rows','parallel':'parallel','compute':'compute','pause':'paused','batch':'batch_updates','benchsteps':'bench_steps','palette':'palette','preset':'preset'}
 if name in fields:
  value=parts[1] if name=='transport' else bool(int(parts[1])) if name in ('prepare','hud','damage','parallel','compute','pause','batch') else int(parts[1])
  return {fields[name]:value,**({'x':.5,'y':.5} if name=='preset' else {})}
 if name=='scene':
  rows=[r for r in rig.CATALOG['presets'] if r['scene']==parts[1]];rig.demand(rows,'scene outside reviewed catalog')
  return dict(scene=parts[1],preset=0,seed=rows[0]['seed'],model='default',x=.5,y=.5)
 if command=='horizon auto':return dict(horizon_override_row=-1)
 if name=='params':return dict(x=float(parts[1]),y=float(parts[2]))
 if command=='status':return {}
 raise ValueError('unplanned configuration command')

def planned_commands(profile,repeats):
 prefix=['status','prepare 1','hud 0','cap 0','damage 0','transport window','pipeline 16','parallel 1','compute 1','pause 0','horizon auto','params 0.500000 0.500000']
 for case in rig.plan(profile,repeats):prefix.extend(['cap '+str(case['cap_fps']),'batch 0','benchsteps 1','scene '+case['scene'],'preset '+str(case['preset']),'palette '+str(case['palette']),'trace 96' if profile=='trace' else 'bench 96'])
 return prefix

def structure(data,p,raw):
 profile=data.get('profile');repeats=data.get('repeats');plan=rig.plan(profile,repeats)
 rig.demand(data.get('outcome')==('CAPTURED_PENDING_NATIVE' if profile=='trace' else 'MEASURED') and data.get('finished_utc'),'capture incomplete')
 rig.equal_saved(data.get('rig_package'),p,'package');rig.equal_saved(data.get('rig_plan'),plan,'plan')
 rig.demand(data.get('source_tree_sha256')==p['source_tree_sha256'] and data.get('firmware_sha256')==p['image_sha256'] and data.get('catalog_sha256')==rig.digest(rig.HERE/'catalog.json'),'capture identity/catalog differs')
 rig.demand(len(data.get('cohorts',[]))==len(plan),'complete requested plan required')
 txs=data['transactions'];rig.equal_saved(raw['transactions'],[{k:t[k] for k in ('request_id','command')} for t in txs],'all raw TX order')
 rig.demand([t['command'] for t in txs]==planned_commands(profile,repeats),'actual command plan differs')
 rig.demand(list(raw['cohorts'])==[c['begin']['request_id'] for c in data['cohorts']],'raw cohort temporal order differs')
 expected={};previous=None;rows=[];ci=0
 for tx in txs:
  rid=tx['request_id'];bundle=raw['statuses'][rid]
  if tx['kind']=='timed':
   c=data['cohorts'][ci];case=plan[ci];ci+=1
   rig.demand(all(type(c['case'].get(k)) is type(v) and c['case'][k]==v for k,v in case.items()),'case metadata/order mismatch')
   rig.equal_saved(c['configured_status'],previous,'immediately preceding configuration');rig.equal_saved(c['post_status'],bundle,'post-end quartet')
   rig.equal_saved(raw['cohorts'][rid],{k:c[k] for k in ('begin','samples','end')},'timed raw bodies')
   steps=rig.cohort(c,p,profile);rig.demand(c.get('final_App_steps')==steps,'saved final step differs');rows.append((c,steps))
  else:
   rig.demand(tx['kind']=='status','unknown transaction kind');rig.equal_saved(tx['bundle'],bundle,'status raw bodies');expected.update(command_changes(tx['command']))
  rig.identity(bundle,p,expected=expected)
  if previous:
   for field in ('telemetry_drops','input_drops'):rig.demand(bundle['status'][field]==previous['status'][field],'loss changed '+field)
   for field in ('dropped_steps','clamped_simulation_us'):rig.demand(bundle['status'][field]>=previous['status'][field],'counter regressed '+field)
  previous=bundle
 for field,rid in (('initial_status',txs[0]['request_id']),('final_status',txs[-1]['request_id'])):rig.equal_saved(data[field],raw['statuses'][rid],field)
 return rows

def audit(data,p,raw,index):
 pairs=structure(data,p,raw);summaries=[];trace=[]
 for c,steps in pairs:
  rig.check_native(c,steps,index);case=c['case'];samples=c['samples'];e,b=c['end'],c['begin']
  row={k:case[k] for k in rig.KEYS};row.update(donor_pr=case['donor_pr'],name=case['name'],final_App_steps=steps,**rig.summary(samples))
  row.update({f'passes_{fps}fps':sum(s['interval_us']<=1e6/fps for s in samples) for fps in (20,24,30)})
  row.update(owner_stack_hwm_bytes=c['post_status']['status']['loop_stack_hwm_bytes'],worker_stack_hwm_bytes=c['post_status']['status']['worker_stack_hwm_bytes'])
  summaries.append(row)
  if data['profile']=='trace':trace.append(dict(scene=b['scene'],preset=b['preset'],repeat=case['repeat'],warmup_steps=e['app_step_collect_begin'],measured_steps=e['app_step_end']-e['app_step_collect_begin'],final_App_steps=steps,measured_dropped_steps=e['dropped_steps_end']-e['dropped_steps_collect_begin'],measured_clamped_simulation_us=e['clamped_simulation_us_end']-e['clamped_simulation_us_collect_begin'],whole_trace_dropped_steps=e['dropped_steps_end']-b['dropped_steps_begin'],whole_trace_clamped_simulation_us=e['clamped_simulation_us_end']-b['clamped_simulation_us_begin']))
 return dict(outcome='TIMING_AND_NATIVE_EVIDENCE_VALID',profile=data['profile'],cohorts=len(pairs),samples=96*len(pairs),groups=summaries,trace_counters=trace,scope='Full native fixedN1 or actual ordinary accumulator, batch0 baseline; perrepeat tails/supplied work; no LCD GRAM/optical or batch speedup claim')

def main():
 parser=argparse.ArgumentParser(description=__doc__)
 for name in ('capture','package','install-receipt','oracle-manifest','output'):parser.add_argument('--'+name,type=Path,required=True)
 a=parser.parse_args();p=rig.load_package(a.package);install=rig.core.verify_install(a.install_receipt,p);native,index,record=rig.native_manifest(a.oracle_manifest,p)
 d=json.loads((a.capture/'results.json').read_text());rig.equal_saved(d.get('rig_installation'),install,'retained install')
 rig.demand(d.get('raw_uart_sha256')==rig.digest(a.capture/'uart.jsonl'),'raw hash changed');rig.demand(native.get('profile')==rig.protocol(d['profile']),'wrong native profile')
 if d['profile']=='trace':rig.demand(native.get('capture_results_sha256')==rig.digest(a.capture/'results.json') and native.get('capture_uart_sha256')==rig.digest(a.capture/'uart.jsonl'),'dynamic native capture binding differs')
 else:rig.equal_saved(d.get('native_oracles'),record,'fixed native manifest')
 result=audit(d,p,rig.raw_uart(a.capture/'uart.jsonl',d['profile']),index);result.update(package=p,installation=install,native_oracles=record,results_sha256=rig.digest(a.capture/'results.json'),uart_sha256=rig.digest(a.capture/'uart.jsonl'))
 a.output.mkdir(parents=True,exist_ok=False)
 for name in ('groups','trace_counters'):
  rows=result[name]
  if rows:
   with (a.output/(name+'.csv')).open('x',newline='',encoding='utf8') as stream:
    writer=csv.DictWriter(stream,fieldnames=list(dict.fromkeys(k for r in rows for k in r)));writer.writeheader();writer.writerows(rows)
 rig.atomic_json(a.output/'analysis.json',result);print(result['outcome'],result['cohorts'],'cohorts',result['samples'],'samples; no optical result')
if __name__=='__main__':main()
