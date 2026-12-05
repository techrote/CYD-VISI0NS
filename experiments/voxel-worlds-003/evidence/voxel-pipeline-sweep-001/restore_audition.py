import json,time
from pathlib import Path
import serial
OUT=Path(__file__).resolve().parent;raw=OUT/'restore-uart.jsonl'
with raw.open('x',encoding='ascii',newline='\n') as log:
 start=time.monotonic_ns();s=serial.Serial(port=None,baudrate=115200,timeout=.2,write_timeout=2);s.dtr=False;s.rts=False;s.port='COM28';s.open();pending=bytearray();records=[];rid=400
 def recv(timeout=5):
  deadline=time.monotonic()+timeout
  while time.monotonic()<deadline:
   b=s.read(512)
   if b:
    log.write(json.dumps({'t_ns':time.monotonic_ns()-start,'direction':'rx','hex':b.hex()},separators=(',',':'))+'\n');log.flush();pending.extend(b)
   while b'\n' in pending:
    line,_,rest=pending.partition(b'\n');pending[:]=rest;line=line.strip()
    if line.startswith(b'{'):
     r=json.loads(line.decode());records.append(r)
     if r.get('type')=='error':raise RuntimeError(r)
   yield
  raise TimeoutError('UART response timeout')
 def command(c):
  global rid
  rid+=1;b=f'@{rid} {c}\n'.encode();log.write(json.dumps({'t_ns':time.monotonic_ns()-start,'direction':'tx','hex':b.hex()},separators=(',',':'))+'\n');log.flush();s.write(b);s.flush()
  found={}
  for _ in recv(8):
   for r in records:
    if r.get('request_id')==rid and r.get('type') in ('status','touch_status','resource_status','ota_status'):found[r['type']]=r
   if all(k in found for k in ('status','touch_status','resource_status','ota_status')):break
  if found.get('status',{}).get('mac','').lower()!='b8:bb:11:82:b2:24':raise RuntimeError(f'wrong mission board: {found}')
  return found
 try:
  final=None
  for c in ('transport window','damage 0','pipeline 8','parallel 0','compute 0','scene voxelworld','preset 2','palette 0','params 0.5 0.5','hud 0','cap 30','pause 0'):
   final=command(c)
  if final['status'].get('hud') is not False or final['status'].get('paused') is not False or final['status'].get('scene')!='voxelworld' or final['status'].get('preset')!=2:raise RuntimeError('final audition configuration mismatch')
  if final['ota_status'].get('running_offset')!=0x190000 or final['ota_status'].get('image_state')!=2:raise RuntimeError('candidate006 is not running VALID')
  (OUT/'final-audition-status.json').write_text(json.dumps(final,indent=2)+'\n',encoding='utf-8')
  print(json.dumps({'scene':final['status']['scene'],'preset':final['status']['preset'],'hud':final['status']['hud'],'cap_fps':final['status']['cap_fps'],'transport':final['status']['transport'],'strip_rows':final['status']['strip_rows'],'heap_free':final['status']['heap_free'],'largest_block':final['status']['largest_block'],'ota':final['ota_status']},indent=2))
 finally:s.close()
