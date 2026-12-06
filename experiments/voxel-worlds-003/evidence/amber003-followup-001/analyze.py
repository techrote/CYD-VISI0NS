"""Reject partial/wrong-image/raw-reordered evidence; analyze only closed captures."""
import argparse
from collections import defaultdict
import csv
import json
from pathlib import Path
import followup_rig as rig

def command_changes(command):
    parts=command.split();name=parts[0]
    fields={'prepare':'prepare_before_wait','hud':'hud','cap':'cap_fps','damage':'damage',
        'transport':'transport','pipeline':'strip_rows','parallel':'parallel','compute':'compute',
        'pause':'paused','batch':'batch_updates','benchsteps':'bench_steps','palette':'palette'}
    if name in fields:
        field=fields[name]
        value=parts[1] if name=='transport' else bool(int(parts[1])) if name in ('prepare','hud','damage','parallel','compute','pause','batch') else int(parts[1])
        return {field:value}
    if name=='preset':return dict(preset=int(parts[1]),x=.5,y=.5)
    if name=='scene':return dict(scene=parts[1],preset=0,model='default',x=.5,y=.5)
    if command=='horizon auto':return {'horizon_override_row':-1}
    if name=='params':return dict(x=float(parts[1]),y=float(parts[2]))
    if command=='status':return {}
    raise ValueError('unplanned status/configuration command')

def structure(data,package,raw):
    profile=data.get('profile');plan=rig.plan(profile)
    rig.demand(data.get('outcome')==('MEASURED' if profile=='fixed' else 'CAPTURED_PENDING_NATIVE') and not data.get('invalid_attempts'),'capture incomplete/invalid')
    rig.demand(data.get('rig_package')==package and data.get('source_tree_sha256')==package['source_tree_sha256'] and data.get('firmware_sha256')==package['image_sha256'],'capture/package identity differs')
    rig.demand(data.get('rig_plan')==plan and len(data.get('cohorts',[]))==len(plan),'complete ABBA plan required')
    transactions=data['transactions']
    rig.demand(raw['transactions']==[{k:t[k] for k in ('request_id','command')} for t in transactions],'all-command raw temporal order differs')
    rig.demand(list(raw['cohorts'])==[c['begin']['request_id'] for c in data['cohorts']],'raw cohort temporal ABBA order differs')
    expected={};previous=None;status_ids=set();timed_ids=[]
    cohort_index={c['begin']['request_id']:c for c in data['cohorts']}
    for tx in transactions:
        rid=tx['request_id']
        if tx['kind']=='timed':
            timed_ids.append(rid);bundle=cohort_index[rid]['post_status']
            rig.demand(raw['statuses'].get(rid)==bundle,'saved post-end status differs from raw')
        else:
            rig.demand(tx['kind']=='status' and raw['statuses'].get(rid)==tx['bundle'],'saved status differs from raw UART')
            expected.update(command_changes(tx['command']));bundle=tx['bundle'];status_ids.add(rid)
        rig.identity(bundle,package,expected=expected)
        s=bundle['status']
        if previous is not None:
            rig.demand(s['telemetry_drops']==previous['telemetry_drops'],'status telemetry drops increased')
            rig.demand(all(s[k]>=previous[k] for k in ('dropped_steps','clamped_simulation_us','input_drops')),'status lifetime counters regressed')
        previous=s
    rig.demand(set(raw['statuses'])==status_ids|set(timed_ids) and timed_ids==list(raw['cohorts']),'extra/missing raw transaction')
    for field in ('initial_status','final_status'):
        bundle=data[field];rig.identity(bundle,package)
        rig.demand(raw['statuses'].get(bundle['status']['request_id'])==bundle,'initial/final status absent from raw')
    rows=[];outputs=defaultdict(set)
    for expected_case,c in zip(plan,data['cohorts']):
        rig.demand(all(c['case'].get(k)==v for k,v in expected_case.items()),'saved case differs from expected ABBA order')
        position=next(i for i,t in enumerate(transactions) if t['request_id']==c['begin']['request_id'])
        commands=rig.configuration_commands(expected_case)
        rig.demand(position>=len(commands) and [t['command'] for t in transactions[position-len(commands):position]]==commands,'missing/reordered explicit study configuration')
        rig.demand(c['configured_status']['status']['request_id']==transactions[position-1]['request_id'],'configured snapshot is not latest pre-bench status')
        steps=rig.cohort(c,package,profile)
        rig.demand(c.get('final_App_steps')==steps,'saved final App steps differ')
        rid=c['begin']['request_id']
        rig.demand(raw['cohorts'].get(rid)=={k:c[k] for k in ('begin','samples','end')},'saved timed bodies differ from raw')
        bundle=c['configured_status']
        rig.demand(raw['statuses'].get(bundle['status']['request_id'])==bundle,'configured snapshot absent from raw')
        outputs[(c['case']['scene'],c['case']['preset'],c['case']['palette'],c['begin']['seed'],steps)].add((c['begin']['seed'],c['end']['frame_hash'],c['end']['state_hash']))
        rows.append((c,steps))
    rig.demand(all(len(values)==1 for values in outputs.values()),'same final App step/seed has divergent output')
    return rows

def audit(data,package,raw,index):
    cohorts=structure(data,package,raw);groups=defaultdict(list);trace_counters=[]
    for c,steps in cohorts:
        rig.check_native(c,steps,index)
        key=tuple(c['case'][k] for k in rig.KEYS[:-1]);groups[key].extend(c['samples'])
        if data['profile']=='trace':
            e,b=c['end'],c['begin']
            trace_counters.append(dict(request_id=b['request_id'],study=c['case']['study'],arm=c['case']['arm'],scene=b['scene'],cap_fps=b['cap_fps'],batch_updates=b['batch_updates'],
                warmup_steps=e['app_step_collect_begin'],measured_steps=e['app_step_end']-e['app_step_collect_begin'],final_App_steps=steps,
                measured_dropped_steps=e['dropped_steps_end']-e['dropped_steps_collect_begin'],
                measured_clamped_simulation_us=e['clamped_simulation_us_end']-e['clamped_simulation_us_collect_begin'],
                whole_trace_dropped_steps=e['dropped_steps_end']-b['dropped_steps_begin'],
                whole_trace_clamped_simulation_us=e['clamped_simulation_us_end']-b['clamped_simulation_us_begin']))
    rows=[{**dict(zip(rig.KEYS[:-1],k)),**rig.summary(s)} for k,s in sorted(groups.items())]
    pairs=defaultdict(dict)
    for row in rows:pairs[(row['study'],row['preset'],row['bench_steps'],row['cap_fps'])][row['arm']]=row
    comparisons=[]
    for modes in pairs.values():
        a,b=modes['reference'],modes['candidate']
        comparisons.append(dict(study=a['study'],preset=a['preset'],reference_scene=a['scene'],candidate_scene=b['scene'],reference_compute=a['compute'],candidate_compute=b['compute'],bench_steps=a['bench_steps'],cap_fps=a['cap_fps'],
            interval_p50_reference_us=a['interval_p50_us'],interval_p50_candidate_us=b['interval_p50_us'],
            candidate_minus_reference_p50_us=b['interval_p50_us']-a['interval_p50_us'],
            reference_to_candidate_reduction_percent=100*(1-b['interval_p50_us']/a['interval_p50_us']),
            sim_p50_reference_us=a['sim_us_p50'],sim_p50_candidate_us=b['sim_us_p50'],
            supplied_steps_reference=a['supplied_simulation_steps'],supplied_steps_candidate=b['supplied_simulation_steps']))
    return dict(outcome='TIMING_AND_NATIVE_EVIDENCE_VALID',profile=data['profile'],cohorts=len(cohorts),
        samples=96*len(cohorts),groups=rows,comparisons=comparisons,trace_counters=trace_counters,
        scope='Fixed same-image studies; equal supplied contexts and native endpoints. Separate studies/presets/N/compute arms; no optical cadence or endurance claim.')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--capture',type=Path,required=True);p.add_argument('--package',type=Path,required=True)
    p.add_argument('--install-receipt',type=Path,required=True);p.add_argument('--oracle-manifest',type=Path,required=True)
    p.add_argument('--output',type=Path,help='Fresh optional analysis folder; defaults to unused files in closed capture')
    args=p.parse_args();package=rig.load_package(args.package);installation=rig.core.verify_install(args.install_receipt,package)
    native,index,record=rig.native_manifest(args.oracle_manifest,package)
    data=json.loads((args.capture/'results.json').read_text(encoding='utf-8'));raw=rig.raw_uart(args.capture/'uart.jsonl',data['profile'])
    rig.demand(native.get('profile')==data['profile'],'wrong native reference profile')
    rig.demand(data.get('rig_installation')==installation,'retained installation record mismatch')
    rig.demand(data.get('raw_uart_sha256')==rig.core.digest(args.capture/'uart.jsonl'),'raw UART hash differs from capture receipt')
    if data['profile']=='fixed':rig.demand(data.get('native_oracles')==record,'fixed native-manifest record differs')
    else:
        rig.demand(native.get('capture_results_sha256')==rig.core.digest(args.capture/'results.json') and native.get('capture_uart_sha256')==rig.core.digest(args.capture/'uart.jsonl'),'trace native references bind a different closed capture')
    result=audit(data,package,raw,index);result.update(package=package,installation=installation,native_oracles=record,
        results_sha256=rig.core.digest(args.capture/'results.json'),uart_sha256=rig.core.digest(args.capture/'uart.jsonl'))
    output=args.output.resolve() if args.output else args.capture
    if args.output:output.mkdir(parents=True,exist_ok=False)
    names=['analysis.json']+[name+'.csv' for name in ('groups','comparisons','trace_counters') if result[name]]
    rig.demand(not any((output/name).exists() for name in names),'analysis outputs exist; preserve them and use --output NEW-FOLDER')
    for name in ('groups','comparisons','trace_counters'):
        if result[name]:
            with (output/(name+'.csv')).open('x',newline='',encoding='utf-8') as f:
                writer=csv.DictWriter(f,fieldnames=list(result[name][0]));writer.writeheader();writer.writerows(result[name])
    rig.atomic_json(output/'analysis.json',result)
    print(json.dumps({k:v for k,v in result.items() if k not in ('groups','trace_counters')},indent=2))

if __name__=='__main__':main()
