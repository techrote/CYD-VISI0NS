#!/usr/bin/env python3
"""Interleaved matched performance/admission gate for Vault's kinetic renderer."""
from __future__ import annotations
import argparse, csv, json, statistics, subprocess, tempfile
from pathlib import Path

EXISTING = (
    ("vault-kinetic-machina", (1,4,3)),
    ("vault-transforming", (2,7,5)),
    ("vault-biomechanics", (7,3,5)),
    ("vault-dynamic-expeditions", (1,4,2)),
)
NEW = (
    ("vault-velocity-machina", (1,4,3)),
    ("vault-adaptive-structures", (2,7,5)),
    ("vault-rapid-biosystems", (7,3,5)),
    ("vault-fast-descents", (1,4,2)),
)

def invoke(exe: Path,*args):
    return json.loads(subprocess.run([str(exe),*map(str,args)],check=True,text=True,capture_output=True).stdout)

def p50(rows,key): return statistics.median(float(r[key]) for r in rows)

def bench(exe,catalog,meta,scene,preset,palette,compute,samples,warmup,path):
    receipt=invoke(exe,"benchmark","--scene",scene,"--preset",preset,"--palette",palette,
                   "--seed",meta[scene]["seed"],"--x",0.5,"--y",0.5,"--compute",compute,
                   "--samples",samples,"--warmup",warmup,"--out",path)
    if receipt["source"]!=catalog["source"] or receipt["source_dirty"]:
        raise RuntimeError("benchmark source mismatch")
    with path.open(newline="") as h: rows=list(csv.DictReader(h))
    if len(rows)!=samples or any(r["source"]!=catalog["source"] for r in rows):
        raise RuntimeError("incomplete or mismatched benchmark")
    return rows

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--baseline",required=True,type=Path)
    ap.add_argument("--candidate",required=True,type=Path)
    ap.add_argument("--baseline-sha",required=True)
    ap.add_argument("--candidate-sha",required=True)
    ap.add_argument("--out",required=True,type=Path)
    ap.add_argument("--samples",type=int,default=60)
    ap.add_argument("--warmup",type=int,default=30)
    ap.add_argument("--repetitions",type=int,default=3)
    a=ap.parse_args()
    bcat,ccat=invoke(a.baseline.resolve(),"list"),invoke(a.candidate.resolve(),"list")
    for cat,sha in ((bcat,a.baseline_sha),(ccat,a.candidate_sha)):
        if cat["source_dirty"] or len(cat["source"])<12 or not sha.startswith(cat["source"]):
            raise RuntimeError("clean exact source identity required")
    bm={s["id"]:s for s in bcat["scenes"]}; cm={s["id"]:s for s in ccat["scenes"]}
    report={"baseline":a.baseline_sha,"candidate":a.candidate_sha,"samples":a.samples,"warmup":a.warmup,"repetitions":a.repetitions,"modes":{}}
    passed=True
    with tempfile.TemporaryDirectory(prefix="vault-performance-") as td:
        td=Path(td)
        for compute in (0,1):
            repetitions=[]
            scene_ratios={(scene,p):[] for scene,pals in EXISTING for p in range(3)}
            new_ratios=[]
            for rep in range(a.repetitions):
                existing=[]; baseline_p50s=[]
                for scene,palettes in EXISTING:
                    for preset,palette in enumerate(palettes):
                        order=(("baseline",a.baseline,bcat,bm),("candidate",a.candidate,ccat,cm))
                        if rep&1: order=order[::-1]
                        rows={}
                        for tag,exe,catalog,meta in order:
                            path=td/f"{compute}-{rep}-{tag}-{scene}-{preset}.csv"
                            rows[tag]=bench(exe,catalog,meta,scene,preset,palette,compute,a.samples,a.warmup,path)
                        hashes_equal=[r["frame_hash"] for r in rows["baseline"]]==[r["frame_hash"] for r in rows["candidate"]]
                        bsim,csim=p50(rows["baseline"],"simulation_us"),p50(rows["candidate"],"simulation_us")
                        ratio=csim/bsim; scene_ratios[(scene,preset)].append(ratio); baseline_p50s.append(bsim)
                        existing.append({"scene":scene,"preset":preset,"baseline_sim_p50_us":bsim,"candidate_sim_p50_us":csim,"simulation_ratio":ratio,"frame_hashes_equal":hashes_equal})
                        passed &= hashes_equal
                aggregate=sum(x["candidate_sim_p50_us"] for x in existing)/sum(x["baseline_sim_p50_us"] for x in existing)
                baseline_median=statistics.median(baseline_p50s)
                new=[]
                for scene,palettes in NEW:
                    for preset,palette in enumerate(palettes):
                        path=td/f"{compute}-{rep}-new-{scene}-{preset}.csv"
                        rows=bench(a.candidate,ccat,cm,scene,preset,palette,compute,a.samples,a.warmup,path)
                        new.append({"scene":scene,"preset":preset,"simulation_p50_us":p50(rows,"simulation_us"),"raster_p50_us":p50(rows,"raster_us")})
                new_median=statistics.median(x["simulation_p50_us"] for x in new)
                new_ratio=new_median/baseline_median; new_ratios.append(new_ratio)
                repetitions.append({"rep":rep,"existing":existing,"aggregate_simulation_ratio":aggregate,"baseline_existing_median_sim_us":baseline_median,"new":new,"new_median_sim_us":new_median,"new_vs_baseline_existing_median_ratio":new_ratio})
            aggregate_ratios=[x["aggregate_simulation_ratio"] for x in repetitions]
            aggregate=statistics.median(aggregate_ratios)
            aggregate_threshold=0.95
            aggregate_ok=aggregate<=aggregate_threshold
            per_scene=[]
            for (scene,preset),ratios in scene_ratios.items():
                med=statistics.median(ratios); ok=med<=1.15
                per_scene.append({"scene":scene,"preset":preset,"ratios":ratios,"median_ratio":med,"passed":ok});passed &= ok
            new_ratio=statistics.median(new_ratios); new_ok=new_ratio<=0.98
            passed &= aggregate_ok and new_ok
            report["modes"][str(compute)]={"repetitions":repetitions,"aggregate_ratios":aggregate_ratios,"median_aggregate_simulation_ratio":aggregate,"aggregate_threshold":aggregate_threshold,"aggregate_passed":aggregate_ok,"per_scene":per_scene,"new_ratios":new_ratios,"median_new_vs_baseline_ratio":new_ratio,"new_threshold":0.98,"new_passed":new_ok}
    report["passed"]=passed
    a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps({"passed":passed,"serial_ratio":report["modes"]["0"]["median_aggregate_simulation_ratio"],"compute_ratio":report["modes"]["1"]["median_aggregate_simulation_ratio"],"serial_new_ratio":report["modes"]["0"]["median_new_vs_baseline_ratio"],"compute_new_ratio":report["modes"]["1"]["median_new_vs_baseline_ratio"]}))
    if not passed: raise SystemExit(1)

if __name__=="__main__": main()
