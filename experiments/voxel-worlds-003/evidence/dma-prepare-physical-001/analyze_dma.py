"""Audit complete same-image ABBA raw/native evidence and report mode differences."""
import argparse
from collections import defaultdict
import csv
import json
from pathlib import Path
import rig

def raw_status(path,bundles):
    chunks=[json.loads(s) for s in path.read_text(encoding='ascii').splitlines()]
    wire=b''.join(bytes.fromhex(r['hex']) for r in chunks if r['direction']=='rx')
    events=[]
    for line in wire.splitlines():
        try:r=json.loads(line)
        except (json.JSONDecodeError,UnicodeDecodeError):continue
        if isinstance(r,dict):events.append(r)
    for bundle in bundles:
        for field in ('status','ota_status'):
            if bundle[field] not in events:raise ValueError('saved identity/status is absent from raw RX')

def summary(samples):
    value=rig.raw_core.summarize(samples)
    rank=rig.raw_core.rank
    for field in ('prepare_us','main_render_us','worker_render_us','join_us','service_gap_us','service_us','compare_us','transfer_ownership_us','completion_observed_us'):
        rows=[s[field] for s in samples]
        value.update({field+'_p50':rank(rows,.5),field+'_p95':rank(rows,.95),field+'_max':max(rows)})
    return value

def audit(data,package,native,raw):
    if data.get('outcome')!='MEASURED' or data.get('invalid_attempts'):raise ValueError('incomplete/invalid capture')
    if data.get('profile')!='dma-prepare-abba-001' or data.get('rig_package')!=package:raise ValueError('profile/package mismatch')
    if data.get('firmware_sha256')!=package['image_sha256'] or data.get('source_tree_sha256')!=package['source_tree_sha256']:raise ValueError('image/tree mismatch')
    expected=rig.plan()
    if data.get('rig_plan')!=expected or len(data.get('cohorts',[]))!=24:raise ValueError('complete 24-case ABBA matrix required')
    # raw_cohorts inserts completed windows in UART order. Equality of ID sets
    # alone cannot prove that the physical off/on/on/off sequence was retained.
    if list(raw)!=[c['begin']['request_id'] for c in data['cohorts']]:
        raise ValueError('raw cohort order differs from saved ABBA order')
    rig.identity(data['initial_status'],package);rig.identity(data['final_status'],package,False)
    groups=defaultdict(list);outputs=defaultdict(set);rids=set()
    for case,c in zip(expected,data['cohorts']):
        actual=c['case']
        if any(actual.get(k)!=v for k,v in case.items()):raise ValueError('case/order differs from expected ABBA plan')
        rig.cohort(c,package,actual);rig.identity(c['configured_status'],package,case['prepare_before_wait'])
        rid=c['begin']['request_id']
        if rid in rids:raise ValueError('duplicate request ID')
        rids.add(rid)
        if raw.get(rid)!={k:c[k] for k in ('begin','samples','end')}:raise ValueError('saved cohort differs from raw UART')
        groups[rig.key(actual)[:-1]].extend(c['samples'])
        outputs[(case['scene'],case['preset'],case['palette'])].add((c['begin']['seed'],c['end']['frame_hash'],c['end']['state_hash']))
    if rids!=set(raw):raise ValueError('missing/extra raw cohorts')
    if any(len(v)!=1 for v in outputs.values()):raise ValueError('output differs across modes/transports/repeats')
    native_result=rig.oracle_core.audit(data,native)
    rows=[{**dict(zip(rig.KEYS[:-1],k)),**summary(v)} for k,v in sorted(groups.items())]
    index={(r['scene'],r['transport'],r['prepare_before_wait']):r for r in rows}
    comparisons=[]
    for scene in rig.SCENES:
        for transport in ('window','stream'):
            a,b=(index[scene,transport,mode] for mode in (False,True))
            comparisons.append(dict(scene=scene,transport=transport,
                interval_p50_off_us=a['interval_p50_us'],interval_p50_on_us=b['interval_p50_us'],
                on_minus_off_p50_us=b['interval_p50_us']-a['interval_p50_us'],
                off_to_on_reduction_percent=100*(1-b['interval_p50_us']/a['interval_p50_us']),
                interval_p95_off_us=a['interval_p95_us'],interval_p95_on_us=b['interval_p95_us'],
                interval_max_off_us=a['interval_max_us'],interval_max_on_us=b['interval_max_us']))
    return dict(outcome='TIMING_AND_NATIVE_EVIDENCE_VALID',cohorts=24,samples=2304,
        scope='Same-image ABBA UART render/submit/transfer intervals; no LCD GRAM/optical result',
        pooled=summary([s for c in data['cohorts'] for s in c['samples']]),groups=rows,comparisons=comparisons,
        native_audit=native_result,software_output_groups_matching=len(outputs))

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--capture',required=True,type=Path);p.add_argument('--package',required=True,type=Path)
    p.add_argument('--install-receipt',required=True,type=Path);p.add_argument('--oracle-manifest',required=True,type=Path)
    args=p.parse_args();package=rig.core.load_package(args.package)
    installation=rig.core.verify_install(args.install_receipt,package)
    native,native_record=rig.oracles(args.oracle_manifest,package)
    data=json.loads((args.capture/'results.json').read_text(encoding='utf-8'))
    if data.get('rig_installation')!=installation or data.get('native_oracles')!=native_record:raise ValueError('receipt/native-manifest record mismatch')
    raw_status(args.capture/'uart.jsonl',[data['initial_status'],data['final_status']]+[c['configured_status'] for c in data['cohorts']])
    result=audit(data,package,native,rig.raw_core.raw_cohorts(args.capture/'uart.jsonl'))
    result.update(package=package,installation=installation,native_oracles=native_record,
        results_sha256=rig.core.digest(args.capture/'results.json'),uart_sha256=rig.core.digest(args.capture/'uart.jsonl'))
    (args.capture/'analysis.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    for name in ('groups','comparisons'):
        with (args.capture/(name+'.csv')).open('w',newline='',encoding='utf-8') as f:
            writer=csv.DictWriter(f,fieldnames=list(result[name][0]));writer.writeheader();writer.writerows(result[name])
    print(json.dumps({k:v for k,v in result.items() if k not in ('groups','native_audit')},indent=2))

if __name__=='__main__':main()
