#!/usr/bin/env python3
"""Matched host-only performance evidence for Vault acceleration candidates."""
from __future__ import annotations
import argparse, csv, json, math, os, statistics, subprocess, tempfile
from pathlib import Path

OLD = ("vault-kinetic-machina", "vault-transforming", "vault-biomechanics", "vault-dynamic-expeditions")
NEW = ("vault-rapid-machina", "vault-lean-monuments", "vault-pulse-biomes", "vault-velocity-descents")

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--reference",required=True,type=Path);ap.add_argument("--candidate",required=True,type=Path)
    ap.add_argument("--reference-sha",required=True);ap.add_argument("--candidate-sha",required=True)
    ap.add_argument("--out",required=True,type=Path);ap.add_argument("--samples",type=int,default=96)
    ap.add_argument("--warmup",type=int,default=24);ap.add_argument("--repetitions",type=int,default=2)
    ap.add_argument("--allow-unversioned",action="store_true",help="Local research only; CI must not use this")
    a=ap.parse_args(); ref=a.reference.resolve(); cand=a.candidate.resolve()
    def invoke(exe,*args): return json.loads(subprocess.check_output([str(exe),*map(str,args)],text=True))
    rc,cc=invoke(ref,"list"),invoke(cand,"list")
    if not a.allow_unversioned:
        for catalog,expected in ((rc,a.reference_sha),(cc,a.candidate_sha)):
            source=catalog["source"]
            if catalog["source_dirty"] or len(source)<12 or not expected.startswith(source): raise RuntimeError("clean exact source required")
    lookup={"reference":{s["id"]:s for s in rc["scenes"]},"candidate":{s["id"]:s for s in cc["scenes"]}}
    if not all(x in lookup["reference"] for x in OLD) or not all(x in lookup["candidate"] for x in OLD+NEW): raise RuntimeError("missing Vault performance families")
    cpus=sorted(os.sched_getaffinity(0)) if hasattr(os,"sched_getaffinity") else [0,1]
    affinity={0:str(cpus[0]),1:",".join(map(str,cpus[:min(2,len(cpus))]))}
    rows=[]
    with tempfile.TemporaryDirectory(prefix="vault-perf-") as td:
        def once(label,exe,scene,preset,mode,rep):
            meta=lookup[label][scene]; out=Path(td)/f"{label}-{scene}-{preset}-{mode}-{rep}.csv"
            cmd=["taskset","-c",affinity[mode],str(exe),"benchmark","--scene",scene,"--preset",str(preset),"--palette","2","--seed",str(meta["seed"]),"--x","0.5","--y","0.5","--compute",str(mode),"--samples",str(a.samples),"--warmup",str(a.warmup),"--out",str(out)]
            receipt=json.loads(subprocess.check_output(cmd,text=True)); q=receipt["scenes"][0]
            return {"sim_p50_us":q["sim_p50_us"],"sim_p99_us":q["sim_p99_us"],"raster_p50_us":q["raster_p50_us"]}
        # Exact shared scenes: alternate process order each repetition to limit drift bias.
        for mode in (0,1):
            for scene in OLD:
                for preset in range(3):
                    runs={"reference":[],"candidate":[]}
                    for rep in range(a.repetitions):
                        order=("reference","candidate") if rep%2==0 else ("candidate","reference")
                        for label in order:
                            runs[label].append(once(label,ref if label=="reference" else cand,scene,preset,mode,rep))
                    row={"kind":"shared","compute":mode,"scene":scene,"preset":preset}
                    for label in ("reference","candidate"):
                        row[label+"_sim_p50_us"]=statistics.median(x["sim_p50_us"] for x in runs[label])
                        row[label+"_sim_p99_us"]=statistics.median(x["sim_p99_us"] for x in runs[label])
                    row["speedup"]=row["reference_sim_p50_us"]/row["candidate_sim_p50_us"]
                    rows.append(row);print(f"shared c{mode} {scene}:{preset} {row['speedup']:.3f}x",flush=True)
        # New performance-built generation on candidate; compare distribution to reference old generation.
        for mode in (0,1):
            for scene in NEW:
                for preset in range(3):
                    vals=[once("candidate",cand,scene,preset,mode,rep) for rep in range(a.repetitions)]
                    rows.append({"kind":"new","compute":mode,"scene":scene,"preset":preset,
                                 "candidate_sim_p50_us":statistics.median(x["sim_p50_us"] for x in vals),
                                 "candidate_sim_p99_us":statistics.median(x["sim_p99_us"] for x in vals)})
    summary={}
    for mode in (0,1):
        shared=[r for r in rows if r["kind"]=="shared" and r["compute"]==mode]
        new=[r for r in rows if r["kind"]=="new" and r["compute"]==mode]
        ref_med=statistics.median(r["reference_sim_p50_us"] for r in shared)
        cand_med=statistics.median(r["candidate_sim_p50_us"] for r in shared)
        new_med=statistics.median(r["candidate_sim_p50_us"] for r in new)
        summary[str(mode)]={"shared_geomean_speedup":math.exp(sum(math.log(r["speedup"]) for r in shared)/len(shared)),
                            "shared_reference_median_us":ref_med,"shared_candidate_median_us":cand_med,
                            "new_candidate_median_us":new_med,"new_vs_reference_generation_speedup":ref_med/new_med,
                            "shared_worst_speedup":min(r["speedup"] for r in shared)}
    guard=(summary["0"]["shared_geomean_speedup"]>=1.02 and summary["1"]["shared_geomean_speedup"]>=0.97 and
           summary["0"]["new_vs_reference_generation_speedup"]>=1.10 and summary["1"]["new_vs_reference_generation_speedup"]>=1.00)
    report={"schema":1,"evidence":"native-host-only","physical_fps":"NOT-RUN","reference":a.reference_sha,"candidate":a.candidate_sha,
            "samples":a.samples,"warmup":a.warmup,"repetitions":a.repetitions,"summary":summary,"rows":rows,"guard_pass":guard}
    a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({"summary":summary,"guard_pass":guard},indent=2))
    if not guard: raise RuntimeError("Vault performance guard failed")
if __name__=="__main__": main()
