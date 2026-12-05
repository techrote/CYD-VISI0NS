#!/usr/bin/env python3
"""Validate and compare the COM28 Squallglass reference64/split32 campaign."""
import csv, hashlib, json, math
from pathlib import Path
ROOT=Path(__file__).resolve().parent
BASE=ROOT.parent/'voxel-baseline-002'
REF=ROOT/'reference64-002'
SPLIT=ROOT/'split32'
INPUTS=('scene','preset','model','palette','seed','x','y','hud','samples','warmup','simulation','dt','strip_rows','parallel','compute','transport','damage','cap_fps')
FIELDS=('sim_us','raster_us','compose_us','submit_us','wait_us','present_us','interval_us','main_render_us','worker_render_us','join_us','service_gap_us')
def load(path): return json.loads(path.read_text(encoding='utf-8-sig'))
def median_fps(interval): return round(1_000_000/interval,3)
base=load(BASE/'results.json');ref=load(REF/'results.json');split=load(SPLIT/'results.json')
variant={
 'candidate006_split32':{r['preset']:r for r in base['benchmarks'] if r['scene']=='squallglass' and r['mode']=='serial'},
 'reference64':{r['preset']:r for r in ref['benchmarks']},
 'split32_exact':{r['preset']:r for r in split['benchmarks']},
}
if any(len(x)!=3 for x in variant.values()): raise SystemExit('expected 3 Squallglass preset results in all three cohorts')
for p in range(3):
 rows=[variant[k][p] for k in variant]
 for row in rows:
  b=row['bench_begin']
  if row['samples']!=96 or b.get('hud') is not False or row['telemetry_drops']!=0 or row['bench_end'].get('external_commands')!=0:
   raise SystemExit(f'invalid benchmark at preset {p}: sample/HUD/drop/command gate failed')
 for left,right in ((rows[0],rows[1]),(rows[1],rows[2]),(rows[0],rows[2])):
  for field in INPUTS:
   if left['bench_begin'].get(field)!=right['bench_begin'].get(field): raise SystemExit(f'matched-input mismatch preset {p}: {field}')
  if left['frame_hash']!=right['frame_hash'] or left['state_hash']!=right['state_hash']:
   raise SystemExit(f'frame/state mismatch at preset {p}')
summary={'schema':1,'campaign':'CYD physical Squallglass projection comparison','mission_mac':'b8:bb:11:82:b2:24','source_tree_sha256':'9ad0b629c1133a9b873903848a2f507fd5c47ea024f2ee27f90391f9e86e7a37','cohorts':{},'presets':[],'conclusion':'Exact split32 output matches reference64, but the matched physical frame data do not demonstrate a useful speedup.'}
for k,folder in (('candidate006_split32',BASE),('reference64',REF),('split32_exact',SPLIT)):
 prov=load(folder/'firmware-provenance.json') if (folder/'firmware-provenance.json').exists() else None
 summary['cohorts'][k]={'provenance':prov,'results_sha256':hashlib.sha256((folder/'results.json').read_bytes()).hexdigest(),'uart_sha256':hashlib.sha256((folder/'uart.jsonl').read_bytes()).hexdigest()}
for p in range(3):
 r=variant['reference64'][p];s=variant['split32_exact'][p];b=variant['candidate006_split32'][p]
 comparisons={}
 for field in FIELDS:
  rm=r['metrics'].get(field);sm=s['metrics'].get(field)
  if not rm or not sm: continue
  comparisons[field]={}
  for q in ('median','p95','max'):
   a=float(rm[q]);z=float(sm[q]);comparisons[field][q]={'reference64':a,'split32':z,'delta_percent':round((z-a)*100/a,4) if a else None}
 summary['presets'].append({'preset':p,'palette':r['bench_begin']['palette'],'seed':r['bench_begin']['seed'],'software_frame_hash':r['frame_hash'],'software_state_hash':r['state_hash'],'all_three_hashes_equal':r['frame_hash']==s['frame_hash']==b['frame_hash'] and r['state_hash']==s['state_hash']==b['state_hash'],'reference64_median_fps':median_fps(r['metrics']['interval_us']['median']),'split32_median_fps':median_fps(s['metrics']['interval_us']['median']),'baseline_candidate006_median_fps':median_fps(b['metrics']['interval_us']['median']),'metrics':comparisons})
(ROOT/'summary.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf-8')
with (ROOT/'summary.csv').open('w',newline='',encoding='utf-8') as f:
 w=csv.writer(f);w.writerow(('preset','variant','median_interval_us','p95_interval_us','max_interval_us','median_raster_us','p95_raster_us','median_present_us','p95_present_us','median_sim_us','p95_sim_us','median_fps','frame_hash','telemetry_drops'))
 for name in ('reference64','split32_exact','candidate006_split32'):
  for p in range(3):
   x=variant[name][p];m=x['metrics'];w.writerow((p,name,m['interval_us']['median'],m['interval_us']['p95'],m['interval_us']['max'],m['raster_us']['median'],m['raster_us']['p95'],m['present_us']['median'],m['present_us']['p95'],m['sim_us']['median'],m['sim_us']['p95'],median_fps(m['interval_us']['median']),x['frame_hash'],x['telemetry_drops']))
print(json.dumps({'summary':str(ROOT/'summary.json'),'presets':summary['presets'],'conclusion':summary['conclusion']},indent=2))
