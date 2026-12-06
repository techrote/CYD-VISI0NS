"""Offline report for closed, strictly replayed async-admission captures. No UART."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import statistics
import sys

HERE=Path(__file__).resolve().parent
RIG=HERE.parent/'async-admission-physical001'
sys.path.insert(0,str(RIG))
import admission_rig as rig
strict=rig.base.load('admission_results_strict',RIG/'analyze.py')
controller=rig.base.load('admission_results_controller',RIG/'capture.py')
METRICS=('free_internal8','largest_internal8','minimum_internal8','owner_stack_hwm_bytes')

def observed(path):
    path=Path(path).resolve()
    return dict(path=str(path),bytes=path.stat().st_size,sha256=rig.digest(path))

def verify(captures,analyses,package,installation):
    rig.demand(1<=len(captures)<=3 and len(captures)==len(analyses),'one to three capture/analysis pairs required')
    stages=[];inputs=[]
    for index,(capture,analysis) in enumerate(zip(captures,analyses)):
        capture=Path(capture).resolve();analysis=Path(analysis).resolve()
        data=json.loads((capture/'results.json').read_text())
        rig.demand(data.get('finished_utc') and data.get('outcome') in ('ADMISSION_PASS','NEGATIVE_CLOSED','STOPPED_RESOURCE_TREND'),'closed terminal capture required')
        rig.demand(data.get('requested_repeats')==(1,3,10)[index],'ordered contiguous 1/3/10 progression required')
        checked=strict.analyze(capture,package,installation)
        saved=json.loads(analysis.read_text());rig.equal_saved(saved,checked,'strict analysis')
        if index:
            rig.demand(stages[-1]['checked']['outcome']=='ADMISSION_PASS','progression after non-PASS forbidden')
            expected=controller.prior_pass(captures[index-1],package,installation,(1,3,10)[index])
            rig.equal_saved(data.get('prior_pass'),expected,'prior progression')
            rig.preserve(expected['settings'],data['configured_status']['status'])
            rig.demand(data['initial_status']['status']['paused'] is True and data['initial_status']['status']['step']==0,'repeats must begin paused frame0')
        else:rig.demand(data.get('prior_pass') is None,'first probe cannot depend on hidden earlier run')
        raw=rig.read_raw(capture/'uart.jsonl')
        stages.append(dict(requested_repeats=data['requested_repeats'],data=data,checked=checked,raw=raw,capture=str(capture),analysis=str(analysis)))
        inputs.extend(observed(path) for path in (capture/'results.json',capture/'uart.jsonl',analysis))
    return stages,inputs

def rows_for(stages):
    phase_rows=[];probes=[];settled=[]
    for stage in stages:
        count=stage['requested_repeats'];baseline=stage['data']['configured_status']['status']
        transactions=stage['raw'];probe_tx=[(i,t) for i,t in enumerate(transactions) if t['command']=='asyncprobe 1']
        for number,(judgement,(tx_index,tx)) in enumerate(zip(stage['checked']['judgements'],probe_tx),1):
            label=f'{count}:{number}';resources=judgement.get('resources',[]);end=judgement.get('end',{})
            phases={r['phase']:r for r in resources}
            for phase in resources:
                phase_rows.append(dict(stage_repeats=count,probe=number,probe_key=label,**phase))
            metrics=dict(stage_repeats=count,probe=number,probe_key=label,classification=judgement['classification'],
                pass_admission=judgement['pass_admission'],phase_count=len(resources),
                requested_back_bytes=judgement.get('begin',{}).get('back_request_bytes'),
                requested_control_bytes=judgement.get('begin',{}).get('control_request_bytes'),
                requested_stack_bytes=judgement.get('begin',{}).get('producer_stack_request_bytes'))
            for field in ('producer_stack_hwm_bytes','accepted_jobs','completed_jobs','completed_contexts','promoted_jobs','front_sequence','prepared_frame','sync_errors','restored_step','arena_quarantined'):
                metrics[field]=end.get(field)
            # Positive free-heap deltas mean net recovery; no ownership attribution
            # is implied because task retirement and App lifecycle overlap them.
            for prefix,before,after in (('back_allocation','released','back-allocated'),('engine_start','back-allocated','engine-started'),('live_loan','released','engine-started'),
                    ('engine_stop','engine-started','engine-stopped'),('back_free','engine-stopped','back-freed'),
                    ('idle_grace','back-freed','idle-grace'),('app_restore','idle-grace','restored'),('whole_probe','before-release','restored')):
                for field in ('free_internal8','largest_internal8'):
                    metrics[prefix+'_'+field+'_delta']=phases[after][field]-phases[before][field] if before in phases and after in phases else None
            probes.append(metrics)
            if judgement['pass_admission']:
                idle=transactions[tx_index+1];post=next(r for r in idle['rows'] if r['type']=='status')
                pre=judgement['post_status']['status']
                settled.append(dict(stage_repeats=count,probe=number,probe_key=label,
                    idle_gap_seconds=(idle['tx_ns']-tx['last_rx_ns'])/1e9,
                    heap_free=post['heap_free'],largest_block=post['largest_block'],heap_min=post['heap_min'],
                    loop_stack_hwm_bytes=post['loop_stack_hwm_bytes'],worker_stack_hwm_bytes=post['worker_stack_hwm_bytes'],
                    heap_vs_configured=post['heap_free']-baseline['heap_free'],largest_vs_configured=post['largest_block']-baseline['largest_block'],
                    heap_idle_delta=post['heap_free']-pre['heap_free'],largest_idle_delta=post['largest_block']-pre['largest_block'],
                    step=post['step'],telemetry_drops=post['telemetry_drops'],input_drops=post['input_drops']))
    return phase_rows,probes,settled

def csv_write(path,rows):
    if not rows:return
    with Path(path).open('x',newline='',encoding='utf-8') as stream:
        writer=csv.DictWriter(stream,fieldnames=list(dict.fromkeys(k for r in rows for k in r)));writer.writeheader();writer.writerows(rows)

def table(headers,rows):
    def cell(value):return '—' if value is None else str(value).replace('|','\\|')
    return '\n'.join(['| '+' | '.join(headers)+' |','| '+' | '.join('---' for _ in headers)+' |',*['| '+' | '.join(cell(v) for v in row)+' |' for row in rows]])

def plot(path,phases,stages,label):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    figure,axes=plt.subplots(2,1,figsize=(11.4,7.2),sharex=True)
    colors=('#26708a','#bb701f','#548242')
    for index,stage in enumerate(stages):
        count=stage['requested_repeats'];rows=[r for r in phases if r['stage_repeats']==count]
        for axis,field,title in zip(axes,('free_internal8','largest_internal8'),('Free internal 8-bit heap','Largest internal 8-bit block')):
            groups=[[r[field] for r in rows if r['phase']==phase] for phase in rig.PHASES]
            x=[i for i,values in enumerate(groups) if values]
            if x:
                axis.plot(x,[statistics.median(groups[i])/1024 for i in x],marker='o',markersize=4,color=colors[index],label=f'{count}-probe stage')
                axis.fill_between(x,[min(groups[i])/1024 for i in x],[max(groups[i])/1024 for i in x],color=colors[index],alpha=.13)
            axis.set_ylabel(title+' (KiB)');axis.grid(axis='y',alpha=.25)
    handles,labels=axes[0].get_legend_handles_labels()
    if handles:figure.legend(handles,labels,loc='upper center',bbox_to_anchor=(.55,.938),ncol=min(3,len(stages)),frameon=False)
    axes[-1].set_xticks(range(len(rig.PHASES)),rig.PHASES,rotation=25,ha='right')
    figure.suptitle(label+' — phase memory observations',fontsize=14)
    figure.text(.5,.025,'Lines: stage median; shading: observed min–max. Sparse snapshots; RTOS reclamation not proven.\nPrepared cache not displayed. No FPS, optical or restored-pixel claim.',ha='center',fontsize=9)
    figure.subplots_adjust(left=.10,right=.985,top=.85,bottom=.205,hspace=.20)
    figure.savefig(path,dpi=160);plt.close(figure)

def write_report(stages,inputs,package,installation,output,label='Closed physical admission'):
    output=Path(output);rig.demand(not output.exists(),'fresh report output required');output.mkdir(parents=True)
    phases,probes,settled=rows_for(stages)
    for name,rows in (('phase-resources',phases),('probe-jobs-deltas',probes),('settled-resources',settled)):csv_write(output/(name+'.csv'),rows)
    if phases:plot(output/'phase-memory.png',phases,stages,label)
    passed=sum(s['checked']['positive_probes'] for s in stages);total=sum(s['checked']['probes'] for s in stages)
    parts=[f'# {label}',f'**{passed}/{total} admission passes across {len(stages)} closed stages.** These are finite allocation/lifecycle/public scalar observations. The prepared cache was not displayed. No FPS, optical refresh, restored physical software hash or LCD GRAM claim.',
        f"Package source `{package['source_commit']}`, full tree `{package['source_tree_sha256']}`, application `{package['image_sha256']}` ({package['image_bytes']:,} B). Successful retained install/first-frame and live selected=running VALID are bound by the strict input audits; see manifest.json for exact paths and hashes.",
        '## Stage outcomes',table(('Requested probes','Observed probes','Positive','Outcome','Resource stop reason'),[
            (s['requested_repeats'],s['checked']['probes'],s['checked']['positive_probes'],s['checked']['outcome'],', '.join(s['checked']['resource_stop_reasons']) or 'none') for s in stages]),
        'Every phase table below preserves its individual probe. CSVs retain all fields, actual request IDs and resource observations. Deltas are **after − before** in bytes: negative free-heap delta means net consumption, positive means net recovery. These are sparse observed net changes, not allocator ownership or exact TCB/stack charges. The minimum-free API sums historical per-region low-watermarks; different regions can reach those lows at different times, so the sum can be below the actual simultaneous global minimum. It is not a measured phase-specific peak-use calculation. See the bound SDK semantics note in helper_files; do not combine the sum with largest-block or stack snapshots to invent a simultaneous peak.',
        '## Configured baseline versus first phase',
        'The first before-release observation follows command admission and may differ from the earlier configured-status baseline. Preserve this gap; returning to before-release does not prove recovery to pre-probe, pre-boot or theoretical free heap. The table makes no causal attribution for a difference.',
        table(('Stage','Configured free B','Before-release free B','Free gap B','Configured largest B','Before-release largest B','Largest gap B'),[
            (s['requested_repeats'],s['data']['configured_status']['status']['heap_free'],
             next((r['free_internal8'] for r in s['checked']['judgements'][0].get('resources',[]) if r['phase']=='before-release'),None),
             next((r['free_internal8']-s['data']['configured_status']['status']['heap_free'] for r in s['checked']['judgements'][0].get('resources',[]) if r['phase']=='before-release'),None),
             s['data']['configured_status']['status']['largest_block'],
             next((r['largest_internal8'] for r in s['checked']['judgements'][0].get('resources',[]) if r['phase']=='before-release'),None),
             next((r['largest_internal8']-s['data']['configured_status']['status']['largest_block'] for r in s['checked']['judgements'][0].get('resources',[]) if r['phase']=='before-release'),None)) for s in stages]),
        '## Phase memory']
    if phases:parts.append('![Phase memory](phase-memory.png)')
    for stage in stages:
        count=stage['requested_repeats']
        for number in range(1,stage['checked']['probes']+1):
            rows=[r for r in phases if r['stage_repeats']==count and r['probe']==number]
            parts.extend((f'### Stage {count}, probe {number}',table(('Phase','Free B','Largest B','Regional low sum B','Owner HWM remaining B','Pending RX'),[
                tuple(r.get(k) for k in ('phase','free_internal8','largest_internal8','minimum_internal8','owner_stack_hwm_bytes','rx_pending_bytes')) for r in rows]) if rows else 'Rejected before begin; no phase observations.'))
    parts.extend(('## Observed allocation and restoration deltas',
        'Back requests 76,800 B; control requests 2,272 B at alignment 8; producer stack requests 8,192 B. The 344-byte StaticTask_t API size is not a measured dynamic TCB charge. Engine 4 B and Driver 64 B are static baseline types. No theoretical sum is substituted for these actual phase deltas.',
        table(('Probe','Back free Δ B','Back largest Δ B','Engine-start free Δ B','Live loan free Δ B','Engine-stop free Δ B','Back-free free Δ B','Restore free Δ B','Whole-probe free Δ B'),[
            (r['probe_key'],*[r[k] for k in ('back_allocation_free_internal8_delta','back_allocation_largest_internal8_delta','engine_start_free_internal8_delta','live_loan_free_internal8_delta','engine_stop_free_internal8_delta','back_free_free_internal8_delta','app_restore_free_internal8_delta','whole_probe_free_internal8_delta')]) for r in probes]),
        '## Job completion and remaining stack',table(('Probe','Classification','Accepted','Completed','Contexts','Promoted','Sequence','Prepared frame','Producer HWM B','Sync errors'),[
            tuple(r.get(k) for k in ('probe_key','classification','accepted_jobs','completed_jobs','completed_contexts','promoted_jobs','front_sequence','prepared_frame','producer_stack_hwm_bytes','sync_errors')) for r in probes]),
        'A successful owner-memory completion ACK/join precedes Engine destruction, back free and App restoration. FreeRTOS owns its separate task stack/TCB after exit; the 20 ms idle-grace observation and later sparse heap samples do not prove exactly when deferred RTOS reclamation occurred. HWM means remaining bytes, not stack used.',
        '## Settled repeat stability',table(('Probe','Idle gap s','Free B','Largest B','Regional low sum B','Free vs configured B','Largest vs configured B','Free idle Δ B','Largest idle Δ B','App frame'),[
            tuple(r.get(k) for k in ('probe_key','idle_gap_seconds','heap_free','largest_block','heap_min','heap_vs_configured','largest_vs_configured','heap_idle_delta','largest_idle_delta','step')) for r in settled]),
        'Settled snapshots follow at least one second without host TX. Three strictly descending free-heap values **or** largest-block values stop progression; a stop is diagnostic evidence rather than proof of a leak. No instantaneous equality, byte-perfect reclamation or long endurance is inferred. All raw phase values and idle deltas remain available.',
        '## Restoration and limits',
        'The strict audits require all public controls preserved and paused App frame 0, not camera-time continuity. Pre/post public x/y are observed at five decimals; saved-end parameters at six decimals must agree within 5.6e-6. They are not raw float bits. Native restoration tests and successful scalar/frame-0 telemetry do not observe the restored device pixels.',
        'The probe has no physical frame-0 software hash or LCD GRAM capture. A later bench reselects/reinitializes the scene and cannot establish what restore left behind. No UART, touch or OTA command is allowed during the arena loan; host timeout does not cancel firmware. Negative or uncertain closure must stop further operations. This report does not qualify active front leases, displayed asynchronous overlap, touch during the loan, optical cadence or long endurance.',
        '## Provenance',
        'The reporter reruns the frozen strict analyzer and compares the complete saved analysis, raw transactions, derived summaries, prior-run chain and full package/install identity. It checks every input hash again after writing. No raw source or capture is modified. The manifest binds report/helper and reused analyzer inputs independently of earlier frozen receipts.'))
    (output/'REPORT.md').write_text('\n\n'.join(parts)+'\n',encoding='utf-8')
    for record in inputs:rig.demand(observed(record['path'])==record,'input changed during reporting '+record['path'])
    helpers=[Path(__file__).resolve(),HERE/'SDK-MINIMUM-SCOPE.md',RIG/'admission_rig.py',RIG/'capture.py',RIG/'analyze.py']
    outputs=[p for p in output.iterdir() if p.is_file()]
    rig.atomic_json(output/'manifest.json',dict(schema=1,label=label,scope='Offline finite admission/lifecycle/resources/public frame0 report; no pixels/FPS',
        package=package,installation=installation,input_files=inputs,helper_files=[observed(p) for p in helpers],
        output_files=[observed(p) for p in outputs],positive_probes=passed,total_probes=total,phase_rows=len(phases),settled_rows=len(settled)))
    return dict(positive_probes=passed,total_probes=total,phase_rows=len(phases),settled_rows=len(settled))

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--capture',type=Path,action='append',required=True)
    parser.add_argument('--analysis',type=Path,action='append',required=True);parser.add_argument('--package',type=Path,required=True)
    parser.add_argument('--install-receipt',type=Path,required=True);parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();package=rig.load_package(args.package);installation=rig.core.verify_install(args.install_receipt,package)
    stages,inputs=verify(args.capture,args.analysis,package,installation)
    inputs.extend(observed(p) for p in (args.install_receipt,args.package/'manifest.json',args.package/'firmware/firmware.bin'))
    result=write_report(stages,inputs,package,installation,args.output)
    print(json.dumps(result,sort_keys=True)+'; offline only; no ports')

if __name__=='__main__':main()
