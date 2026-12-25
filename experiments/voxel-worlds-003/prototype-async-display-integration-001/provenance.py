"""Freeze current overlay, replay, native/bounds/target and exact artifact input gates."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess
HERE=Path(__file__).resolve().parent;CORE=HERE.parent/'prototype-async-display-001'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);a=p.parse_args();out=a.output.resolve()
 if out.exists():raise FileExistsError(out)
 base=json.loads((HERE/'base-inputs.json').read_text());overlay=json.loads((HERE/'overlay-inputs.json').read_text());core=json.loads((HERE/'core-inputs.json').read_text())
 for name,value in base['files'].items():assert sha(HERE/'base'/name)==value,name
 for name,value in overlay['overlay_sha256'].items():assert sha(HERE/'overlay'/name)==value,name
 for name,entry in core['files'].items():
  source=CORE/name;assert sha(source)==entry['sha256'],name
  raw=source.read_bytes()
  if source.suffix=='.cpp' and not raw.startswith(b'#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT)'):
   raw=b'#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT) || defined(VISIONS_ASYNC_DISPLAY_HOST_MODEL)\n'+raw+b'\n#endif\n'
  assert (HERE/'overlay'/entry['overlay']).read_bytes()==raw and sha(HERE/'overlay'/entry['overlay'])==entry['overlay_sha256'],name
 public_headers=0
 for source in (CORE/'frozen/shared/include').rglob('*'):
  if source.is_file():assert sha(source)==sha(HERE/'base/include'/source.relative_to(CORE/'frozen/shared/include'));public_headers+=1
 host=json.loads((HERE/'evidence/host-002/results.json').read_text());assert host['outcome']=='PASS'
 for name,value in host['input_sha256'].items():assert sha(HERE/name)==value,name
 for name,value in host['artifact_sha256'].items():assert sha(Path(host['build'])/'Release'/name)==value,name
 target=json.loads((HERE/'evidence/target-002/results.json').read_text());assert target['outcome']=='PASS' and target['overlay_sha256']==overlay['overlay_sha256'];shadow=Path(target['shadow'])
 assert sha(HERE/'base-inputs.json')==target['base_inputs_sha256'] and sha(HERE/'overlay-inputs.json')==target['overlay_inputs_sha256'] and sha(HERE/'async-display.patch')==target['patch_sha256']
 for name,value in target['artifacts'].items():assert sha(shadow/name)==value,name
 image=shadow/'.pio/build/cyd-serial-ota-async-display/firmware.bin';assert target['embedded_marker'].encode() in image.read_bytes()
 bounds=json.loads((HERE/'evidence/bounds-002/results.json').read_text());assert bounds['outcome']=='PASS'
 assert bounds['new_event_bytes_including_LF']=={'async_display_begin':899,'async_display_resource':270,'async_display_sample':788,'async_display_end':1172}
 end=next(json.loads(line) for line in bounds['bounded_lines'] if json.loads(line)['type']=='async_display_end');assert end['saved_scene']=='s'*47 and all(key in end for key in ('released','back_allocated','started'))
 inputs={'main_adapter':HERE/'main-adapter.inc','generated_main':HERE/'overlay/src/platform/esp32/main.cpp','host_commands':HERE/'evidence/host-002/commands.jsonl','helper':HERE/'test_bounds.py'}
 for name,path in inputs.items():assert sha(path)==bounds['inputs_sha256'][name],name
 before={name:sha(HERE/name) for name in ('async-display.patch','overlay-inputs.json')}
 r=subprocess.run(['python',str(HERE/'generate.py')],cwd=HERE,text=True,capture_output=True);assert r.returncode==0,r.stderr;assert before=={name:sha(HERE/name) for name in before}
 for path in HERE.glob('*.md'):
  for url in re.findall(r'\]\(([^)]+)\)',path.read_text(encoding='utf8')):
   if not re.match(r'^[a-z]+:',url) and not url.startswith('#'):assert (path.parent/url).exists() or (path.parent/url).resolve()==out,(path,url)
 files={}
 for path in sorted(HERE.rglob('*')):
  if not path.is_file():continue
  rel=path.relative_to(HERE)
  if any(part.startswith(('build','shadow')) or part=='__pycache__' for part in rel.parts[:-1]):continue
  files[rel.as_posix()]={'bytes':path.stat().st_size,'sha256':sha(path)}
 tree=hashlib.sha256(''.join(f'{name}\0{entry["sha256"]}\n' for name,entry in files.items()).encode()).hexdigest()
 result=dict(outcome='PASS',scope='Frozen isolated finite display overlay; host/controller/actual-main/macro-off plus full target compile; physical NOT-RUN',base_commit=base['commit'],current_source_tree_sha256=target['source_tree_sha256'],app_sha256=sha(image),app_bytes=image.stat().st_size,base_count=len(base['files']),import_count=len(core['files']),public_headers_byte_identical_to_core=public_headers,overlay_count=len(overlay['overlay_sha256']),host_artifact_count=len(host['artifact_sha256']),target_artifact_count=len(target['artifacts']),generator_replay='patch and manifest byte-identical',saved_scene_47B_regression='PASS on actual bounded end output',file_count=len(files),inventory_tree_sha256=tree,files=files)
 out.write_text(json.dumps(result,indent=2)+'\n',encoding='utf8');print('PASS',len(files),'files',tree)
if __name__=='__main__':main()
