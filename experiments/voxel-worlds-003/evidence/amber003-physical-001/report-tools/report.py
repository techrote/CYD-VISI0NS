"""Offline Amber report: strictly revalidate closed evidence; write fresh outputs."""
from __future__ import annotations
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import amber_rig as rig
import analyze as strict

LABELS = dict(zip(rig.VARIANTS, ('Cache', 'Cache + math', 'Cache + math + worker')))


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def verify(capture, analysis_path, package_path):
    capture, analysis_path = Path(capture).resolve(), Path(analysis_path).resolve()
    result_path, uart_path = capture / 'results.json', capture / 'uart.jsonl'
    initial_hashes = {str(p): digest(p) for p in (analysis_path, result_path, uart_path)}
    analysis = json.loads(analysis_path.read_text(encoding='utf-8'))
    rig.demand(analysis.get('outcome') == 'TIMING_AND_NATIVE_EVIDENCE_VALID', 'strict valid analysis required')
    package = rig.load_package(package_path)
    rig.demand(analysis.get('package') == package, 'analysis/package identity differs')
    def bind(path,expected):
        path=Path(path).resolve();observed=digest(path)
        rig.demand(observed==expected,'bound input changed: '+str(path));initial_hashes[str(path)]=observed
    bind(Path(package['path'])/'manifest.json',package['manifest_sha256'])
    bind(Path(package['path'])/'firmware/firmware.bin',package['image_sha256'])
    rig.demand(analysis.get('results_sha256') == digest(result_path), 'analysis/results hash differs')
    rig.demand(analysis.get('uart_sha256') == digest(uart_path), 'analysis/UART hash differs')
    installation = analysis['installation']
    rig.demand(rig.core.verify_install(installation['path'], package) == installation, 'installation receipt changed')
    bind(installation['path'],installation['sha256'])
    native, index, record = rig.native_manifest(analysis['native_oracles']['path'], package)
    rig.demand(record == analysis['native_oracles'], 'native manifest changed')
    bind(record['path'],record['sha256'])
    native_root=Path(record['path']).parent
    if 'native_commands_sha256' in native:
        bind(native_root/'native-commands.jsonl',native['native_commands_sha256'])
    for row in native.get('records',[]):
        for field in ('png','rgb565le'):bind(native_root/row[field],row[field+'_sha256'])
    for path in (Path(__file__),Path(rig.__file__),Path(strict.__file__),Path(rig.core.__file__),Path(rig.native_helpers.__file__)):
        initial_hashes[str(path.resolve())]=digest(path)
    data = json.loads(result_path.read_text(encoding='utf-8'))
    profile = data['profile']
    rig.demand(profile == native.get('profile') == analysis.get('profile'), 'profile mismatch')
    rig.demand(data.get('rig_installation') == installation, 'capture/installation differs')
    rig.demand(data.get('raw_uart_sha256') == digest(uart_path), 'capture/UART hash differs')
    if profile == 'fixed':
        rig.demand(data.get('native_oracles') == record, 'fixed capture/native binding differs')
    else:
        rig.demand(native.get('capture_results_sha256') == digest(result_path) and
                   native.get('capture_uart_sha256') == digest(uart_path), 'trace oracle binds different capture')
    replay = strict.audit(data, package, rig.raw_uart(uart_path, profile), index)
    for key, value in replay.items():
        rig.demand(analysis.get(key) == value, 'analysis replay differs: ' + key)
    rig.demand(all(digest(p) == value for p, value in initial_hashes.items()), 'input changed during replay')
    return dict(data=data, analysis=analysis, package=package, initial_hashes=initial_hashes,
                analysis_path=str(analysis_path), capture_path=str(capture))


def repeats(bundle):
    rows = []
    for c in bundle['data']['cohorts']:
        row = {key: c['case'][key] for key in rig.KEYS}
        row.update(abba_slot=c['case']['abba_slot'], request_id=c['begin']['request_id'],
                   final_App_steps=c['end']['app_step_end'], frame_hash=c['end']['frame_hash'],
                   state_hash=c['end']['state_hash'], **rig.summary(c['samples']))
        status = c['post_status']['status']
        row.update(post_loop_stack_hwm_bytes=status['loop_stack_hwm_bytes'],
                   post_worker_stack_hwm_bytes=status['worker_stack_hwm_bytes'],
                   telemetry_drops_baseline=c['case']['telemetry_drops_baseline'],
                   telemetry_drops_end=c['end']['telemetry_drops'],
                   external_commands=c['end']['external_commands'])
        if bundle['data']['profile'] == 'trace':
            b, e = c['begin'], c['end']
            row.update(warmup_steps=e['app_step_collect_begin'],
                measured_dropped_steps=e['dropped_steps_end']-e['dropped_steps_collect_begin'],
                measured_clamped_simulation_us=e['clamped_simulation_us_end']-e['clamped_simulation_us_collect_begin'],
                whole_trace_dropped_steps=e['dropped_steps_end']-b['dropped_steps_begin'],
                whole_trace_clamped_simulation_us=e['clamped_simulation_us_end']-b['clamped_simulation_us_begin'])
        rows.append(row)
    return rows


def repeat_pairs(rows):
    groups = {}
    for row in rows:
        key = (row['trial_variant'], row['bench_steps'], row['cap_fps'], row['repeat'])
        groups.setdefault(key, {})[row['arm']] = row
    pairs = []
    for key, modes in sorted(groups.items()):
        a, b = modes['reference'], modes['candidate']
        pairs.append(dict(trial_variant=key[0], bench_steps=key[1], cap_fps=key[2], repeat=key[3],
            reference_p50_us=a['interval_p50_us'], candidate_p50_us=b['interval_p50_us'],
            reference_p95_us=a['interval_p95_us'], candidate_p95_us=b['interval_p95_us'],
            reference_max_us=a['interval_max_us'], candidate_max_us=b['interval_max_us'],
            reference_average_fps=a['average_fps'], candidate_average_fps=b['average_fps'],
            p50_reduction_percent=100*(1-b['interval_p50_us']/a['interval_p50_us']),
            reference_supplied_steps=a['supplied_simulation_steps'], candidate_supplied_steps=b['supplied_simulation_steps'],
            reference_final_App_steps=a['final_App_steps'], candidate_final_App_steps=b['final_App_steps']))
    return pairs


def write_csv(path, rows):
    if rows:
        with path.open('x', encoding='utf-8', newline='') as stream:
            writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
            writer.writeheader(); writer.writerows(rows)


def plots(output, bundle):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    import numpy as np
    def save(fig,path,footer):
        fig.canvas.draw();renderer=fig.canvas.get_renderer();box=footer.get_window_extent(renderer)
        rig.demand(all(not box.overlaps(axis.get_tightbbox(renderer)) for axis in fig.axes), 'plot footer overlaps labels')
        if fig._suptitle is not None:
            title=fig._suptitle.get_window_extent(renderer)
            rig.demand(all(not title.overlaps(legend.get_window_extent(renderer)) for legend in fig.legends), 'plot legend overlaps title')
        fig.savefig(path,dpi=150)
    profile = bundle['data']['profile']; rows = bundle['analysis']['groups']
    conditions = (1, 4) if profile == 'fixed' else (0, 30)
    condition_key = 'bench_steps' if profile == 'fixed' else 'cap_fps'
    def select(variant, condition, arm):
        found = [r for r in rows if r['trial_variant']==variant and r[condition_key]==condition and r['arm']==arm]
        rig.demand(len(found)==1 and found[0]['samples']==192, 'plot group/sample contract differs')
        return found[0]
    colors = ('#536475', '#d46b23')
    fig, axes = plt.subplots(1, 3, figsize=(14, 5.2))
    x = np.arange(2); width=.34
    for axis, variant in zip(axes, rig.VARIANTS):
        highest = 0
        for offset, arm, color in zip((-.5,.5), ('reference','candidate'), colors):
            groups = [select(variant, c, arm) for c in conditions]
            values = [r['interval_p50_us']/1000 if profile=='fixed' else r['average_fps'] for r in groups]
            highest=max(highest,*values)
            bars=axis.bar(x+offset*width,values,width,label=arm.title(),color=color)
            for bar,value,row in zip(bars,values,groups):
                label=f'{value:.2f}' if profile=='fixed' else f'{value:.2f}\n{row["supplied_simulation_steps"]} steps'
                axis.annotate(label,(bar.get_x()+bar.get_width()/2,value),xytext=(0,4),
                              textcoords='offset points',ha='center',va='bottom',fontsize=8)
        deadline=1000/12 if profile=='fixed' else 12
        axis.axhline(deadline,color='#9c3030',ls='--',lw=1,label='12 FPS deadline' if profile=='fixed' else '12 FPS reference')
        axis.set_ylim(0,max(highest*1.25,deadline*1.16));axis.set_xticks(x)
        axis.set_xticklabels([f'N={c}' if profile=='fixed' else f'cap={c}' for c in conditions])
        axis.set_title(LABELS[variant]);axis.grid(axis='y',alpha=.2);axis.set_axisbelow(True)
    axes[0].set_ylabel('Complete interval P50 (ms)' if profile=='fixed' else 'Average presentation FPS')
    handles,labels=axes[0].get_legend_handles_labels();fig.legend(handles,labels,loc='upper center',ncol=3,bbox_to_anchor=(.5,.91))
    fig.suptitle('Amber003: equal supplied work' if profile=='fixed' else 'Amber003: ordinary scheduler throughput',fontsize=15,y=.98)
    foot=('192 measured intervals per bar (two 96-present repeats); fixed supplied steps per present.\n'
          'Full native pixels/state verified. Firmware timing; optical refresh and endurance unmeasured.' if profile=='fixed' else
          '192 measured intervals per bar; labels show total supplied simulation steps. Ordinary modes naturally reach different camera states.\n'
          'Average FPS = total presents / summed intervals. Native final endpoints verified; optical refresh and endurance unmeasured.')
    footer=fig.text(.02,.035,foot,fontsize=9,va='bottom');fig.subplots_adjust(left=.07,right=.99,top=.78,bottom=.24,wspace=.22)
    save(fig,output/'cadence.png',footer);plt.close(fig)
    fields=('sim_us','raster_us','prepare_us','wait_us','interval')
    fig,axes=plt.subplots(2,3,figsize=(14,8))
    for column,variant in enumerate(rig.VARIANTS):
        for row,condition in enumerate(conditions):
            axis=axes[row,column];x=np.arange(len(fields))
            for offset,arm,color in zip((-.5,.5),('reference','candidate'),colors):
                group=select(variant,condition,arm)
                values=[group['interval_p50_us']/1000 if field=='interval' else group[field+'_p50']/1000 for field in fields]
                axis.bar(x+offset*width,values,width,color=color,label=arm.title())
            axis.set_xticks(x);axis.set_xticklabels(('Update','Raster','Prepare','Wait','Interval'),rotation=25,ha='right',fontsize=9)
            axis.set_title(LABELS[variant]+(' · N=' if profile=='fixed' else ' · cap=')+str(condition),fontsize=11)
            axis.grid(axis='y',alpha=.2);axis.set_axisbelow(True)
            if column==0:axis.set_ylabel('P50 (ms)')
    handles,labels=axes[0,0].get_legend_handles_labels();fig.legend(handles,labels,loc='upper center',ncol=2,bbox_to_anchor=(.5,.94))
    fig.suptitle('Amber003 phase observations',fontsize=15,y=.99)
    footer=fig.text(.02,.025,'Phase medians overlap and must not be added. Complete interval is measured separately.\n'
             'Trace modes may perform different work per present; use repeats.csv for steps, endpoints, counters and tails.',fontsize=9,va='bottom')
    fig.subplots_adjust(left=.07,right=.99,top=.86,bottom=.15,hspace=.55,wspace=.22)
    save(fig,output/'phase-medians.png',footer);plt.close(fig)


def table(headers, rows):
    return '\n'.join(['| '+' | '.join(headers)+' |','|'+'|'.join('---' for _ in headers)+'|']+
                     ['| '+' | '.join(str(value) for value in row)+' |' for row in rows])


def markdown(output, bundle, repeated, pairs):
    data,analysis,package = (bundle[key] for key in ('data','analysis','package'))
    profile=analysis['profile'];groups=analysis['groups']; comparisons=analysis['comparisons']
    def condition(row):return 'N'+str(row['bench_steps']) if profile=='fixed' else 'cap'+str(row['cap_fps'])
    def paired_groups(comparison):
        matches=[g for g in groups if g['trial_variant']==comparison['trial_variant'] and
                 g['bench_steps']==comparison['bench_steps'] and g['cap_fps']==comparison['cap_fps']]
        return next(g for g in matches if g['arm']=='reference'),next(g for g in matches if g['arm']=='candidate')
    def link(path):
        try:return os.path.relpath(path,output).replace('\\','/')
        except ValueError:return Path(path).as_posix()
    lines=['# Amber003 '+('equal-work' if profile=='fixed' else 'ordinary playback')+' results','',
      f"Strict evidence replay PASS: **{analysis['cohorts']} cohorts / {analysis['samples']:,} measured presents**, "
      'with exact native final-frame and state checks. Every pooled bar/group has two96-present repeats (192 samples).','',
      ('Fixed N supplies identical sequential contexts to each implementation and ends at126 or504 App steps.' if profile=='fixed' else
       'Ordinary traces execute the real accumulator/cap/clamp/drop path. Implementations naturally perform different numbers of steps per present and may finish at different camera states; each actual endpoint has its own exact native oracle.'),'',
      'Reference is preserved `stormglass-v2m`; candidates are separately selectable exact cache, math and worker paths. '
      'All use native320×240, arena101376, preset0, palette1, seed0x414d4252, parameters(.5,.5), horizon auto, '
      'HUD/damage off, batch1/prepare1, window16, CPU240/LCD40 MHz, appO3/dependenciesO2. '
      'Only the worker alias supports parallel update; raster and compute requests are1 throughout.','',
      '## Complete cadence and tails','',
      'Each trial retains its own reference A/B/B/A group. Repeated reference captures are never pooled across different candidate trials.','']
    headers=('Candidate','Work','P50 ms ref→cand','P95 ms ref→cand','P99 ms ref→cand','Max ms ref→cand','P50 reduction','Average FPS ref→cand')
    rows=[]
    for c in comparisons:
        a,b=paired_groups(c)
        rows.append((LABELS[c['trial_variant']],condition(c),
          *[f'{a[key]/1000:.3f}→{b[key]/1000:.3f}' for key in ('interval_p50_us','interval_p95_us','interval_p99_us','interval_max_us')],
          f"{c['reference_to_candidate_reduction_percent']:+.2f}%",f"{a['average_fps']:.2f}→{b['average_fps']:.2f}"))
    lines.extend([table(headers,rows),'','![Complete cadence](cadence.png)','',
      'Positive reduction means lower candidate P50; negative means the candidate is slower. Average FPS is '
      'total presents divided by summed complete intervals; peak and median FPS are retained separately in the CSVs.','',
      '## Repeat direction','',table(('Candidate','Work','Repeat','P50 ms ref→cand','P50 reduction','P95 ms ref→cand','Max ms ref→cand'),
       [(LABELS[r['trial_variant']],condition(r),r['repeat'],f"{r['reference_p50_us']/1000:.3f}→{r['candidate_p50_us']/1000:.3f}",
         f"{r['p50_reduction_percent']:+.2f}%",f"{r['reference_p95_us']/1000:.3f}→{r['candidate_p95_us']/1000:.3f}",
         f"{r['reference_max_us']/1000:.3f}→{r['candidate_max_us']/1000:.3f}") for r in pairs]),'',
      'Repeat0 compares A then B; repeat1 compares B then A. These are short repeated observations, not confidence intervals.','',
      '## Phases and resources','','![Phase medians](phase-medians.png)','',
      'Update, raster, prepare, submission and wait observations can overlap. Their percentiles must not be added '
      'to predict complete cadence. Full P50/P95/P99/max phase observations are in `groups.csv` and `repeats.csv`. '
      'The full RGB565 payload is153,600 bytes; at40 MHz its ideal wire time is30.720 ms before command/setup costs.','',
      table(('Candidate trial','Work','Arm','Supplied steps /192 presents','Minimum heap B','Minimum block B','Observed ≥12 FPS','Observed ≥28 FPS'),
       [(LABELS[g['trial_variant']],condition(g),g['arm'],g['supplied_simulation_steps'],g['min_heap_free'],g['min_largest_block'],
         f"{g['passes_12fps']}/192",f"{g['passes_28fps']}/192") for g in groups]),'',
      'Per-repeat ending App frame/hash, loop/worker stack high-water bytes, minimum sampled heap/block, all phases '
      'and telemetry/external-command counts are retained in `repeats.csv`. These observations do not establish a '
      'long-run minimum or recover the true transient heap/stack minimum between samples.',''] )
    if profile=='trace':
        lines.extend(['## Ordinary simulation accounting','',table(('Candidate trial','Work','Arm','Repeat','Warmup steps','Measured steps','Final App step','Dropped steps /96','Clamped ms /96'),
         [(LABELS[r['trial_variant']],condition(r),r['arm'],r['repeat'],r['warmup_steps'],r['supplied_simulation_steps'],r['final_App_steps'],
           r['measured_dropped_steps'],f"{r['measured_clamped_simulation_us']/1000:.3f}") for r in repeated]),'',
          'Drops/clamps above cover the96 measured presents. Whole-trace counters, including warmup, remain separate CSV fields.',''])
    mixed=0
    for c in comparisons:
        values=[p['p50_reduction_percent'] for p in pairs if all(p[k]==c[k] for k in ('trial_variant','bench_steps','cap_fps'))]
        mixed+=int(any(v>0 for v in values) and any(v<0 for v in values))
    slower=sum(c['reference_to_candidate_reduction_percent']<0 for c in comparisons)
    worse_tails=sum(paired_groups(c)[1]['interval_p95_us']>paired_groups(c)[0]['interval_p95_us'] for c in comparisons)
    lines.extend(['## Negative findings and limits','',
      f'{slower}/{len(comparisons)} candidate groups have slower pooled P50; {worse_tails}/{len(comparisons)} have worse pooled P95; '
      f'{mixed}/{len(comparisons)} have mixed P50 repeat directions. Zero or negative improvements are preserved. '
      'Reference→cache includes the shared column-range refactoring; these comparisons do not isolate only cache work. '
      'Worker-versus-reference includes math changes as well as concurrency; worker compute0→1 remains a separate experiment.','',
      'Exact software endpoint equality and UART cadence do not measure LCD GRAM, panel scanout, tearing, optical refresh, '
      'owner motion acceptance, other presets/control extremes or sustained endurance. A faster update with unchanged '
      'complete cadence supplies fidelity headroom rather than a proven FPS gain. No resolution/detail/colour cut or clock increase is involved.','',
      '## Provenance','',f"Source `{package['source_commit']}`; firmware tree `{package['source_tree_sha256']}`; "
      f"app SHA256 `{package['image_sha256']}` ({package['image_bytes']:,} bytes).",'',
      f"Inputs: [strict analysis](<{link(bundle['analysis_path'])}>), [results](<{link(Path(bundle['capture_path'])/'results.json')}>), "
      f"[raw UART](<{link(Path(bundle['capture_path'])/'uart.jsonl')}>), [package manifest](<{link(Path(package['path'])/'manifest.json')}>).",'',
      'The report manifest binds these inputs, installation/native receipts, reporter source and every output hash. '
      'This report was generated offline from closed captures; the reporter never opens a serial port.',''])
    (output/'REPORT.md').write_text('\n'.join(lines),encoding='utf-8',newline='\n')


def generate(bundle, output):
    output=Path(output).resolve();output.mkdir(parents=True,exist_ok=False)
    repeated=repeats(bundle);pairs=repeat_pairs(repeated)
    write_csv(output/'groups.csv',bundle['analysis']['groups'])
    write_csv(output/'comparisons.csv',bundle['analysis']['comparisons'])
    write_csv(output/'repeats.csv',repeated);write_csv(output/'repeat-comparisons.csv',pairs)
    write_csv(output/'trace-counters.csv',bundle['analysis']['trace_counters'])
    plots(output,bundle);markdown(output,bundle,repeated,pairs)
    rig.demand(all(digest(p)==value for p,value in bundle['initial_hashes'].items()),'input changed during reporting')
    manifest=dict(outcome='VERIFIED_OFFLINE_REPORT',profile=bundle['data']['profile'],
       source_package=bundle['package'],analysis_path=bundle['analysis_path'],capture_path=bundle['capture_path'],
       input_sha256=bundle['initial_hashes'],installation=bundle['analysis']['installation'],
       native_oracles=bundle['analysis']['native_oracles'],
       reporter_sha256={str(p):digest(p) for p in (Path(__file__),Path(rig.__file__),Path(strict.__file__))},
       output_sha256={p.name:digest(p) for p in sorted(output.iterdir()) if p.is_file()},
       scope='Closed UART/software/native-oracle evidence; no new hardware execution, optical cadence or endurance claim')
    (output/'report-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n')
    return manifest


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--capture',type=Path,required=True);p.add_argument('--analysis',type=Path,required=True)
    p.add_argument('--package',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    args=p.parse_args();bundle=verify(args.capture,args.analysis,args.package)
    manifest=generate(bundle,args.output)
    print(f"PASS {manifest['profile']}: strict replay and fresh report/CSV/plots; no UART")


if __name__=='__main__':main()
