r"""Guarded Kinetic 2x2 on COM13 only. Caller holds Global\CYD-Test-COM13."""
import argparse,collections,json,math,serial,statistics,time
from pathlib import Path
source="b5271a652c80"
image="3ab5b34fab72af35f02e010a23d7ae218e5309131dc479332b6249047febb4ba"
pair=("290b07c676553cb4","0faea9f446bc0c8b")
fields=("source","source_dirty","build_identity","lcd_hz","scene","preset","model","seed","palette","x","y","horizon_override_row","paused","hud","parallel","compute","strip_rows","transport","damage","cap_fps","touch_ready","input_drops","telemetry_drops")
controls=dict(scene="vault-kinetic-machina",preset=0,model="default",seed=1447842891,palette=0,x=.5,y=.5,horizon_override_row=-1,lcd_hz=40000000,hud=False,transport="stream",strip_rows=8,damage=False,cap_fps=0)
def match(row, expected):
    return all(row.get(k)==v for k,v in expected.items())
class Lines:
    def __init__(self):
        self.buf=b"";self.rows=collections.deque();self.bad=0
    def feed(self, data):
        self.buf+=data
        while b"\n" in self.buf:
            b,self.buf=self.buf.split(b"\n",1)
            try: d=json.loads(b[b.index(b"{"):])
            except (UnicodeError,ValueError):
                if b"{" in b:self.bad+=1
                continue
            if isinstance(d,dict):self.rows.append(d)
        if len(self.buf)>8192:
            self.buf=b"";self.bad+=1
class Port:
    def __init__(self,s,notes):
        self.s=s;self.lines=Lines();self.notes=notes;self.state={}
    def write(self,cmd):
        self.s.write((cmd+"\n").encode("ascii"));self.s.flush()
    def read(self,end):
        while time.monotonic()<end:
            if self.lines.rows:return self.lines.rows.popleft()
            self.lines.feed(self.s.read(self.s.in_waiting or 1))
        raise TimeoutError("serial response deadline")
    def response(self,kind,wait,pred=None):
        end=time.monotonic()+wait
        while True:
            x=self.read(end);t=x.get("type")
            if t in ("error","busy"):raise RuntimeError((t,x.get("message")))
            if t==kind and (pred is None or pred(x)):return x
    def drain_before_send(self):
        self.lines.rows.clear()
        if self.s.in_waiting:self.lines.feed(self.s.read(self.s.in_waiting))
        self.lines.rows.clear()
    def query(self,kind="status",command="status",cond=None):
        for n in range(3):
            self.drain_before_send()
            self.write(command)
            try:return self.response(kind,5,cond)
            except TimeoutError:
                self.notes.append({"retry_query":command,"attempt":n+1})
        raise TimeoutError(command)
    def set(self,cmd,**expected):
        if match(self.state,expected):return self.state
        self.drain_before_send()
        self.write(cmd)
        pred=lambda x:match(x,expected)
        try:self.state=self.response("status",2.5,pred)
        except TimeoutError:
            self.notes.append({"verification_fallback":cmd})
            self.state=self.query(cond=pred)
        return self.state
    def bench(self,count,expected):
        self.drain_before_send()
        self.write(f"bench {count}")
        end=time.monotonic()+45; rows=[]; begin=None
        while True:
            x=self.read(end);t=x.get("type")
            if t in ("error","busy"):raise RuntimeError((t,x.get("message")))
            if t=="bench_begin":
                assert begin is None
                begin=x
            if t=="sample":rows.append(x)
            if t=="bench_end":break
        identity=(*[begin.get(k) for k in ("source","simulation","samples","warmup")],x["state_hash"],x["frame_hash"])
        assert identity==(source,"one-fixed-step-per-present",count,30,*pair),identity
        assert match(begin,{k:v for k,v in expected.items() if k != "lcd_hz"})
        assert x["samples"]==count and len(rows)==count and x["external_commands"]==0
        assert [i["i"] for i in rows]==list(range(count))
        assert all(i["steps"]==1 and i["interval_us"]>0 and i["request_id"]==begin["request_id"]==x["request_id"] for i in rows)
        return begin,rows,x
def clean(s):return {k:s[k] for k in fields}
def test_parser():
    p=Lines();p.feed(b'noise\n{"type":"sta');p.feed(b'tus","compute":tr');assert not p.rows
    p.feed(b'ue}\r\n{"type":"garbage"}\n{"type":"sample"');assert len(p.rows)==2
    p.feed(b',"i":1}\n{broken}\n')
    assert [q["type"] for q in p.rows]==["status","garbage","sample"] and p.rows[0]["compute"] and p.bad==1
    assert match(p.rows[0],{"compute":True}) and not match(p.rows[0],{"compute":False})
    print("Complete-line fragmentation and status predicate checks passed.",flush=True)
def main():
    parser=argparse.ArgumentParser();parser.add_argument("--self-test",action="store_true");parser.add_argument("--out",type=Path)
    args=parser.parse_args()
    test_parser()
    if args.self_test:return
    d=Path(__file__).parent;assert args.out and not args.out.exists()
    anchor=json.loads((d/"com13-flash-evidence.json").read_text())["protected"]["nvs"]
    proof=json.loads((d/"candidate40"/"flash-proof.json").read_text())
    assert proof["app"]==image and proof["areas_unchanged"]
    s=serial.Serial();s.port="COM13";s.baudrate=115200;s.timeout=.20;s.dtr=False;s.rts=False
    data={"source":source,"app":image,"windows":[],"notes":[],"complete":False}
    with s:
        c=Port(s,data["notes"])
        touched=False;old=None;active_bench=False
        try:
            old=c.query();c.state=old;assert match(old,{"source":source,"source_dirty":True,"build_identity":"VISIONS_BUILD:"+source+":dirty","ready":True,"scene":"vault-depths","model":"default","seed":1447842884,"lcd_hz":40000000,"transport":"stream","strip_rows":8,"damage":False})
            data["initial"]=clean(old)
            guard=c.query("com13_nvs_guard","guard nvs",lambda x:x.get("read_only") is True)
            assert guard["sha256"]==anchor
            touched=True
            c.set("pause 1",paused=True)
            c.set("scene vault-kinetic-machina",scene=controls["scene"],seed=controls["seed"],preset=0,model="default")
            c.state=c.query()
            c.set("pause 1",paused=True)
            c.set("params 0.5 0.5",x=.5,y=.5)
            c.set("palette 0",palette=0)
            c.set("horizon auto",horizon_override_row=-1)
            c.set("hud 0",hud=False)
            c.set("cap 0",cap_fps=0)
            for p,k in [(0,0),(0,1),(1,1),(1,0)]:
                c.set(f"parallel {p}",parallel=bool(p))
                c.set(f"compute {k}",compute=bool(k))
                want=controls|dict(parallel=bool(p),compute=bool(k))
                st=c.query(cond=lambda x:match(x,want|{"paused":True}))
                time.sleep(.20)
                active_bench=True
                begin,rows,finish=c.bench(48,want)
                active_bench=False
                final=c.query(cond=lambda x:match(x,want|{"paused":True}))
                c.state=final
                assert finish["telemetry_drops"]==st["telemetry_drops"]==final["telemetry_drops"]
                assert st["input_drops"]==final["input_drops"]
                cols=("interval_us","sim_us","raster_us","present_us","join_us","wait_us","service_gap_us")
                stats={n:{"p50":statistics.median(x[n] for x in rows),"p95":sorted(x[n] for x in rows)[math.ceil(48*.95)-1]} for n in cols}
                data["windows"].append(dict(parallel=p,compute=k,stats=stats,begin=begin,end=finish,samples=rows))
                print("COM13",p,k,stats["interval_us"],stats["sim_us"],stats["raster_us"],flush=True)
        finally:
            try:
                if touched and old is not None:
                    if active_bench:
                        c.write("stop")
                        c.response("stopped",8)
                    c.state=c.query()
                    c.set("pause 1",paused=True)
                    c.set("scene "+old["scene"],scene=old["scene"],seed=old["seed"],model=old["model"])
                    c.state=c.query()
                    c.set("pause 1",paused=True)
                    c.set(f"preset {old['preset']}",preset=old["preset"])
                    c.set("pause 1",paused=True)
                    c.set(f"params {old['x']} {old['y']}",x=old["x"],y=old["y"])
                    c.set(f"palette {old['palette']}",palette=old["palette"])
                    c.set(f"horizon {old['horizon_override_row'] if old['horizon_override_row']>=0 else 'auto'}",horizon_override_row=old["horizon_override_row"])
                    c.set(f"hud {int(old['hud'])}",hud=old["hud"])
                    c.set(f"cap {old['cap_fps']}",cap_fps=old["cap_fps"])
                    c.set(f"parallel {int(old['parallel'])}",parallel=old["parallel"])
                    c.set(f"compute {int(old['compute'])}",compute=old["compute"])
                    c.set(f"pause {int(old['paused'])}",paused=old["paused"])
                    final=c.query()
                    data["final"]=clean(final)
                    saved={k:old[k] for k in fields if k not in ("input_drops","telemetry_drops")}
                    data["restored"]=match(final,saved)
                    last=c.query("com13_nvs_guard","guard nvs",lambda x:x.get("read_only") is True)
                    data["nvs_unchanged"]=last["sha256"]==anchor
                    data["complete"]=len(data["windows"])==4 and data["restored"] and data["nvs_unchanged"]
                    print("Restored:",data["restored"],"NVS unchanged:",data["nvs_unchanged"],flush=True)
            finally:
                data["malformed_lines"]=c.lines.bad
                with args.out.open("x",encoding="utf8") as f:json.dump(data,f,indent=2)
    assert data["complete"]
if __name__=="__main__":main()

