from pathlib import Path
import hashlib, json, time
import serial
OUT=Path(__file__).resolve().parent
MAC='b8:bb:11:82:b2:24'
raw_path=OUT/'uart.jsonl'
started=time.monotonic_ns()
records=[]
rx=bytearray()
def log(direction, data, f):
    if data:
        f.write(json.dumps({'t_ns':time.monotonic_ns()-started,'direction':direction,'hex':data.hex()},separators=(',',':'))+'\n')
        f.flush()
port=serial.Serial(port=None, baudrate=115200, timeout=.2, write_timeout=3)
port.dtr=False; port.rts=False; port.port='COM28'
try:
    with raw_path.open('x',encoding='ascii',newline='\n') as f:
        port.open()
        if port.dtr is not False or port.rts is not False:
            raise RuntimeError('DTR/RTS did not remain low')
        quiet=time.monotonic()+.35
        while time.monotonic()<quiet:
            data=port.read(512)
            if data:
                log('rx_preflight',data,f); quiet=time.monotonic()+.15
        tx=b'@1 status\n'; log('tx',tx,f); port.write(tx); port.flush()
        deadline=time.monotonic()+8
        while time.monotonic()<deadline:
            data=port.read(512)
            if data:
                log('rx',data,f); rx.extend(data)
            while b'\n' in rx:
                line,_,rest=rx.partition(b'\n'); rx=bytearray(rest)
                line=line.strip()
                if not line.startswith(b'{'): continue
                record=json.loads(line.decode('utf-8'))
                if record.get('request_id')==1 and record.get('type') in {'status','touch_status','resource_status','ota_status'}:
                    records.append(record)
            if {r['type'] for r in records} >= {'status','touch_status','resource_status','ota_status'}:
                break
        else:
            raise TimeoutError('read-only status bundle did not complete')
finally:
    if port.is_open: port.close()
bundle={r['type']:r for r in records}
st,ota=bundle['status'],bundle['ota_status']
if st.get('mac','').lower()!=MAC:
    raise RuntimeError(f'mission MAC mismatch: {st.get("mac")}')
if st.get('board')!='ESP32-2432S028R-ILI9341' or st.get('ready') is not True:
    raise RuntimeError('mission application is not ready on the expected board')
result={'outcome':'READ_ONLY_STATUS_PASS','port':'COM28','dtr':False,'rts':False,'modem_reset_used':False,'flash_write':False,'identity':bundle}
(OUT/'preflight.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
sha=hashlib.sha256(raw_path.read_bytes()).hexdigest()
(OUT/'README.md').write_text('# COM28 read-only horizon-control preflight\n\nQueried `@1 status` at 115,200 baud with DTR=RTS=false. No modem reset, reboot, firmware write, or other serial port was used. MAC and CYD profile were checked before recording PASS.\n\n- Board MAC: `'+st['mac']+'`\n- Running source tree: `'+str(ota.get('source_tree_sha256'))+'`\n- Running/selected slot: `'+hex(int(ota.get('running_offset',0)))+'` / `'+hex(int(ota.get('selected_offset',0)))+'`\n- Image state: `'+str(ota.get('image_state'))+'`\n- Scene/preset: `'+str(st.get('scene'))+'` / `'+str(st.get('preset'))+'`\n- UART SHA-256: `'+sha+'`\n',encoding='utf-8')
files=[p for p in OUT.iterdir() if p.is_file() and p.name!='SHA256SUMS.txt']
(OUT/'SHA256SUMS.txt').write_text(''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n' for p in sorted(files)),encoding='ascii')
print(json.dumps({'outcome':result['outcome'],'mac':st['mac'],'scene':st.get('scene'),'preset':st.get('preset'),'horizon_override_row':st.get('horizon_override_row'),'source_tree_sha256':ota.get('source_tree_sha256'),'running_offset':ota.get('running_offset'),'selected_offset':ota.get('selected_offset'),'image_state':ota.get('image_state'),'heap_free':st.get('heap_free'),'largest_block':st.get('largest_block')},indent=2))
