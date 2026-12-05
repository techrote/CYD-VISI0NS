#!/usr/bin/env python3
"""Validate raw COM28 samples and calculate the 20 FPS all-sample gate."""
import csv,json,hashlib
from pathlib import Path
HERE=Path(__file__).resolve().parent
results=json.loads((HERE/'results.json').read_text(encoding='utf-8-sig'))
raw=[]
for line in (HERE/'uart.jsonl').read_text(encoding='ascii').splitlines():
 e=json.loads(line)
 if e.get('direction')=='rx': raw.append(bytes.fromhex(e['hex']))
data=b''.join(raw); records=[]
for line in data.splitlines():
 line=line.strip()
 if not line.startswith(b'{'): continue
 try:
  r=json.loads(line)
 except Exception:
  continue
 if isinstance(r,dict): records.append(r)
samples={}
for r in records:
 if r.get('type')=='sample': samples.setdefault(r.get('request_id'),[]).append(r)
summary={'schema':1,'campaign':'voxelworld pipeline sweep','board_mac':'b8:bb:11:82:b2:24','source_tree_sha256':'9ad0b629c1133a9b873903848a2f507fd5c47ea024f2ee27f90391f9e86e7a37','threshold_interval_us':50000,'threshold_meaning':'20 FPS minimum target; each sample interval must be <= 50000 us','benchmark_count':len(results['benchmarks']),'cases':[],'per_preset':{},'uart_sha256':hashlib.sha256((HERE/'uart.jsonl').read_bytes()).hexdigest()}
for row in results['benchmarks']:
 rid=row['bench_begin']['request_id']; ss=sorted(samples.get(rid,[]),key=lambda x:x.get('i',-1)); intervals=[int(x['interval_us']) for x in ss]
 if len(ss)!=96 or [x.get('i') for x in ss]!=list(range(96)): raise SystemExit(f'incomplete raw samples request {rid}: {len(ss)}')
 if max(intervals)!=row['metrics']['interval_us']['max']: raise SystemExit(f'max interval mismatch request {rid}')
 pass_count=sum(x<=50000 for x in intervals)
 case={'preset':row['preset'],'mode':row['mode'],'rows':row['strip_rows'],'parallel':row['parallel'],'compute':row['compute'],'transport':row['transport'],'samples':len(ss),'median_interval_us':row['metrics']['interval_us']['median'],'p95_interval_us':row['metrics']['interval_us']['p95'],'max_interval_us':max(intervals),'median_fps':row['median_fps_from_interval'],'samples_within_20fps':pass_count,'all_samples_within_20fps':pass_count==96,'frame_hash':row['frame_hash'],'state_hash':row['state_hash'],'telemetry_drops':row['telemetry_drops'],'external_commands':row['bench_end']['external_commands']}
 summary['cases'].append(case)
for preset in sorted({x['preset'] for x in summary['cases']}):
 rows=[x for x in summary['cases'] if x['preset']==preset]
 best=min(rows,key=lambda x:x['max_interval_us'])
 summary['per_preset'][str(preset)]={'best_mode_by_worst_interval':best,'any_mode_meets_all_sample_gate':any(x['all_samples_within_20fps'] for x in rows),'modes_meeting_all_sample_gate':[x['mode'] for x in rows if x['all_samples_within_20fps']]}
summary['all_96_sample_20fps_cases']=sum(x['all_samples_within_20fps'] for x in summary['cases'])
summary['conclusion']='Preset 0 and 2 have qualifying 96-sample modes; preset 1 does not reach 20 FPS in this sweep.'
(HERE/'summary.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf-8')
with (HERE/'summary.csv').open('w',newline='',encoding='utf-8') as f:
 w=csv.DictWriter(f,fieldnames=('preset','mode','rows','parallel','compute','transport','samples','median_interval_us','p95_interval_us','max_interval_us','median_fps','samples_within_20fps','all_samples_within_20fps','frame_hash','state_hash','telemetry_drops','external_commands'));w.writeheader();w.writerows(summary['cases'])
print(json.dumps({'all_96_sample_20fps_cases':summary['all_96_sample_20fps_cases'],'per_preset':{k:{'best_mode':v['best_mode_by_worst_interval']['mode'],'max_interval_us':v['best_mode_by_worst_interval']['max_interval_us'],'passes':v['any_mode_meets_all_sample_gate'],'modes':v['modes_meeting_all_sample_gate']} for k,v in summary['per_preset'].items()}},indent=2))
