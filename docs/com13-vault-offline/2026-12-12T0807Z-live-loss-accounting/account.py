from pathlib import Path
import json,sys
DT=16667
r=json.loads(Path(sys.argv[1]).read_text())['reads']
keys=('scene','source','lcd_hz','transport','strip_rows','paused','cap_fps','parallel','compute')
baseline=tuple(r[0][k] for k in keys)
assert all(tuple(p[k] for k in keys)==baseline for p in r)
assert all(p['ready'] and p['touch_ready'] for p in r)
assert r[0]['cap_fps']==0 and not r[0]['paused']
out=[]
for a,b in [(r[0],r[-1]),*zip(r,r[1:])]:
 t=round((b['t']-a['t'])*1e6);d=b['dropped_steps']-a['dropped_steps'];c=b['clamped_simulation_us']-a['clamped_simulation_us']
 assert min(t,d,c)>=0 and c+d*DT<=t
 nominal=t-c-d*DT
 # For exact engine endpoints residual carry changes by < one step. Host sample endpoints are not exact firmware clock.
 out.append(dict(host_sample_interval_us=t,clamp_us=c,drops=d,dropped_quantum_us=DT*d,combined_loss_us=c+DT*d,reported_loss_frac=(c+DT*d)/t,nominal_accounting_residual_us=nominal))
print(json.dumps(out,indent=2))
