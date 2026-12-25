"""Independent arithmetic over finished fixed-abba-001 only; no UART/trace access."""
from pathlib import Path
from collections import defaultdict
import hashlib,json,math
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
CAPTURE=ROOT/'experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/fixed-abba-001'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def rank(values,p):return sorted(values)[math.ceil(len(values)*p)-1]
def main():
    data=json.loads((CAPTURE/'results.json').read_text(encoding='utf8'))
    stored=json.loads((CAPTURE/'analysis.json').read_text(encoding='utf8'))
    rerun=json.loads((HERE/'fixed-analysis-replay-001/analysis.json').read_text(encoding='utf8'))
    if data.get('profile')!='fixed' or data.get('outcome')!='MEASURED' or len(data['cohorts'])!=48:
        raise ValueError('complete fixed capture required')
    if stored!=rerun:raise ValueError('fresh strict analyzer differs from retained result')
    if stored['outcome']!='TIMING_AND_NATIVE_EVIDENCE_VALID' or stored['results_sha256']!=sha(CAPTURE/'results.json') or stored['uart_sha256']!=sha(CAPTURE/'uart.jsonl'):
        raise ValueError('invalid strict analysis/raw binding')
    groups=defaultdict(list)
    for c in data['cohorts']:
        case=c['case'];samples=c['samples'];n=case['bench_steps']
        if len(samples)!=96 or any(s['steps']!=n for s in samples) or c['end']['app_step_end']!=126*n:
            raise ValueError('fixed-work step accounting differs')
        groups[case['scene'],n,case['batch_updates']].extend(samples)
    independent=[]
    for (scene,n,mode),samples in sorted(groups.items()):
        values=[s['interval_us'] for s in samples]
        row=dict(scene=scene,bench_steps=n,batch_updates=mode,samples=len(samples),
            interval_p50_us=rank(values,.5),interval_p95_us=rank(values,.95),
            interval_p99_us=rank(values,.99),interval_max_us=max(values),
            median_fps=1e6/rank(values,.5),average_fps=1e6*len(values)/sum(values),peak_fps=1e6/min(values),
            passes_12fps=sum(v<=83333 for v in values),passes_28fps=sum(v<=35714 for v in values),
            supplied_simulation_steps=sum(s['steps'] for s in samples),
            min_heap_free=min(s['heap_free'] for s in samples),min_largest_block=min(s['largest_block'] for s in samples))
        old=next(g for g in stored['groups'] if (g['scene'],g['bench_steps'],g['batch_updates'])==(scene,n,mode))
        for key,value in row.items():
            if old[key]!=value:raise ValueError('independent arithmetic differs: '+key)
        independent.append(row)
    snapshots=[c['configured_status']['status'] for c in data['cohorts']]+[c['post_status']['status'] for c in data['cohorts']]
    resource=dict(min_heap_free=min(r['min_heap_free'] for r in independent),
        min_largest_block=min(r['min_largest_block'] for r in independent),
        min_lifetime_heap=min(s['heap_min'] for s in snapshots),
        min_loop_stack_hwm_bytes=min(s['loop_stack_hwm_bytes'] for s in snapshots),
        min_worker_stack_hwm_bytes=min(s['worker_stack_hwm_bytes'] for s in snapshots))
    output=dict(status='PASS',scope='Independent closed fixed-data arithmetic plus fresh strict raw/native audit; no optical/trace result',
        package=stored['package'],cohorts=48,samples=4608,groups=independent,resources=resource,
        passes_12fps=sum(g['passes_12fps'] for g in independent),passes_28fps=sum(g['passes_28fps'] for g in independent),
        supplied_timed_contexts=sum(g['supplied_simulation_steps'] for g in independent),
        original_hashes={n:sha(CAPTURE/n) for n in ['results.json','uart.jsonl','analysis.json','groups.csv','comparisons.csv']})
    (HERE/'fixed-independent-review-001.json').write_text(json.dumps(output,indent=2)+'\n',encoding='utf8',newline='\n')
    print(json.dumps({k:v for k,v in output.items() if k not in ('groups','original_hashes')},indent=2))
if __name__=='__main__':main()
