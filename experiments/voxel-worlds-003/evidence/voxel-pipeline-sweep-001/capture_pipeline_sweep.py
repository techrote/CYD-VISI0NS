import json, math, statistics, sys, time, hashlib
from pathlib import Path
import serial

OUT = Path(sys.argv[1]).resolve()
EXPECTED_MAC = "b8:bb:11:82:b2:24"
EXPECTED_TREE = "9ad0b629c1133a9b873903848a2f507fd5c47ea024f2ee27f90391f9e86e7a37"
SCENES = [("voxelworld", (2,1,0))]
MODES = ([(f"rows{rows}_compute{compute}",0,compute,rows,"window") for rows in (4,8,16) for compute in (0,1)] + [(f"rows16_parallel{parallel}",parallel,1,16,"window") for parallel in (0,1)] + [(f"rows16_parallel1_{transport}",1,1,16,transport) for transport in ("window","stream")])
SAMPLES=96

class Capture:
    def __init__(self, path):
        self.file=path.open('x',encoding='ascii',newline='\n')
        self.start=time.monotonic_ns()
        self.rx=bytearray()
        self.records=[]
    def log(self,direction,b):
        if b:
            self.file.write(json.dumps({"t_ns":time.monotonic_ns()-self.start,"direction":direction,"hex":b.hex()},separators=(',',':'))+'\n')
            self.file.flush()
    def close(self): self.file.close()
    def send(self,port,rid,command):
        b=f"@{rid} {command}\n".encode('ascii')
        self.log('tx',b);port.write(b);port.flush()
    def pump(self,port,timeout):
        data=port.read(512)
        if data:
            self.log('rx',data);self.rx.extend(data)
            if len(self.rx)>131072: raise RuntimeError('UART line buffer exceeded')
        while b'\n' in self.rx:
            line,_,rest=self.rx.partition(b'\n');self.rx=bytearray(rest)
            line=line.strip()
            if not line or not line.startswith(b'{'): continue
            try: record=json.loads(line.decode('utf-8'))
            except Exception as e: raise RuntimeError(f'malformed JSON UART line: {line[:180]!r}') from e
            if not isinstance(record,dict): raise RuntimeError('JSON record is not an object')
            self.records.append(record)
        return time.monotonic()
    def wait(self,port,predicate,timeout,description):
        start=len(self.records); deadline=time.monotonic()+timeout
        while time.monotonic()<deadline:
            self.pump(port,min(.5,max(.01,deadline-time.monotonic())))
            new=self.records[start:]
            errors=[r for r in new if r.get('type') in ('error','busy')]
            if errors: raise RuntimeError(f'{description}: {errors[-1]}')
            value=predicate(new)
            if value is not None: return value,new
        raise TimeoutError(f'timeout waiting for {description}; records={self.records[start:][-8:]}')
    def status_bundle(self,port,rid,command,timeout=8):
        self.send(port,rid,command)
        wanted=('status','touch_status','resource_status','ota_status')
        def pred(records):
            for s in reversed(records):
                if s.get('type')!='status' or s.get('request_id')!=rid: continue
                bundle={s.get('type'):s}
                for r in records:
                    if r.get('request_id')==rid and r.get('type') in wanted: bundle[r['type']]=r
                if all(k in bundle for k in wanted): return bundle
            return None
        bundle,records=self.wait(port,pred,timeout,f'status bundle for {command}')
        if bundle['status'].get('mac','').lower()!=EXPECTED_MAC: raise RuntimeError('mission MAC mismatch; stopped before further commands')
        return bundle

raw=Capture(OUT/'uart.jsonl')
port=serial.Serial(port=None,baudrate=115200,timeout=.2,write_timeout=3)
port.dtr=False;port.rts=False;port.port='COM28'
results=[]
def save():
    (OUT/'results.json').write_text(json.dumps({"schema":1,"expected_mac":EXPECTED_MAC,"expected_source_tree_sha256":EXPECTED_TREE,"samples_per_bench":SAMPLES,"benchmarks":results},indent=2)+'\n',encoding='utf-8')
try:
    port.open()
    if port.dtr is not False or port.rts is not False: raise RuntimeError('DTR/RTS were not retained low')
    # Drain preexisting bytes before first identity request; no modem reset.
    quiet=time.monotonic()+.35
    while time.monotonic()<quiet:
        data=port.read(512)
        if data: raw.log('rx_preflight',data); quiet=time.monotonic()+.15
    pre=raw.status_bundle(port,1,'status')
    st,ota=pre['status'],pre['ota_status']
    identity={"status":st,"touch_status":pre['touch_status'],"resource_status":pre['resource_status'],"ota_status":ota}
    if st.get('ready') is not True or st.get('board')!='ESP32-2432S028R-ILI9341': raise RuntimeError(f'not ready/expected CYD: {st}')
    if ota.get('source_tree_sha256')!=EXPECTED_TREE or ota.get('image_state')!=2 or ota.get('state_result')!=0 or ota.get('qualification_reject') is not False or ota.get('selected_offset')!=ota.get('running_offset'):
        raise RuntimeError(f'installed image is not qualified candidate 006: {ota}')
    (OUT/'preflight.json').write_text(json.dumps(identity,indent=2)+'\n',encoding='utf-8')
    settings=['hud 0','cap 0','transport window','damage 0','pipeline 8','parallel 0','compute 0','params 0.5 0.5','pause 0']
    rid=10
    for setting in settings:
        snap=raw.status_bundle(port,rid,setting);rid+=1
        if snap['status'].get('mac','').lower()!=EXPECTED_MAC: raise RuntimeError('mission MAC changed')
    total=len(SCENES)*3*len(MODES);done=0
    for scene,palettes in SCENES:
      for preset,palette in enumerate(palettes):
        for mode,parallel,compute,rows,transport in MODES:
          cfg=[f'transport {transport}',f'damage 0',f'scene {scene}',f'preset {preset}',f'palette {palette}',f'pipeline {rows}',f'parallel {parallel}',f'compute {compute}']
          snap=None
          for setting in cfg:
            snap=raw.status_bundle(port,rid,setting);rid+=1
          status=snap['status']; ota=snap['ota_status']
          if status.get('scene')!=scene or status.get('preset')!=preset or status.get('palette')!=palette:
            raise RuntimeError(f'configuration mismatch: {status}')
          if status.get('paused') is not False: raise RuntimeError('pause invariant failed')
          if ota.get('source_tree_sha256')!=EXPECTED_TREE or ota.get('image_state')!=2 or ota.get('qualification_reject') is not False: raise RuntimeError('firmware identity/state changed during baseline')
          hud_rid=rid; bench_rid=rid+1; rid+=2
          commands=f'@{hud_rid} hud 0\n@{bench_rid} bench {SAMPLES}\n'.encode('ascii')
          raw.log('tx',commands); port.write(commands); port.flush()
          def bench_pred(records):
            hud={}
            for r in records:
              if r.get('request_id')==hud_rid and r.get('type') in ('status','touch_status','resource_status','ota_status'):
                hud[r['type']]=r
            hud_bundle=hud if all(k in hud for k in ('status','touch_status','resource_status','ota_status')) else None
            begin=next((r for r in records if r.get('type')=='bench_begin' and r.get('request_id')==bench_rid),None)
            end=next((r for r in records if r.get('type')=='bench_end' and r.get('request_id')==bench_rid),None)
            samples=[r for r in records if r.get('type')=='sample' and r.get('request_id')==bench_rid]
            if hud_bundle and begin and end and len(samples)==SAMPLES: return (hud_bundle,begin,samples,end)
            return None
          (hud_bundle,begin,samples,end),allrecords=raw.wait(port,bench_pred,75,f'{scene} preset {preset} {mode} benchmark')
          if hud_bundle['status'].get('hud') is not False or begin.get('hud') is not False: raise RuntimeError('HUD comparison invalid')
          follow=raw.status_bundle(port,bench_rid,'status')
          if len(samples)!=SAMPLES or sorted(r.get('i') for r in samples)!=list(range(SAMPLES)): raise RuntimeError('sample sequence incomplete')
          if end.get('external_commands')!=0: raise RuntimeError(f'external commands contaminated bench: {end}')
          if begin.get('strip_rows')!=rows or begin.get('parallel')!=(parallel==1) or begin.get('compute')!=(compute==1) or begin.get('transport')!=transport or begin.get('cap_fps')!=0: raise RuntimeError(f'benchmark settings mismatch: {begin}')
          fields=('sim_us','raster_us','compose_us','submit_us','wait_us','present_us','interval_us','main_render_us','worker_render_us','join_us','service_gap_us','heap_free','largest_block','generated_pixels','transmitted_pixels','submissions','skipped_tiles')
          metrics={}
          for field in fields:
            vals=sorted(int(r[field]) for r in samples if field in r)
            if vals:
              metrics[field]={"median":statistics.median(vals),"p95":vals[math.ceil(.95*len(vals))-1],"max":vals[-1]}
          interval=metrics.get('interval_us',{}).get('median')
          entry={"scene":scene,"preset":preset,"palette":palette,"mode":mode,"parallel":parallel,"compute":compute,"strip_rows":rows,"transport":transport,"samples":len(samples),"bench_begin":begin,"bench_end":end,"metrics":metrics,"median_fps_from_interval":round(1e6/interval,3) if interval else None,"state_hash":end.get('state_hash'),"frame_hash":end.get('frame_hash'),"frame_hash_scope":end.get('frame_hash_scope'),"telemetry_drops":end.get('telemetry_drops'),"final_status":follow['status'],"final_resources":follow['resource_status']}
          results.append(entry);save();done+=1
          print(f'[{done}/{total}] {scene} p{preset} {mode}: median interval={interval} us, fps={entry["median_fps_from_interval"]}, median raster={metrics.get("raster_us",{}).get("median")} us, drops={entry["telemetry_drops"]}',flush=True)
    # Leave a clean moving voxel-world audition at the normal 30 fps cap.
    for setting in ['scene voxelworld','preset 2','palette 0','parallel 0','compute 0','params 0.5 0.5','hud 0','cap 30','pause 0']:
        final=raw.status_bundle(port,rid,setting);rid+=1
    (OUT/'final-status.json').write_text(json.dumps(final,indent=2)+'\n',encoding='utf-8')
    (OUT/'outcome.json').write_text(json.dumps({"outcome":"PASS","benchmarks":len(results),"notes":["Physical CYD telemetry only; software frame hashes are not LCD readbacks.","No firmware was flashed for this pipeline sweep; COM28 was opened DTR=RTS=false with candidate006 active.","All work used source-tree fingerprint 9ad0b629c1133a9b873903848a2f507fd5c47ea024f2ee27f90391f9e86e7a37."]},indent=2)+'\n',encoding='utf-8')
finally:
    save()
    port.close()
    raw.close()

