"""Offline gate for a completed Retro32 guarded software receipt; no serial imports."""
import csv, json, re, sys
from pathlib import Path
SOURCE="e17f005369fea167f882cbb3eb4d90b88bc69881"
SEQUENCE=["BENCH_CLOCK","BEGIN","BENCH_RESULT","BENCH_HEAP","BENCH_ORACLE","END","RETRO_EXACTNESS"]
def require(ok, why):
    if not ok: raise ValueError(why)
def record(line,kind):
    parts=line.split(",")
    require(parts.pop(0)==kind, "out of order or stale "+kind)
    if kind in {"BEGIN","END"}:require(parts.pop(0)=="BENCH32", "wrong bench cohort")
    ans={}
    for pair in parts:
        k,sep,v=pair.partition("=")
        require(sep and k and v and k not in ans, "invalid or duplicate key")
        ans[k]=v
    return ans
def audit(q, expected_id, expected_name, require_reuse=True):
    require(q.get("complete") is True and q.get("device")=="COM14", "interrupted or wrong port")
    require(q.get("source")==SOURCE and q.get("id")==expected_id, "wrong source or stale FX")
    require(q.get("dual") in (False,True) and type(q.get("dual")) is bool, "missing core")
    if require_reuse:
        require(q.get("qualification_reused") is True and q.get("probe") is None, "existing qualification not reused")
    require([x.get("mhz") for x in q.get("rows",[])]==[40,80,40], "incomplete/reordered A/B/A")
    core=str(int(q["dual"]))
    expected_frames=set()
    for w in q["rows"]:
        require(w.get("fx")==expected_name and w.get("n")==120, "wrong scene or population")
        lines=w.get("receipts",[])
        require(len(lines)==len(SEQUENCE), "missing or duplicate serial record")
        clock,begin,metrics,heap,oracle,end,cert=map(record,lines,SEQUENCE)
        require(clock==dict(write_hz=str(w["mhz"]*10**6),dual_rows=core), "clock switched, expired or wrong core")
        require(all(begin.get(k)==v for k,v in dict(scenes="1",rows="16",samples="40",repetitions="3",warmups="3",transfer="stream",pipe="1",target_p95_us="31250").items()), "wrong transport or sample contract")
        require(metrics.get("id")==oracle.get("scene")==cert.get("scene")==str(expected_id) and metrics.get("name")==expected_name and metrics.get("target")=="32", "mixed or stale scene record")
        h=cert.get("runtime","")
        require(re.fullmatch(r"[0-9a-f]{8}",h) and cert.get("pass")=="1" and h==cert.get("serial4")==oracle.get("frame17")==w.get("frame17"), "frame oracle mismatch")
        expected_frames.add(h)
        p50,p95=w.get("p50_us"),w.get("p95_us")
        wire=(1228800+w["mhz"]-1)//w["mhz"]
        require(str(p50)==metrics.get("interval_p50_us") and str(p95)==metrics.get("interval_p95_us") and isinstance(p50,int) and isinstance(p95,int) and wire<=p50<=p95, "summary disagrees or violates wire floor")
        require(heap.get("integrity")=="1","heap integrity")
    require(len(expected_frames)==1,"cross-window frame mismatch")
    r=q.get("restored") or {}
    require(all(r.get(k)==v for k,v in dict(write_hz="40000000",qualified="1",lease_ms="0",rows="16",pipe="1",transfer="stream").items()), "return to qualified idle not proven")
    # Reports restore the pre-bench core; this historic JSON does not store
    # its initial value, so do not equate it with the measured core.
    require(r.get("dual_rows") in {"0","1"},"restored core missing")
    return dict(id=expected_id,label=expected_name,hash=next(iter(expected_frames)),intervals_us=[(x["p50_us"],x["p95_us"]) for x in q["rows"]])
def ranking(path,completed):
    with open(path,newline="") as f: records=[q for q in csv.DictReader(f) if q["target"]=="32"]
    require(len(records)==len({r["id"] for r in records})==36,"wrong historical cohort")
    remaining=[dict(id=int(q["id"]),fx=q["name"],historical_p95_us=int(q["interval_p95_us"])) for q in records if int(q["id"]) not in completed]
    return sorted(remaining,key=lambda r:(-r["historical_p95_us"],r["id"]))
if __name__=="__main__":
    a=Path(sys.argv[1]);ids={17,133,135}
    receipts=[]
    for i,n in [(104,"retro32-ultraviolet-cross-current"),(105,"retro32-pixel-rainbow")]:
        receipts.append(audit(json.loads((a/f"first{i}.json").read_text()),i,n));ids.add(i)
    print(json.dumps({"verified":receipts,"excluded_ids":sorted(ids),"next":ranking(sys.argv[2],ids)[:8]},indent=2))
