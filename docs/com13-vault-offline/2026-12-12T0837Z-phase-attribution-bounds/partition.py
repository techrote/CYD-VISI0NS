import json
MOD=2**32; DT=16667; LIMIT=100000
def ms(a,b):
 d=(b-a)%MOD
 if d>=1_000_000: raise ValueError("stale, unordered or >1s capture")
 return d
def reduce(rows, epoch, actual_samples):
 if len(rows)!=actual_samples or len(rows)<2: raise ValueError("truncated")
 prev=None; totals={k:0 for k in ("sample_to_sim_end","simulation_end_to_display_return","display_return_to_loop_tail","tail_to_next_loop_enter","enter_to_sample")}; exact=[]
 for a,b in zip(rows,rows[1:]):
  if a["epoch"]!=epoch or b["epoch"]!=epoch or (a["sequence"]+1)%MOD!=b["sequence"] or any(x["invalid"] for x in (a,b)): raise ValueError("invalid epoch or loss")
  widths=[ms(a["sample"],a["simulation_end"]),ms(a["simulation_end"],a["display_return"]),ms(a["display_return"],a["tail"]),ms(a["tail"],b["enter"]),ms(b["enter"],b["sample"])]
  total=ms(a["sample"],b["sample"])
  if sum(widths)!=total:raise ValueError("sample service mismatch")
  for k,v in zip(totals,widths):totals[k]+=v
  clamp=max(0,total-LIMIT)
  # If exact telemetry says clamp occurred, it belongs to the aggregate gap,
  # not a disjoint phase unless all other phases can be excluded.
  scenarios={k:max(0,clamp-(total-v)) for k,v in zip(totals,widths)}
  exact.append({"gap_us":total,"predicted_clamp_us":clamp,"max_phase_share_us":max(widths),"provably_within_phase_lower_bounds_us":scenarios})
 return {"totals_us":totals,"sample_pairs":exact}
def row(sequence,t,sim,display,tail,sample=100):
 return dict(sequence=sequence,enter=t%MOD,sample=(t+sample)%MOD,simulation_end=(t+sample+sim)%MOD,display_return=(t+sample+sim+display)%MOD,tail=(t+sample+sim+display+tail)%MOD,epoch=19,invalid=False)
R=[row(MOD-1,MOD-10000,49000,54000,2000),row(0,MOD+100000,46000,40000,22000),row(1,MOD+215000,3000,22000,500)]
r=reduce(R,19,3);assert list(x["gap_us"] for x in r["sample_pairs"])==[110000,115000]
assert all(sum(x["provably_within_phase_lower_bounds_us"].values())==0 for x in r["sample_pairs"])
# One monolithic phase covers 109 ms of a 110 ms interval: at least 9 ms of the 10 ms clamped tail is in that phase, with no assumptions about timestamp labels.
amb=reduce([row(1,100,109000,200,200),row(2,110100,100,100,100)],19,2)
assert amb["sample_pairs"][0]["provably_within_phase_lower_bounds_us"]["sample_to_sim_end"]==9000
for bad,n in [(R[:2],3),([R[0],dict(R[1],epoch=20),R[2]],3),([R[0],dict(R[1],invalid=True),R[2]],3),([R[0],dict(R[1],sequence=2),R[2]],3),([dict(R[0],display_return=R[0]["simulation_end"]-1),R[1],R[2]],3)]:
 try:reduce(bad,19,n)
 except ValueError:pass
 else:raise AssertionError("should reject")
print(json.dumps({"mixed_synthetic":r,"dominant_synthetic":amb,"rejected_bad_records":5},indent=2))
