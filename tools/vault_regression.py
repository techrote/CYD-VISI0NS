#!/usr/bin/env python3
"""Exact-frame regression for the nine pre-expansion Vault presets."""
from __future__ import annotations
import argparse, csv, json, subprocess, tempfile
from pathlib import Path

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--reference",required=True,type=Path)
    ap.add_argument("--candidate",required=True,type=Path)
    ap.add_argument("--reference-sha",required=True)
    ap.add_argument("--candidate-sha",required=True)
    ap.add_argument("--out",required=True,type=Path)
    a=ap.parse_args()
    def invoke(exe,*cmd):
        p=subprocess.run([str(exe),*map(str,cmd)],check=True,capture_output=True,text=True)
        return json.loads(p.stdout)
    before=invoke(a.reference.resolve(),"list")
    after=invoke(a.candidate.resolve(),"list")
    for catalog, expected in ((before,a.reference_sha),(after,a.candidate_sha)):
        source=catalog["source"]
        if len(source)<12 or not expected.startswith(source) or catalog["source_dirty"]:
            raise RuntimeError("unexpected source identity")
    old=[s for s in before["scenes"] if s["id"].startswith("vault-")]
    new=[s for s in after["scenes"] if s["id"].startswith("vault-")]
    if len(old)!=7 or len(new)!=11 or [s["id"] for s in old] != [s["id"] for s in new[:7]]:
        raise RuntimeError("unexpected Vault registry")
    rows_out=[]
    with tempfile.TemporaryDirectory(prefix="vault-regression-") as td:
        for scene, candidate_meta in zip(old,new):
            if any(scene[k]!=candidate_meta[k] for k in ("id","seed","presets")):
                raise RuntimeError("existing Vault metadata changed")
            for preset in range(3):
                for x,y in ((0.5,0.5),(1.0,0.0)):
                    cohorts=[]
                    for idx,(exe,catalog) in enumerate(((a.reference,before),(a.candidate,after))):
                        out=Path(td)/f"{idx}.csv"
                        receipt=invoke(exe,"benchmark","--scene",scene["id"],"--preset",preset,
                                       "--palette",2,"--seed",scene["seed"],"--x",x,"--y",y,
                                       "--compute",0,"--samples",96,"--warmup",30,"--out",out)
                        if receipt["source"]!=catalog["source"] or receipt["source_dirty"]:
                            raise RuntimeError("benchmark source mismatch")
                        with out.open(newline="") as h:
                            rows=list(csv.DictReader(h))
                        if len(rows)!=96 or any(r["source"]!=catalog["source"] for r in rows):
                            raise RuntimeError("incomplete benchmark")
                        cohorts.append([r["frame_hash"] for r in rows])
                    equal=cohorts[0]==cohorts[1]
                    rows_out.append({"scene":scene["id"],"preset":preset,"x":x,"y":y,"frames":96,"equal":equal})
                    print(f"{'PASS' if equal else 'FAIL'} {scene['id']}:{preset} x={x} y={y}",flush=True)
    report={"reference":a.reference_sha,"candidate":a.candidate_sha,
            "cohorts":rows_out,"frame_pairs":sum(r["frames"] for r in rows_out),
            "passed":all(r["equal"] for r in rows_out)}
    a.out.parent.mkdir(parents=True,exist_ok=True)
    a.out.write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    if len(rows_out)!=42 or not report["passed"]:
        raise RuntimeError("Vault regression failed")
if __name__=="__main__":
    main()
