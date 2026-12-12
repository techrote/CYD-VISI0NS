import csv,json,statistics
from collections import defaultdict
cs=defaultdict(list); ss=defaultdict(set)
for fn in ['c0.csv','c1.csv']:
 for r in csv.DictReader(open(fn)):
  assert r['scene']=='vault-velocity-descents' and r['seed']=='1448105540'
  assert r['exact']=='1' and r['generated_pixels']==r['transmitted_pixels']=='76800'
  cs[r['compute'],r['rows'],r['worker']].append(r)
  ss[r['sample']].add((r['state_hash'],r['frame_hash']))
assert len(cs)==8 and len(ss)==48 and all(len(s)==1 for s in ss.values())
result={'samples_per_config':48,'warmups':30,'hash_final':list(ss['47'])[0],'configs':{}}
for k,rr in sorted(cs.items()):
 assert len(rr)==48
 result['configs']['/'.join(k)]={col:statistics.median(int(r[col]) for r in rr) for col in ('simulation_us','present_us','join_us','wait_us','submission'.replace('submission','submissions'),'arena_bytes','scratch_bytes')}
print(json.dumps(result,indent=2))
