"""Independent closed follow-up strict replay and full interval/phase arithmetic.

No serial import, no writes into capture, no implicit existing-output reuse.
"""
from collections import defaultdict
from pathlib import Path
import argparse,hashlib,json,math,subprocess,sys
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[4]
RIG=ROOT/'experiments/voxel-worlds-003/evidence/amber003-followup-001'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def rank(values,f):return sorted(values)[math.ceil(len(values)*f)-1]
def statistics(samples):
    values=[s['interval_us'] for s in samples]
    result=dict(samples=len(values),interval_p50_us=rank(values,.5),interval_p95_us=rank(values,.95),interval_p99_us=rank(values,.99),interval_max_us=max(values),median_fps=1e6/rank(values,.5),average_fps=1e6*len(values)/sum(values),peak_fps=1e6/min(values),passes_12fps=sum(v<=83333 for v in values),passes_28fps=sum(v<=35714 for v in values),min_heap_free=min(s['heap_free'] for s in samples),min_largest_block=min(s['largest_block'] for s in samples),supplied_simulation_steps=sum(s['steps'] for s in samples))
    for key in samples[0]:
        if key.endswith('_us') and key!='interval_us':
            fields=[s[key] for s in samples]
            result.update({key+'_p50':rank(fields,.5),key+'_p95':rank(fields,.95),key+'_p99':rank(fields,.99),key+'_max':max(fields)})
    return result
def main():
    parser=argparse.ArgumentParser();parser.add_argument('--capture',type=Path,required=True);parser.add_argument('--output',type=Path,required=True);a=parser.parse_args()
    capture=a.capture.resolve();out=a.output.resolve()
    assert not out.is_relative_to(capture)
    stored=json.loads((capture/'analysis.json').read_text());data=json.loads((capture/'results.json').read_text())
    assert stored['outcome']=='TIMING_AND_NATIVE_EVIDENCE_VALID' and data['profile']=='fixed' and len(data['cohorts'])==48
    protected=[capture/n for n in ('results.json','uart.jsonl','analysis.json','groups.csv','comparisons.csv')]
    protected+=[RIG/n for n in ('analyze.py','followup_rig.py','capture.py','generate_oracles.py','source-lineage.json')]
    protected+=[Path(stored['native_oracles']['path']),Path(stored['installation']['path'])]
    before={str(p):sha(p) for p in protected};assert stored['results_sha256']==sha(capture/'results.json') and stored['uart_sha256']==sha(capture/'uart.jsonl')
    out.mkdir(parents=True,exist_ok=False)
    command=[sys.executable,str(RIG/'analyze.py'),'--capture',str(capture),'--package',stored['package']['path'],'--install-receipt',stored['installation']['path'],'--oracle-manifest',stored['native_oracles']['path'],'--output',str(out/'strict-replay')]
    replay=subprocess.run(command,cwd=ROOT,text=True,encoding='utf8',capture_output=True)
    (out/'strict-console.txt').write_text(replay.stdout+replay.stderr,encoding='utf8')
    assert replay.returncode==0,replay.stderr
    assert json.loads((out/'strict-replay/analysis.json').read_text())==stored
    groups=defaultdict(list);blocks=defaultdict(list);statuses=[]
    for ordinal,c in enumerate(data['cohorts']):
        case=c['case'];key=(case['study'],case['preset'],case['bench_steps'],case['arm'])
        assert case['ordinal']==ordinal and case['palette']==1 and case['seed']==0x414d4252
        assert case['parallel']==1 and case['prepare_before_wait'] and case['batch_updates'] and case['cap_fps']==0 and case['pipeline']==16 and case['transport']=='window'
        if case['study']=='cache-to-math':assert case['compute']==0 and case['scene']==('amber003-cache' if case['arm']=='reference' else 'amber003-math')
        else:assert case['study']=='worker-compute' and case['scene']=='amber003-worker' and case['compute']==(case['arm']=='candidate')
        assert len(c['samples'])==96 and all(s['steps']==case['bench_steps'] and s['generated_pixels']==s['transmitted_pixels']==76800 and s['submissions']==15 and s['skipped_tiles']==0 for s in c['samples'])
        assert c['end']['app_step_end']==126*case['bench_steps'] and c['final_App_steps']==126*case['bench_steps']
        assert c['end']['external_commands']==c['end']['telemetry_drops']==0
        groups[key].extend(c['samples']);blocks[key[:3]].append(c);statuses.append(c['post_status']['status'])
    rows=[]
    for key,samples in sorted(groups.items()):
        row=dict(zip(('study','preset','bench_steps','arm'),key));metrics=statistics(samples)
        expected=next(r for r in stored['groups'] if all(r[k]==v for k,v in row.items()))
        for name,value in metrics.items():assert expected[name]==value,(key,name,value,expected[name])
        rows.append(dict(**row,**metrics))
    repeats=[];comparisons=[]
    for key,block in sorted(blocks.items()):
        assert [c['case']['arm'] for c in block]==['reference','candidate','candidate','reference']
        for repeat,(ref,candidate) in enumerate(((block[0],block[1]),(block[3],block[2]))):
            a0=statistics(ref['samples']);b0=statistics(candidate['samples']);assert a0['supplied_simulation_steps']==b0['supplied_simulation_steps']
            repeats.append(dict(study=key[0],preset=key[1],bench_steps=key[2],repeat=repeat,reference=a0,candidate=b0,p50_reduction_percent=100*(1-b0['interval_p50_us']/a0['interval_p50_us'])))
        a0=statistics(groups[(*key,'reference')]);b0=statistics(groups[(*key,'candidate')]);expected=next(r for r in stored['comparisons'] if all(r[k]==v for k,v in zip(('study','preset','bench_steps'),key)))
        change=100*(1-b0['interval_p50_us']/a0['interval_p50_us']);assert expected['reference_to_candidate_reduction_percent']==change
        comparisons.append(dict(study=key[0],preset=key[1],bench_steps=key[2],reference=a0,candidate=b0,p50_reduction_percent=change,p95_delta_us=b0['interval_p95_us']-a0['interval_p95_us'],p99_delta_us=b0['interval_p99_us']-a0['interval_p99_us'],max_delta_us=b0['interval_max_us']-a0['interval_max_us']))
    assert len(rows)==24 and len(comparisons)==12 and len(repeats)==24
    resources={key:min(s[key] for s in statuses) for key in ('heap_free','heap_min','largest_block','loop_stack_hwm_bytes','worker_stack_hwm_bytes')}
    assert all(s['input_drops']==s['telemetry_drops']==0 for s in statuses)
    assert before=={str(p):sha(p) for p in protected}
    receipt=dict(result='PASS',scope='Independent strict raw/native replay and all interval/phase arithmetic of closed fixed follow-up; no ports or optical/endurance claim',source_package=stored['package'],cohorts=48,samples=4608,groups=rows,comparisons=comparisons,paired_repeats=repeats,resources=resources,supplied_steps=sum(r['supplied_simulation_steps'] for r in rows),passes_12fps=sum(r['passes_12fps'] for r in rows),passes_28fps=sum(r['passes_28fps'] for r in rows),all_repeat_p50_better=all(r['p50_reduction_percent']>0 for r in repeats),service_gap_max_us=max(r['service_gap_us_max'] for r in rows),preserved_input_hashes=before,reviewer_sha256=sha(Path(__file__)),command=command)
    (out/'review.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8');print(json.dumps({k:v for k,v in receipt.items() if k not in {'groups','comparisons','paired_repeats','preserved_input_hashes','command'}},indent=2))
if __name__=='__main__':main()
