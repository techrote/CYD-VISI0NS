"""Assemble a source-bound owner evaluator only from complete CI qualifications."""
import argparse,hashlib,html,json,os,shutil,subprocess,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def require(condition,message):
 if not condition:raise ValueError(message)
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--artifacts',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
 a=p.parse_args();art=a.artifacts.resolve();out=a.output.resolve()
 head=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip()
 out.mkdir(parents=True,exist_ok=False);bundle=out/('vcr-evaluator-'+head[:12]);bundle.mkdir()
 q=bundle/'qualification';q.mkdir();builds=[];source_digest=None
 for profile in ('O2','O3','sanitizer'):
  source=art/('vcr-native-'+profile);r=json.loads((source/'qualification.json').read_text())
  require(r['status']=='PASS' and r['source_commit']==head and len(r['checks'])==11,'Incomplete/wrong-source native '+profile)
  if profile=='sanitizer':require(r['sanitizer'] and r['leak_check'],'Sanitizer/leak coverage missing')
  for check in r['checks']:require(check['status']=='PASS' and digest(source/check['log'])==check['sha256'],'Native log binding failed')
  shutil.copytree(source,q/('native-'+profile))
 for environment in ('cyd-lab-o2','cyd-lab-o3','cyd-oil-o2','cyd-oil-o3','cyd-renaissance-o2','cyd-renaissance-o3'):
  source=art/('vcr-firmware-'+environment);r=json.loads((source/'build-manifest.json').read_text())
  require(r['source_commit']==head and r['environment']==environment,'Wrong-source firmware')
  for name,entry in r['files'].items():
   require((source/name).stat().st_size==entry['bytes'] and digest(source/name)==entry['sha256'],'Firmware hash/size mismatch')
  source_digest=source_digest or r['source_digest'];require(r['source_digest']==source_digest,'Mixed firmware source digests')
  builds.append({k:r[k] for k in ('environment','static_dram_bytes','runtime_md5','files')})
  destination=(bundle/'firmware'/environment if 'renaissance' in environment else q/'firmware'/environment)
  if 'renaissance' in environment:shutil.copytree(source,destination)
  else:destination.mkdir(parents=True);shutil.copy2(source/'build-manifest.json',destination/'build-manifest.json')
 model=art/'vcr-command-model'
 model_receipt=json.loads((model/'vcr-main-validation.json').read_text())
 require(model_receipt['blocks']==40 and model_receipt['sample_frames']==5760 and model_receipt['independent_composite_frames']==252,'Production command model incomplete')
 require(digest(model/'vcr-main-transcript.log')==model_receipt['transcript_sha256'],'Model transcript binding failed')
 require(model_receipt['native_oracle_sha256'] is not None,'Independent model/native oracle comparison missing')
 shutil.copytree(model,q/'command-model')
 visual=art/'vcr-visuals'
 require((visual/'source-commit.txt').read_text().strip()==head,'Wrong-source visual study')
 shutil.copytree(visual,bundle/'previews')
 quality=json.loads((visual/'gallery/oil-native-quality.json').read_text())
 controls=q/'native-images';controls.mkdir()
 for variant in ('reference','fast','rich'):
  for preset in range(3):
   name=f'oil-{variant}-p{preset}-f000.rgb565le';source=visual/'native-images'/name
   require(source.stat().st_size==153600 and digest(source)==quality['input_sha256'][name],'Native pixel control binding failed')
   shutil.copy2(source,controls/name)
 tools=bundle/'tools';tools.mkdir()
 for name in ('owner_compare.py','capture.py','vcr_report.py','oil_report.py'):shutil.copy2(ROOT/'tools'/name,tools/name)
 shutil.copy2(ROOT/'OWNER-EVALUATOR.md',bundle/'OWNER-EVALUATOR.md')
 for name in ('NUMERICAL-SYNTHESIS.md','OIL-COMPUTE-RENAISSANCE-001.md','VISUAL-COMPUTE-RENAISSANCE-001.md'):
  if (ROOT/name).is_file():shutil.copy2(ROOT/name,bundle/name)
 subprocess.run(['git','archive','--format=zip','--prefix=CYD-VISI0NS/','--output='+str(bundle/'source.zip'),head],cwd=ROOT,check=True)
 figures=''
 for preset,name in enumerate(('Marbled film','Broad slick','Fine eddies')):
  figures+=f'<figure><img src="previews/gallery/oil-p{preset}-native-motion.webp" alt="{name}: Reference, Fast, Rich"><figcaption>{name}: Reference / Fast / Rich. Native output at matched simulation ticks; playback is not measured CYD FPS.</figcaption></figure>'
 page='''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>CYD Visual Compute Renaissance 001</title><style>body{margin:0;background:#10151d;color:#e7eef5;font:17px/1.6 system-ui,sans-serif}main{max-width:1120px;margin:auto;padding:40px 24px}h1{font-size:clamp(30px,5vw,56px);line-height:1.1}h2{margin-top:42px}a{color:#73e5d0}code{color:#ffc979}figure{margin:24px 0;padding:12px;border:1px solid #334552;border-radius:12px;background:#17232d}img{width:100%;height:auto;display:block}figcaption{font-size:14px;color:#b8c8d5;padding-top:10px}.status{display:inline-block;padding:6px 12px;border:1px solid #c7a552;color:#f3d888;border-radius:24px}pre{white-space:pre-wrap;overflow-wrap:anywhere;background:#17232d;padding:20px;border-radius:12px}.lead{max-width:850px;font-size:20px}</style><main><div class="status">Draft / HOLD · physical NOT-RUN</div><h1>More motion.<br>Richer oil.</h1><p class="lead">Four standalone oil models for the original ESP32 CYD. Exact preserves the reference pixels; Fast trades fine detail for a smaller field; Rich spends recovered computation on colour, contours and relief.</p><p><a href="OWNER-EVALUATOR.md">Read the owner evaluator</a> · <a href="source.zip">Exact source archive</a> · <a href="PACKAGE-MANIFEST.json">Package identities and hashes</a></p><h2>What changed visually</h2><figure><img src="previews/gallery/oil-native-comparison.png" alt="Three presets, reference, fast and rich comparison"><figcaption>Native RGB565, tick 17. Exact shares Reference's pixels. This is a numerical render, not a photograph of the CYD.</figcaption></figure><h2>Moving comparisons</h2>'''+figures+'''<h2>On the device</h2><p>After the owner installs the selected image, oil starts immediately. Tap and release to change model; hold 0.8 seconds and release to change preset. No host or S3 is needed for playback.</p><h2>Controlled comparison</h2><p>After installation, run this from the extracted package, using the explicitly chosen port and expected MAC:</p><pre>python tools/owner_compare.py --port COM28 --expected-mac b8:bb:11:82:b2:24 --profile O3 --output owner-run-001</pre><p>The launcher never flashes. It checks the installed image, source and device identity, captures the prefilled LCD sweep and serial/dual-core model comparisons, and creates an offline report. Add <code>--snapshots</code> for complete LCD-GRAM/native pixel comparison, or <code>--rows 4 8 16</code> to compare strip sizes.</p><h2>Qualification boundary</h2><p>Native checks, sanitizers, modeled hardware and classic-ESP32 compilation qualify software contracts and builds. Changed-source CYD FPS, actual DMA overlap, heap margin, touch behaviour and GRAM output remain for physical evaluation.</p><p>Source commit: <code>'''+html.escape(head)+'''</code></p></main></html>'''
 (bundle/'START-HERE.html').write_text(page,encoding='utf-8')
 (bundle/'README.txt').write_text('Open START-HERE.html for native moving images and OWNER-EVALUATOR.md for installation/comparison instructions.\nDraft/HOLD. Physical NOT-RUN. No flashing is performed by the evaluator.\n')
 files={p.relative_to(bundle).as_posix():dict(bytes=p.stat().st_size,sha256=digest(p)) for p in sorted(bundle.rglob('*')) if p.is_file()}
 receipt=dict(schema=1,source_commit=head,source_digest=source_digest,workflow_run=os.environ.get('GITHUB_RUN_ID'),disposition='Draft/HOLD',physical='NOT-RUN',files=files,builds=builds)
 (bundle/'PACKAGE-MANIFEST.json').write_text(json.dumps(receipt,indent=2)+'\n')
 archive=out/(bundle.name+'.zip')
 with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as stream:
  for path in sorted(bundle.rglob('*')):
   if path.is_file():stream.write(path,path.relative_to(out))
 with zipfile.ZipFile(archive) as stream:require(stream.testzip() is None,'Invalid evaluator ZIP')
 (out/(archive.name+'.sha256')).write_text(digest(archive)+'  '+archive.name+'\n')
 print(json.dumps(dict(archive=str(archive),bytes=archive.stat().st_size,sha256=digest(archive),source_commit=head,physical='NOT-RUN'),indent=2))
if __name__=='__main__':main()
