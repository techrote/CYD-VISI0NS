"""Exact emitted scalar widths; synthetic evidence, no UART or device."""
from pathlib import Path
import argparse,hashlib,json,re,shutil,subprocess,sys
HERE=Path(__file__).resolve().parent
TOKEN=re.compile(r'("(?:[^"\\]|\\.)*")\s*:\s*("(?:[^"\\]|\\.)*"|true|false|null|-?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)')
WIDE={'accepted_jobs','completed_jobs','completed_contexts','promoted_jobs','last_displayed_sequence','last_displayed_revision','final_prepared_sequence'}
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def bound(line):
 pairs=json.loads(line,object_pairs_hook=lambda p:p);event=dict(pairs);assert len(event)==len(pairs);seen=[]
 def replace(m):
  key=json.loads(m[1]);value=event[key];seen.append(key)
  if key in ('x','y'):
   assert isinstance(value,(int,float)) and not isinstance(value,bool) and 0<=value<=1 and re.fullmatch(r'-?[01]\.\d{6}',m[2]);token='-0.000000'
  elif isinstance(value,bool):token='false'
  elif isinstance(value,int):token=str(2**(64 if key in WIDE else 32)-1)
  elif isinstance(value,float):raise AssertionError('unbounded float')
  else:token=m[2]
  if key=='source':token=json.dumps('f'*12)
  if key=='build_identity':token=json.dumps('VISIONS_BUILD:'+'f'*12+':dirty:'+'f'*64)
  if key in ('scene','saved_scene'):token=json.dumps('s'*47)
  if key=='outcome':token=json.dumps('engine-stop-quarantine')
  if key=='horizon_override_row':token='144'
  return m[0][:m.start(2)-m.start()]+token
 bounded=TOKEN.sub(replace,line);assert seen==list(event);json.loads(bounded);return bounded
def main():
 p=argparse.ArgumentParser();p.add_argument('--host',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=False)
 commands=[json.loads(s) for s in (a.host/'commands.jsonl').read_text().splitlines()];stdout=next(r['stdout'] for r in commands if 'BEGIN_SYNTHETIC_DISPLAY_UART' in r['stdout']);raw=stdout.split('BEGIN_SYNTHETIC_DISPLAY_UART\n')[1].split('END_SYNTHETIC_DISPLAY_UART')[0]
 limits={};lines=[]
 for line in raw.splitlines():
  event=json.loads(line)
  if not event['type'].startswith('async_display_'):continue
  value=bound(line);n=len(value.encode())+1;assert n<=1535;limits[event['type']]=max(limits.get(event['type'],0),n);lines.append(value)
 assert set(limits)=={'async_display_begin','async_display_resource','async_display_sample','async_display_end'}
 assert bound('{"x":0.130000,"y":0.870000}')=='{"x":-0.000000,"y":-0.000000}'
 for invalid in ('{"x":0.13}','{"x":-0.130000}','{"x":1.000001}','{"x":0.130000,"x":0.870000}'):
  try:bound(invalid)
  except AssertionError:pass
  else:raise AssertionError('invalid token/duplicate accepted')
 # Run the preserved normal status/finish checker on ACTUAL generated main.
 tree=out/'capacity-tree'
 files=['src/platform/esp32/main.cpp','src/platform/esp32/telemetry.h','include/visions/build.h','src/population/population.cpp','src/kernel_scenes/registry.cpp','tests/display/check_telemetry_capacity.py']
 for name in files:
  src=HERE/'overlay'/name
  if not src.exists():src=HERE/'base'/name
  dest=tree/name;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src,dest)
 r=subprocess.run([sys.executable,str(tree/'tests/display/check_telemetry_capacity.py')],text=True,encoding='utf8',capture_output=True);(out/'normal-capacity.log').write_text(r.stdout+r.stderr,encoding='utf8');assert r.returncode==0,r.stdout+r.stderr
 normal=json.loads(r.stdout)
 receipt=dict(outcome='PASS',scope='Exact emitted token + actual-source normal status/finish bounds; no UART/device',new_event_bytes_including_LF=limits,formatter_bytes=1536,ring_usable_bytes=4095,closure='drain each new record; end drained before existing status quartet',normal_status_burst_bytes=normal['status_burst_bytes'],normal_finish_batch_bytes=normal['finish_batch_bytes'],normal_finish_margin=normal['minimum_remaining_ring_bytes'],bounded_lines=lines,regressions='%.6f trailing zeros/signed zero; short/invalid/duplicate tokens refused',inputs_sha256={'main_adapter':sha(HERE/'main-adapter.inc'),'generated_main':sha(HERE/'overlay/src/platform/esp32/main.cpp'),'host_commands':sha(a.host/'commands.jsonl'),'helper':sha(Path(__file__))})
 (out/'results.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8');print(json.dumps({k:v for k,v in receipt.items() if k!='bounded_lines'},indent=2))
if __name__=='__main__':main()
