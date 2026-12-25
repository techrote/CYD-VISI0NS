"""Independent arithmetic over completed trace-abba-001; no serial access."""
from pathlib import Path
from collections import defaultdict
import hashlib,json,math
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
CAPTURE=ROOT/'experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/trace-abba-001'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def rank(v,p):return sorted(v)[math.ceil(len(v)*p)-1]
def main():
    data=json.loads((CAPTURE/'results.json').read_text(encoding='utf8'))
    stored=json.loads((CAPTURE/'analysis.json').read_text(encoding='utf8'))
    replay=json.loads((HERE/'trace-analysis-replay-001/analysis.json').read_text(encoding='utf8'))
    if data.get('profile')!='trace' or data.get('outcome')!='CAPTURED_PENDING_NATIVE' or len(data['cohorts'])!=24:
        raise ValueError('closed complete trace capture required')
    if stored!=replay or stored['outcome']!='TIMING_AND_NATIVE_EVIDENCE_VALID':raise ValueError('strict replay differs')
    if stored['results_sha256']!=sha(CAPTURE/'results.json') or stored['uart_sha256']!=sha(CAPTURE/'uart.jsonl'):
        raise ValueError('raw/results binding changed')
    groups=defaultdict(list);counters=defaultdict(list)
    for c in data['cohorts']:
        case,end,begin=c['case'],c['end'],c['begin'];key=(case['scene'],case['cap_fps'],case['batch_updates'])
        supplied=sum(s['steps'] for s in c['samples'])
        if supplied!=end['app_step_end']-end['app_step_collect_begin']:raise ValueError('actual simulation-step accounting differs')
        groups[key].extend(c['samples']);counters[key].append(dict(request_id=begin['request_id'],warmup_steps=end['app_step_collect_begin'],
            measured_steps=supplied,final_App_steps=end['app_step_end'],measured_dropped_steps=end['dropped_steps_end']-end['dropped_steps_collect_begin'],
            measured_clamped_simulation_us=end['clamped_simulation_us_end']-end['clamped_simulation_us_collect_begin']))
    rows=[]
    for (scene,cap,mode),samples in sorted(groups.items()):
        v=[s['interval_us'] for s in samples]
        row=dict(scene=scene,cap_fps=cap,batch_updates=mode,samples=len(samples),interval_p50_us=rank(v,.5),
            interval_p95_us=rank(v,.95),interval_p99_us=rank(v,.99),interval_max_us=max(v),median_fps=1e6/rank(v,.5),
            average_fps=1e6*len(v)/sum(v),peak_fps=1e6/min(v),passes_12fps=sum(n<=83333 for n in v),
            passes_28fps=sum(n<=35714 for n in v),supplied_simulation_steps=sum(s['steps'] for s in samples),
            min_heap_free=min(s['heap_free'] for s in samples),min_largest_block=min(s['largest_block'] for s in samples))
        old=next(g for g in stored['groups'] if (g['scene'],g['cap_fps'],g['batch_updates'])==(scene,cap,mode))
        for k,value in row.items():
            if old[k]!=value:raise ValueError('independent arithmetic differs: '+k)
        row['step_histogram']={str(n):sum(s['steps']==n for s in samples) for n in range(5)}
        row['cohort_counters']=counters[scene,cap,mode];rows.append(row)
    if len(rows)!=12:raise ValueError('incomplete trace group matrix')
    fixed=json.loads((HERE/'fixed-independent-review-001.json').read_text(encoding='utf8'))
    if stored['package']!=fixed['package']:raise ValueError('fixed/trace image differs')
    snapshots=[c['configured_status']['status'] for c in data['cohorts']]+[c['post_status']['status'] for c in data['cohorts']]
    result=dict(status='PASS',scope='Independent closed trace arithmetic and strict raw/native replay; no optical result',package=stored['package'],
        cohorts=24,samples=2304,groups=rows,passes_12fps=sum(g['passes_12fps'] for g in rows),passes_28fps=sum(g['passes_28fps'] for g in rows),
        supplied_timed_contexts=sum(g['supplied_simulation_steps'] for g in rows),
        resources=dict(min_heap_free=min(g['min_heap_free'] for g in rows),min_largest_block=min(g['min_largest_block'] for g in rows),
            min_lifetime_heap=min(s['heap_min'] for s in snapshots),min_loop_stack_hwm_bytes=min(s['loop_stack_hwm_bytes'] for s in snapshots),
            min_worker_stack_hwm_bytes=min(s['worker_stack_hwm_bytes'] for s in snapshots)),
        original_sha256={n:sha(CAPTURE/n) for n in ['results.json','uart.jsonl','analysis.json','groups.csv','comparisons.csv','trace_counters.csv']})
    (HERE/'trace-independent-review-001.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf8',newline='\n')
    print('PASS12 trace groups; actual-step/counter/native endpoints; samples',result['samples'],'12FPS',result['passes_12fps'],'28FPS',result['passes_28fps'],'contexts',result['supplied_timed_contexts'])
if __name__=='__main__':main()
