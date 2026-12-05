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
import followup_rig as rig
import analyze as strict

LABELS={'cache-to-math':'Cache → math (compute0 → 0)','worker-compute':'Worker compute0 → 1'}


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
    grouped={}
    for row in rows:
        key=tuple(row[k] for k in ('study','preset','bench_steps','repeat'))
        grouped.setdefault(key,{})[row['arm']]=row
    pairs=[]
    for key,modes in sorted(grouped.items()):
        a,b=modes['reference'],modes['candidate']
        pairs.append(dict(study=key[0],preset=key[1],bench_steps=key[2],repeat=key[3],
            reference_scene=a['scene'],candidate_scene=b['scene'],reference_compute=a['compute'],candidate_compute=b['compute'],
            reference_p50_us=a['interval_p50_us'],candidate_p50_us=b['interval_p50_us'],
            reference_p95_us=a['interval_p95_us'],candidate_p95_us=b['interval_p95_us'],
            reference_p99_us=a['interval_p99_us'],candidate_p99_us=b['interval_p99_us'],
            reference_max_us=a['interval_max_us'],candidate_max_us=b['interval_max_us'],
            reference_average_fps=a['average_fps'],candidate_average_fps=b['average_fps'],
            p50_reduction_percent=100*(1-b['interval_p50_us']/a['interval_p50_us']),
            reference_supplied_steps=a['supplied_simulation_steps'],candidate_supplied_steps=b['supplied_simulation_steps'],
            reference_final_App_steps=a['final_App_steps'],candidate_final_App_steps=b['final_App_steps']))
    return pairs


def context_report(directory,package):
    directory=Path(directory).resolve();path=directory/'report-manifest.json'
    manifest=json.loads(path.read_text(encoding='utf-8'))
    rig.demand(manifest.get('outcome')=='VERIFIED_OFFLINE_REPORT' and manifest.get('source_package')==package,
               'initial report is not verified same-image evidence')
    hashes={str(path):digest(path),**manifest['input_sha256']}
    for name,expected in manifest['output_sha256'].items():hashes[str(directory/name)]=expected
    rig.demand(all(digest(p)==h for p,h in hashes.items()),'initial report proof changed')
    analysis_path=manifest['analysis_path']
    rig.demand(str(Path(analysis_path).resolve()) in hashes,'initial analysis not bound')
    analysis=json.loads(Path(analysis_path).read_text(encoding='utf-8'))
    rig.demand(analysis.get('outcome')=='TIMING_AND_NATIVE_EVIDENCE_VALID' and analysis.get('package')==package,
               'initial analysis is not valid same-image evidence')
    return dict(directory=str(directory),profile=manifest['profile'],manifest_sha256=digest(path),
                bound_sha256=hashes,analysis=analysis)


def write_csv(path,rows):
    if rows:
        with path.open('x',encoding='utf-8',newline='') as stream:
            writer=csv.DictWriter(stream,fieldnames=list(rows[0]));writer.writeheader();writer.writerows(rows)


def plots(output,bundle):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    import numpy as np
    groups=bundle['analysis']['groups'];colors=('#536475','#d46b23');width=.35
    def select(study,preset,n,arm):
        rows=[g for g in groups if (g['study'],g['preset'],g['bench_steps'],g['arm'])==(study,preset,n,arm)]
        rig.demand(len(rows)==1 and rows[0]['samples']==192,'plot group/sample contract differs')
        return rows[0]
    def save(fig,path,footer):
        fig.canvas.draw();renderer=fig.canvas.get_renderer();foot=footer.get_window_extent(renderer)
        rig.demand(all(not foot.overlaps(a.get_tightbbox(renderer)) for a in fig.axes),'plot footer overlaps labels')
        for axis in fig.axes:
            boxes=[text.get_window_extent(renderer) for text in axis.texts]
            rig.demand(all(not a.overlaps(b) for i,a in enumerate(boxes) for b in boxes[i+1:]),'bar labels overlap')
        rig.demand(all(not fig._suptitle.get_window_extent(renderer).overlaps(l.get_window_extent(renderer)) for l in fig.legends),'plot title/legend overlap')
        fig.savefig(path,dpi=150)
    conditions=[(p,n) for p in rig.PRESETS for n in rig.BENCH_STEPS]
    fig,axes=plt.subplots(1,2,figsize=(15,5.8),sharey=True);x=np.arange(6)
    highest=max(g['interval_p50_us']/1000 for g in groups)
    for axis,study in zip(axes,rig.STUDIES):
        for offset,arm,color in zip((-.5,.5),('reference','candidate'),colors):
            rows=[select(study,p,n,arm) for p,n in conditions];values=[r['interval_p50_us']/1000 for r in rows]
            bars=axis.bar(x+offset*width,values,width,color=color,label=arm.title())
            for bar,value,row in zip(bars,values,rows):
                axis.annotate(f'{value:.2f}',
                    (bar.get_x()+bar.get_width()/2,value),xytext=(0,4),textcoords='offset points',ha='center',fontsize=8)
        axis.axhline(1000/12,color='#9c3030',ls='--',lw=1,label='12 FPS deadline')
        axis.set_ylim(0,max(highest*1.3,(1000/12)*1.16));axis.set_xticks(x)
        axis.set_xticklabels([f'P{p} · N{n}' for p,n in conditions],rotation=25,ha='right')
        axis.set_title(LABELS[study]);axis.grid(axis='y',alpha=.2);axis.set_axisbelow(True)
    axes[0].set_ylabel('Complete interval P50 (ms)')
    handles,labels=axes[0].get_legend_handles_labels();fig.legend(handles,labels,loc='upper center',ncol=3,bbox_to_anchor=(.5,.92))
    fig.suptitle('Amber follow-up: two independent equal-work studies',fontsize=15,y=.99)
    footer=fig.text(.02,.03,'192 measured intervals per bar; height and labels show P50 ms. Full average/median/peak FPS are retained in tables and CSVs.\n'
        'Each study/preset/N retains its own A/B/B/A references. Exact native endpoints126/504; no optical cadence or endurance claim.',fontsize=9,va='bottom')
    fig.subplots_adjust(left=.06,right=.99,top=.79,bottom=.25,wspace=.12);save(fig,output/'cadence.png',footer);plt.close(fig)
    fields=('sim_us','raster_us','prepare_us','wait_us','interval')
    fig,axes=plt.subplots(3,2,figsize=(15,10),sharey=True);highest=0
    for r,preset in enumerate(rig.PRESETS):
        for c,study in enumerate(rig.STUDIES):
            axis=axes[r,c];x=np.arange(5)
            for offset,arm,color in zip((-.5,.5),('reference','candidate'),colors):
                group=select(study,preset,1,arm)
                values=[group['interval_p50_us']/1000 if f=='interval' else group[f+'_p50']/1000 for f in fields]
                highest=max(highest,*values);axis.bar(x+offset*width,values,width,color=color,label=arm.title())
            axis.set_xticks(x);axis.set_xticklabels(('Update','Raster','Prepare','Wait','Interval'),rotation=20,ha='right',fontsize=9)
            axis.set_title(LABELS[study]+f' · P{preset}',fontsize=11)
            axis.grid(axis='y',alpha=.2);axis.set_axisbelow(True)
            if c==0:axis.set_ylabel('P50 (ms)')
    for axis in axes.flat:axis.set_ylim(0,highest*1.15)
    handles,labels=axes[0,0].get_legend_handles_labels();fig.legend(handles,labels,loc='upper center',ncol=2,bbox_to_anchor=(.5,.955))
    fig.suptitle('Amber follow-up phase observations · N1',fontsize=15,y=.995)
    footer=fig.text(.02,.02,'Phase medians overlap and must not be added; complete interval is independently measured.\n'
        'This figure shows N1. Both N1/N4 full phases/tails/resources are retained in groups.csv and repeats.csv.',fontsize=9,va='bottom')
    fig.subplots_adjust(left=.06,right=.99,top=.88,bottom=.12,hspace=.62,wspace=.15)
    save(fig,output/'phase-medians-N1.png',footer);plt.close(fig)


def table(headers,rows):
    return '\n'.join(['| '+' | '.join(headers)+' |','|'+'|'.join('---' for _ in headers)+'|']+
                     ['| '+' | '.join(str(v) for v in row)+' |' for row in rows])


def markdown(output,bundle,rows,pairs,contexts):
    a=bundle['analysis'];package=bundle['package'];groups=a['groups'];comps=a['comparisons']
    def group(c,arm):return next(g for g in groups if (g['study'],g['preset'],g['bench_steps'],g['arm'])==(c['study'],c['preset'],c['bench_steps'],arm))
    def link(path):return os.path.relpath(path,output).replace('\\','/')
    short={'cache-to-math':'Cache → math','worker-compute':'Worker off → on'}
    summary=[]
    for c in comps:
        x,y=group(c,'reference'),group(c,'candidate')
        summary.append((short[c['study']],c['preset'],c['bench_steps'],f"{c['reference_compute']}→{c['candidate_compute']}",
            *[f"{x[k]/1000:.3f}→{y[k]/1000:.3f}" for k in ('interval_p50_us','interval_p95_us','interval_p99_us','interval_max_us')],
            f"{c['reference_to_candidate_reduction_percent']:+.2f}%",f"{x['average_fps']:.2f}→{y['average_fps']:.2f}"))
    lines=['# Amber003 follow-up: isolated arithmetic and worker studies','',
      f"Strict replay PASS: **{a['cohorts']} cohorts / {a['samples']:,} timed intervals /48 exact cohort-final image/state pairs**. "
      'The24 pooled groups and12 comparisons preserve study, preset, N and actual compute. Presets0/1/2 are covered; other controls remain fixed.','',
      '| Study | Reference A | Candidate B | Actual compute A→B |','|---|---|---|---|',
      '| Arithmetic | amber003-cache | amber003-math | 0→0 |',
      '| Worker | amber003-worker | amber003-worker | 0→1 |','',
      'Each study/preset/N uses A/B/B/A,30 warmup and96 measured presents per cohort. Each arm pools two repeats (192 intervals), '
      'without sharing reference captures between studies or presets. All supplied contexts remain: N1/N4 end at126/504 App steps. '
      'The24 fresh native keys cover four aliases, all presets and both endpoints, with compute0/1 and cross-alias exact RGB565/state equality.','',
      'Settings: native320×240, arena101376, window16, CPU240/LCD40 MHz, appO3/dependenciesO2, seed0x414d4252, palette1, '
      'parameters(.5,.5), horizon auto, batch1/prepare1, raster1, cap0, HUD/damage off. Worker capability remains true at compute0; cache/math remain serial.','',
      '## Complete cadence and tails','',
      table(('Study','Preset','N','Compute A→B','P50 ms A→B','P95 ms A→B','P99 ms A→B','Max ms A→B','P50 reduction','Average FPS A→B'),summary),'',
      '![Complete cadence](cadence.png)','',
      'Positive reduction means a lower candidate P50. Average FPS is total presents divided by summed intervals; '
      'median/peak FPS remain in CSV. These are firmware presentation intervals, not optical refresh.','',
      '## Both repeat directions','',
      table(('Study','Preset','N','Repeat','Compute A→B','P50 ms A→B','P50 reduction','P95 ms A→B','P99 ms A→B','Max ms A→B'),
       [(short[r['study']],r['preset'],r['bench_steps'],r['repeat'],f"{r['reference_compute']}→{r['candidate_compute']}",
         f"{r['reference_p50_us']/1000:.3f}→{r['candidate_p50_us']/1000:.3f}",f"{r['p50_reduction_percent']:+.2f}%",
         *[f"{r['reference_'+field+'_us']/1000:.3f}→{r['candidate_'+field+'_us']/1000:.3f}" for field in ('p95','p99','max')]) for r in pairs]),'',
      'Repeat0 compares A then B; repeat1 compares B then A. These short repeats are not confidence intervals. '
      'Per-cohort full phase/tail/FPS, final hashes and supplied steps remain in repeats.csv.','',
      '## Phases, work and resources','','![Phase observations at N1](phase-medians-N1.png)','',
      'N1 is shown; both N1/N4 full phase P50/P95/P99/max remain in groups.csv and repeats.csv. Update, raster, prepare, submit '
      'and wait observations overlap and must not be added. Complete interval is measured separately. Native RGB565 sends153600 bytes, '
      'with ideal30.720 ms wire time at40 MHz before setup.','',
      table(('Study','Preset','N','Arm','Compute','Steps /192 intervals','Minimum heap B','Minimum block B','≥12 FPS','≥28 FPS'),
       [(short[g['study']],g['preset'],g['bench_steps'],g['arm'],g['compute'],g['supplied_simulation_steps'],g['min_heap_free'],g['min_largest_block'],
         f"{g['passes_12fps']}/192",f"{g['passes_28fps']}/192") for g in groups]),'',
      'Ending loop/worker stack watermarks, heap/block minima, telemetry drops and external commands remain per cohort in repeats.csv. '
      'Watermarks are cumulative observations, not per-call consumption. Fixed work does not measure ordinary scheduler drops/clamps.','']
    for study in rig.STUDIES:
        values=[c['reference_to_candidate_reduction_percent'] for c in comps if c['study']==study]
        lines.append(f"Observed {short[study]} complete-P50 reduction: **{min(values):.2f}–{max(values):.2f}%** across all presets/N.")
    lines.extend(['','## Relation to the preceding reports','',
      'The initial fixed report compares preserved current M against cache, math and worker at preset0, with compute1 requested throughout. '
      'This follow-up uses cache as the arithmetic baseline and the identical worker implementation for compute0→1. '
      'It separates contributions which that combined comparison could not isolate. Reference groups are never pooled and percentages are not multiplied.',''])
    initial=next(c for c in contexts if c['profile']=='fixed')
    for variant,label in (('amber003-math','Initial M → math'),('amber003-worker','Initial M → combined math/worker')):
        by_n={c['bench_steps']:c['reference_to_candidate_reduction_percent'] for c in initial['analysis']['comparisons'] if c['trial_variant']==variant}
        lines.append(f"- {label}, preset0, original independent N1/N4 groups: {by_n[1]:.2f}/{by_n[4]:.2f}% lower P50.")
    lines.extend(['','The initial ordinary report has different actual work/endpoints: reference407, cache410, math386/387, worker324. '
      'Its average FPS is ordinary cadence, not equal fixed-N cost. Prior reports keep their own source/raw/native bindings and cache-only negative findings.',''])
    for c in contexts:lines.append(f"- [Initial {c['profile']} report](<{link(Path(c['directory'])/'REPORT.md')}>); manifest SHA256 {c['manifest_sha256']}.")
    slower=sum(c['reference_to_candidate_reduction_percent']<0 for c in comps)
    worse=sum(group(c,'candidate')['interval_p95_us']>group(c,'reference')['interval_p95_us'] for c in comps)
    mixed=0
    for c in comps:
        values=[r['p50_reduction_percent'] for r in pairs if all(r[k]==c[k] for k in ('study','preset','bench_steps'))]
        mixed+=int(any(v>0 for v in values) and any(v<0 for v in values))
    samples=[s for c in bundle['data']['cohorts'] for s in c['samples']]
    lines.extend(['','## Negative findings and limits','',
      f"{slower}/12 groups have slower pooled P50; {worse}/12 have worse pooled P95; {mixed}/12 have mixed repeat directions. "
      f"{sum(s['interval_us']<=41666 for s in samples)}/{len(samples)} intervals reach24 FPS. Ties/losses remain visible; "
      'the initial cache loss is not rewritten by using cache as a baseline here.','',
      'No colour, geometry, camera, resolution or clock cut is used. These finite endpoints do not establish ordinary all-preset cadence, '
      'other control extremes, LCD GRAM, optical scanout/tearing, owner motion acceptance or long endurance. No async renderer or extra image buffer is involved.','',
      '## Exact provenance','',
      f"Source {package['source_commit']}; tree {package['source_tree_sha256']}; app SHA256 {package['image_sha256']} ({package['image_bytes']:,} bytes).",'',
      f"[Strict analysis](<{link(bundle['analysis_path'])}>), [results](<{link(Path(bundle['capture_path'])/'results.json')}>), "
      f"[raw UART](<{link(Path(bundle['capture_path'])/'uart.jsonl')}>), [package manifest](<{link(Path(package['path'])/'manifest.json')}>).",'',
      'The final manifest binds current inputs, install/native proofs, initial report proofs, reporter sources and every output. '
      'This reporting step is offline and opens no port.',''])
    (output/'REPORT.md').write_text('\n'.join(lines),encoding='utf-8',newline='\n')


def generate(bundle,output,contexts):
    rig.demand(bundle['data']['profile']=='fixed' and bundle['analysis']['cohorts']==48 and
               len(bundle['analysis']['groups'])==24 and len(bundle['analysis']['comparisons'])==12,'complete follow-up plan required')
    output=Path(output).resolve();output.mkdir(parents=True,exist_ok=False)
    rows=repeats(bundle);pairs=repeat_pairs(rows)
    write_csv(output/'groups.csv',bundle['analysis']['groups']);write_csv(output/'comparisons.csv',bundle['analysis']['comparisons'])
    write_csv(output/'repeats.csv',rows);write_csv(output/'repeat-comparisons.csv',pairs)
    plots(output,bundle);markdown(output,bundle,rows,pairs,contexts)
    hashes=dict(bundle['initial_hashes'])
    for context in contexts:hashes.update(context['bound_sha256'])
    rig.demand(all(digest(p)==h for p,h in hashes.items()),'input/context changed during reporting')
    manifest=dict(outcome='VERIFIED_OFFLINE_REPORT',profile='fixed-followup',source_package=bundle['package'],
        analysis_path=bundle['analysis_path'],capture_path=bundle['capture_path'],input_sha256=hashes,
        installation=bundle['analysis']['installation'],native_oracles=bundle['analysis']['native_oracles'],
        initial_reports=[{k:c[k] for k in ('directory','profile','manifest_sha256')} for c in contexts],
        reporter_sha256={str(p):digest(p) for p in (Path(__file__),Path(rig.__file__),Path(strict.__file__))},
        output_sha256={p.name:digest(p) for p in sorted(output.iterdir()) if p.is_file()},
        scope='Two independent fixed-N same-image studies; exact finals and firmware timing, no new optical/endurance/ordinary claim')
    (output/'report-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n')
    return manifest


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('capture','analysis','package','output','initial-fixed-report','initial-trace-report'):p.add_argument('--'+name,type=Path,required=True)
    args=p.parse_args();bundle=verify(args.capture,args.analysis,args.package)
    contexts=[context_report(path,bundle['package']) for path in (args.initial_fixed_report,args.initial_trace_report)]
    rig.demand({c['profile'] for c in contexts}=={'fixed','trace'},'initial fixed/ordinary proofs required')
    generate(bundle,args.output,contexts)
    print('PASS48/4608;12 comparisons/24 groups, current+initial proof bindings, fresh reports/plots; no UART')


if __name__=='__main__':main()

