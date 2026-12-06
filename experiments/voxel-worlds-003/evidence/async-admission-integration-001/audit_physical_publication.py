"""Offline closed-physical, staged-byte and navigation audit; never opens UART."""
import argparse,json,re,subprocess,sys
from pathlib import Path
from urllib.parse import unquote,urlsplit
import audit_ready_image as base
ROOT=base.ROOT;HERE=Path(__file__).resolve().parent
RIG=HERE.parent/'async-admission-physical001'
sys.path.insert(0,str(RIG))
import admission_rig as rig
import analyze
sha=base.sha;read=base.read;git=base.git

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True);args=p.parse_args();assert not args.output.exists()
 package=rig.load_package(HERE/'candidate-image-001/ota-app-only')
 installation=rig.core.verify_install(HERE/'install-candidate-001/receipt.json',package)
 assert not base.source_tree_dirty(ROOT) and base.source_tree_sha256(ROOT)==package['source_tree_sha256']
 stages=[]
 for capture,output,count in [('probe-001','probe-analysis-001',1),('repeats-003','repeats-analysis-003',3),('repeats-010','repeats-analysis-010',10)]:
  replay=analyze.analyze(RIG/capture,package,installation)
  assert replay==read(RIG/output/'analysis.json') and replay['outcome']=='ADMISSION_PASS' and replay['positive_probes']==count
  stages.append(dict(capture=capture,positive_probes=count,analysis_sha256=sha((RIG/output/'analysis.json').read_bytes())))
 frozen=read(RIG/'provenance.json')
 for name,record in frozen['files'].items():
  payload=(ROOT/name).read_bytes();assert sha(payload)==record['sha256'] and len(payload)==record['bytes'],name
 report=HERE.parent/'async-admission-results001/report-003/manifest.json';manifest=read(report);report_checks=0
 for group in ('input_files','helper_files','output_files'):
  for record in manifest[group]:
   payload=Path(record['path']).read_bytes();assert sha(payload)==record['sha256'] and len(payload)==record['bytes'],record['path'];report_checks+=1
 runtime=read(HERE/'selected-runtime-001/results.json')
 assert runtime['outcome']=='AUDITION_CONFIGURED_AND_ADVANCING' and sha((HERE/'selected-runtime-001/uart.jsonl').read_bytes())==runtime['uart_sha256']
 final=rig.identity({r['type']:r for r in runtime['transactions'][-1]['rows']},package)
 assert final==runtime['final_status'] and final['step']>0
 for k,v in dict(scene='amber003-worker',palette=1,paused=False,parallel=True,compute=True,batch_updates=True,prepare_before_wait=True,input_drops=0,telemetry_drops=0).items():assert type(final[k]) is type(v) and final[k]==v,k
 for name,digest in runtime['tool_sha256'].items():assert sha((ROOT/name).read_bytes())==digest,name
 sources=[n for n in git('ls-files','-z','--cached','--others','--exclude-standard').decode().split('\0') if n and (n.startswith(base.PREFIXES) or n in base.EXACT_PATHS)]
 staged=[n for n in git('diff','--cached','--name-only','-z').decode().split('\0') if n];names=sorted(set(sources+staged))
 raw=subprocess.run(['git','cat-file','--batch'],cwd=ROOT,input=''.join(':'+n+'\n' for n in names).encode(),stdout=subprocess.PIPE,check=True).stdout;position=0;checked={}
 for name in names:
  end=raw.index(b'\n',position);header=raw[position:end].split();assert len(header)==3 and header[1]==b'blob',name;size=int(header[2]);payload=raw[end+1:end+1+size];position=end+2+size
  assert payload==(ROOT/name).read_bytes(),name;checked[name]=sha(payload)
 assert position==len(raw)
 docs=[ROOT/'README.md',ROOT/'docs/CURRENT-STATE.md',ROOT/'docs/PERFORMANCE.md',*sorted((ROOT/'docs/voxel-techniques').glob('*.md')),HERE.parents[1]/'serial-ota-prototype/LUNA-HANDOVER.md',HERE/'README.md',RIG/'README.md',report.parent/'REPORT.md',report.parent.parent/'README.md'];links=0
 for path in docs:
  content=re.sub(chr(96)*3+r'.*?'+chr(96)*3,'',path.read_text(encoding='utf-8'),flags=re.S)
  for target in re.findall(r'!?\[[^\]]*\]\(([^)]+)\)',content):
   target=target.strip().strip('<>')
   if not target or target.startswith(('#','https:','http:','mailto:','codex:')):continue
   assert (path.parent/unquote(urlsplit(target).path)).resolve().exists(),(str(path),target);links+=1
 result=dict(outcome='PASS',scope='Offline physical publication proof; no new UART/optical/FPS result',source_commit=package['source_commit'],source_tree_sha256=package['source_tree_sha256'],app_sha256=package['image_sha256'],install_self_test_pass=installation['self_test_pass'],stages=stages,total_positive_probes=14,contexts=42,phase_rows=126,frozen_rig_files=len(frozen['files']),report_binding_checks=report_checks,firmware_input_count=len(sources),staged_file_count=len(staged),navigation_documents=len(docs),local_file_links=links,staged_and_source_sha256=checked)
 args.output.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps({k:v for k,v in result.items() if k!='staged_and_source_sha256'},indent=2))
if __name__=='__main__':main()
