"""Strict offline VCR-001 timing/native-oracle comparison; never opens serial."""
import argparse,csv,hashlib,itertools,json,math,re,statistics
from pathlib import Path
VARIANTS=('reference','exact','fast','rich')
COMMANDS={'VCRCHECK','VCRFRAMES','VCRCOMPUTE'}
RAW_TAGS={'VTT','VTP','VTR','VTS','VTW','VTO','VTI','VTM','VTB','VTJ'}
SCOPE={'VTT':'frame wall','VTP':'field preparation wall','VTR':'raster wall',
 'VTS':'LCD submission including native RGB565 conversion','VTW':'explicit DMA wait',
 'VTO':'observed DMA borrow interval, overlaps raster','VTI':'completion interval including yield',
 'VTM':'main useful generation','VTB':'worker useful generation','VTJ':'worker join wait'}

def fields(line):
 d={}
 for cell in line.split(',')[1:]:
  if '=' not in cell:continue
  k,v=cell.split('=',1)
  if not k or k in d:raise ValueError('Duplicate/empty field: '+line)
  d[k]=v
 return d

def number(d,k,low=0,high=0xffffffff):
 v=d.get(k,'')
 if not re.fullmatch(r'\d+',v) or not low<=int(v)<=high:raise ValueError('Invalid '+k+': '+repr(v))
 return int(v)

def one(lines,tag):
 matches=[x for x in lines if x.startswith(tag+',')]
 if len(matches)!=1:raise ValueError('Expected exactly one '+tag)
 return fields(matches[0])

def blocks(lines):
 active=None;result=[]
 evidence=RAW_TAGS|{'VCR_CONTEXT','VCR_CHECK_CONTEXT','VCR_CHECK_HASH','VCR_FRAME_HASH','VCR_HEAP','VCRCHECK_RESULT','VCR_RESULT'}
 for line in lines:
  c=line.split(',')
  if c[0]=='BEGIN' and len(c)>1 and c[1] in COMMANDS:
   if active:raise ValueError('Nested VCR block')
   active=[c[1],[line]]
  elif active:
   if c[0]=='BEGIN':raise ValueError('Nested command')
   active[1].append(line)
   if c[0]=='END':
    if c!=['END',active[0]]:raise ValueError('Wrong VCR completion')
    result.append(tuple(active));active=None
  elif c[0] in evidence:raise ValueError('Orphaned VCR evidence')
 if active:raise ValueError('Unfinished VCR block')
 return result

def validate_vcr_records(command,records):
 name=command.split()[0].upper()
 if name not in COMMANDS:return None
 parsed=blocks(records)
 if len(parsed)!=1 or parsed[0][0]!=name:raise ValueError('Expected one matching VCR command')
 lines=parsed[0][1];check=name=='VCRCHECK';compute=name=='VCRCOMPUTE'
 allowed=({'VCR_CHECK_CONTEXT','VCR_CHECK_HASH','VCRCHECK_RESULT','VCR_HEAP'} if check else RAW_TAGS|{'VCR_CONTEXT','VCR_FRAME_HASH','VCR_HEAP','VCR_RESULT'})
 if any(x.split(',')[0] not in allowed for x in lines[1:-1]):raise ValueError('Unexpected VCR record')
 ctx=one(lines,'VCR_CHECK_CONTEXT' if check else 'VCR_CONTEXT')
 if ctx.get('version')!='1' or ctx.get('variant') not in VARIANTS:raise ValueError('Unsupported VCR schema/variant')
 variant=ctx['variant'];mode=number(ctx,'mode',2,3);rows=number(ctx,'rows',4,16)
 if number(ctx,'variant_id',0,3)!=VARIANTS.index(variant) or number(ctx,'worker',0,1)!=(mode==3):raise ValueError('Variant/worker mismatch')
 if rows not in (4,8,16):raise ValueError('Unsupported strip height')
 state=number(ctx,'state_bytes',1,65536);active=number(ctx,'active_field_bytes',1,state)
 reserved=number(ctx,'reserved_field_bytes',active,state);expected_grid=5084 if variant=='fast' else 19764
 if active!=expected_grid or reserved!=expected_grid:raise ValueError('Field allocation differs from model')
 heap=one(lines,'VCR_HEAP')
 if heap.get('integrity')!='1':raise ValueError('Heap integrity failed')
 free=number(heap,'free',1)
 if number(heap,'largest',1)>free:raise ValueError('Invalid largest block')
 for k in ('min_free','worker_stack_free','main_stack_free'):number(heap,k)
 for k in ('state_bytes','active_field_bytes','reserved_field_bytes'):
  if heap.get(k)!=ctx.get(k):raise ValueError('Heap/context allocation mismatch')
 hashes={}
 for line in lines:
  if not line.startswith(('VCR_CHECK_HASH,','VCR_FRAME_HASH,')):continue
  d=fields(line);preset=number(d,'preset',0,2);frame=number(d,'frame');rep=0 if check else number(d,'rep',0,2)
  if frame!=(17 if check else 56+43*rep):raise ValueError('Wrong control frame')
  if not check and d.get('scope')!='post_window_software_raster':raise ValueError('Unexpected frame-hash scope')
  digest=d.get('fnv32','')
  if not re.fullmatch('[0-9a-fA-F]{8}',digest) or (preset,rep) in hashes:raise ValueError('Bad/duplicate hash')
  hashes[preset,rep]=(frame,digest.lower())
 if set(hashes)!=set(itertools.product(range(3),(0,) if check else range(3))):raise ValueError('Incomplete hash grid')
 result_tag='VCRCHECK_RESULT' if check else 'VCR_RESULT'
 results=[x for x in lines if x.startswith(result_tag+',')]
 scope='software_hashes_require_native_comparison' if check else 'software_timing_only'
 if len(results)!=1 or results[0]!=result_tag+',PASS,scope='+scope:raise ValueError('VCR command did not pass with expected scope')
 item=dict(command=name,context=ctx,hashes=hashes,heap=heap,samples={})
 if check:return item
 fixed={'operation':'compute' if compute else 'frames','worker_policy':'split-prepare-and-raster' if mode==3 else 'serial','interval_scope':'completion_including_yield','output':'native_rgb565','raster_scope':'reconstruction+palette+rgb565','submission_scope':'native_conversion+driver','ownership_scope':'observed_borrow_overlaps_raster','witness_scope':'after_total_before_interval','width':'320','height':'240','samples':'40','repetitions':'3','warmups':'3','clock':'30_ticks_per_second','spi_hz':'40000000','pipeline_bytes':'20480',
  'strategy':'no-lcd' if compute else 'pingpong','payload_bytes':'0' if compute else '153600','ideal_wire_us':'0' if compute else '30720'}
 if any(ctx.get(k)!=v for k,v in fixed.items()):raise ValueError('VCR workload/display scope mismatch')
 if ctx.get('worker_stack_bytes') not in ({'3072'} if mode==3 else {'0','3072'}):raise ValueError('Unsupported worker stack allocation')
 samples={}
 for line in lines:
  c=line.split(',')
  if c[0] not in RAW_TAGS:continue
  if len(c)!=46 or c[1]!=variant or c[3]!=str(rows) or c[5]!='40' or not all(re.fullmatch(r'\d+',v) for v in c[2:]):raise ValueError('Malformed raw timing')
  key=(c[0],int(c[2]),int(c[4]));values=list(map(int,c[6:]))
  if key in samples or max(values)>0xffffffff:raise ValueError('Duplicate/out-of-range timing')
  samples[key]=values
 if set(samples)!=set(itertools.product(RAW_TAGS,range(3),range(3))):raise ValueError('Incomplete timing grid')
 for p,r in itertools.product(range(3),range(3)):
  total=samples['VTT',p,r]
  if any(t<=0 or i<t for t,i in zip(total,samples['VTI',p,r])):raise ValueError('Invalid completion interval')
  for tag in RAW_TAGS-{'VTI','VTT'}:
   values=samples[tag,p,r]
   if any(v>t for v,t in zip(values,total)):raise ValueError('Timing exceeds enclosing frame: '+tag)
   if compute and tag in {'VTS','VTW','VTO'} and any(values):raise ValueError('LCD work in no-LCD cohort')
   if mode==2 and tag in {'VTB','VTJ'} and any(values):raise ValueError('Worker work in serial cohort')
 item['samples']=samples
 return item

def native_hashes(path):
 raw=path.read_bytes();lines=raw.decode('utf-8','strict').splitlines();result={}
 if lines.count('PASS,all-vcr-oil-checks')!=1:raise ValueError('Native completion missing')
 for line in lines:
  if line.startswith(('FAIL','ERROR')) or 'runtime error:' in line:raise ValueError('Native oracle failed')
  if not line.startswith('VCR_NATIVE_HASH,'):continue
  d=fields(line);key=(d.get('variant'),number(d,'preset',0,2),number(d,'frame'))
  if key in result or not re.fullmatch('[0-9a-fA-F]{8}',d.get('fnv32','')):raise ValueError('Duplicate/bad native hash')
  result[key]=d['fnv32'].lower()
 if set(itertools.product(VARIANTS,range(3),(17,56,99,142)))!=result.keys():raise ValueError('Missing/unexpected native controls')
 for p,f in itertools.product(range(3),(17,56,99,142)):
  if result['reference',p,f]!=result['exact',p,f]:raise ValueError('Exact/reference mismatch')
 return result,hashlib.sha256(raw).hexdigest()

def lcd_summary(lines):
 from capture import composite_blocks
 cohorts=composite_blocks(lines,{'LCD'},{'LCR'},{'LCD','LCD_SKIP'})
 if not cohorts:return []
 if len(cohorts)!=1:raise ValueError('Expected one display-only sweep')
 strategies=('push-sync','push-dma','wire-dma');heights=(1,2,4,8,12,16,24,32,48,60,80,120,240)
 raw={};skips=set();summaries=set()
 for line in cohorts[0][1][1:-1]:
  c=line.split(',');tag=c[0]
  if tag=='LCD_SKIP':
   key=(c[1],int(c[2]));d=fields('SKIP,'+','.join(c[3:]))
   if key in skips or int(d['bytes'])!=640*key[1]:raise ValueError('Invalid display skip')
   skips.add(key)
  elif tag=='LCR':
   if len(c)!=18 or c[5]!='12':raise ValueError('Truncated display timing')
   key=(c[1],int(c[2]),int(c[4]));values=list(map(int,c[6:]))
   if key in raw or int(c[3])!=640*key[1] or min(values)<=0:raise ValueError('Invalid display timing')
   raw[key]=values
  elif tag=='LCD':
   if len(c)!=11 or c[4]!='12' or c[-1]!='153600':raise ValueError('Invalid display summary')
   key=(c[1],int(c[2]),int(c[3]))
   if key in summaries:raise ValueError('Duplicate display summary')
   summaries.add(key)
  else:raise ValueError('Unexpected display record')
 expected=set(itertools.product(strategies,heights))
 if not skips<=expected:raise ValueError('Unexpected display skip')
 keys={(s,h,r) for s,h in expected-skips for r in range(3)}
 if set(raw)!=keys or summaries!=keys or not keys:raise ValueError('Incomplete display sweep')
 result=[]
 for strategy,rows in sorted(expected-skips):
  values=sum((raw[strategy,rows,r] for r in range(3)),[]);mean=statistics.mean(values)
  result.append(dict(strategy=strategy,rows=rows,samples=36,mean_us=mean,median_us=statistics.median(values),p95_us=sorted(values)[math.ceil(.95*len(values))-1],prefilled_software_fps=1e6/mean))
 return result

def validate_selection_order(commands,cohorts):
 selected={};index=0
 for command in commands:
  c=command.split();name=c[0].upper()
  if name in {'MODE','ROWS','FLOWMODEL'} and len(c)==2:
   selected[{'MODE':'mode','ROWS':'rows','FLOWMODEL':'variant'}[name]]=c[1].lower()
  if name in COMMANDS:
   item=validate_vcr_records(command,cohorts[index][1]);index+=1
   if any(item['context'].get(k)!=v for k,v in selected.items()):raise ValueError('Measured context differs from requested selection')

def verify_snapshots(commands,lines,oracle,native_images):
 from capture import composite_blocks,validate_snapshot_records
 requested=[c for c in commands if c.split()[0].upper()=='SNAP']
 snapshots=composite_blocks(lines,{'SNAP'},{'LCDROW'},{'SNAP_RESULT'})
 contexts=[x for x in lines if x.startswith('VCR_SNAPSHOT_CONTEXT,')]
 if not requested and not snapshots and not contexts:return []
 if native_images is None:raise ValueError('GRAM comparison requires --native-images from the evaluator package')
 if len(requested)!=len(snapshots) or len(requested)!=len(contexts):raise ValueError('Incomplete GRAM snapshot context')
 result=[]
 for command,(_,block),context in zip(requested,snapshots,contexts):
  c=fields(context);metadata,pixels=validate_snapshot_records(command,[context,*block])
  if metadata['frame']!='17':raise ValueError('Packaged pixel oracle supports tick 17')
  variant=c['variant'];preset=int(c['preset']);model='reference' if variant=='exact' else variant
  native=native_images/f'oil-{model}-p{preset}-f000.rgb565le';expected=native.read_bytes()
  if len(expected)!=153600 or pixels!=expected:raise ValueError('LCD GRAM differs from complete native RGB565 image: '+command)
  actual=fields(next(x for x in block if x.startswith('SNAP_RESULT,')))['fnv32']
  if actual!=oracle[variant,preset,17]:raise ValueError('GRAM/native control hash differs')
  result.append(dict(variant=variant,preset=preset,mode=int(c['mode']),rows=int(c['rows']),frame=17,pixels=76800,differing_pixels=0,rgb565_sha256=hashlib.sha256(pixels).hexdigest(),native_file=native.name,source='lcd-gram'))
 return result

def summarize(capture,output,firmware,native_log,native_images=None):
 from oil_report import load_capture_evidence
 receipt,lines=load_capture_evidence(capture,firmware)
 if receipt.get('capture_kind')!='vcr-001':raise ValueError('Identity-checked VCR capture required')
 oracle,oracle_sha=native_hashes(native_log);cohorts=blocks(lines)
 expected=[c for c in receipt['commands'] if c.split()[0].upper() in COMMANDS]
 if not cohorts or [n for n,_ in cohorts]!=[c.split()[0].upper() for c in expected]:raise ValueError('Command/block order differs')
 validate_selection_order(receipt['commands'],cohorts)
 gram=verify_snapshots(receipt['commands'],lines,oracle,native_images)
 display=lcd_summary(lines)
 if sum(c.split()[0].upper()=='LCD' for c in receipt['commands'])!=bool(display):raise ValueError('Display sweep differs from requested commands')
 summary=[];contexts=[]
 for command,(_,block) in zip(expected,cohorts):
  item=validate_vcr_records(command,block);ctx=item['context']
  for (preset,_),(frame,value) in item['hashes'].items():
   if oracle[ctx['variant'],preset,frame]!=value:raise ValueError('Target/native frame mismatch')
  contexts.append(dict(command=item['command'],context=ctx,heap=item['heap']))
  if not item['samples']:continue
  for tag,preset in itertools.product(sorted(RAW_TAGS),range(3)):
   values=sum((item['samples'][tag,preset,r] for r in range(3)),[]);ordered=sorted(values);mean=statistics.mean(values)
   summary.append(dict(command=item['command'],variant=ctx['variant'],mode=int(ctx['mode']),rows=int(ctx['rows']),preset=preset,scope=tag,samples=len(values),mean_us=mean,median_us=statistics.median(values),p95_us=ordered[math.ceil(.95*len(values))-1],max_us=max(values),software_fps=1e6/mean if tag=='VTI' and mean else None))
 output.mkdir(parents=True,exist_ok=False)
 (output/'gram-comparisons.json').write_text(json.dumps(gram,indent=2)+'\n')
 (output/'lcd-summary.json').write_text(json.dumps(display,indent=2)+'\n')
 (output/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
 with (output/'summary.csv').open('w',newline='') as stream:
  writer=csv.DictWriter(stream,fieldnames=list(summary[0]) if summary else ['command']);writer.writeheader();writer.writerows(summary)
 note='Overlapping scopes are not additive. VTO measures ownership, not wire time. VCRCOMPUTE VTT excludes display/hash sinks; VTI includes yield and sink overhead.'
 (output/'evidence.json').write_text(json.dumps(dict(classification='physical software timing; optical scanout unmeasured',receipt=receipt,contexts=contexts,native_sha256=oracle_sha,scopes=SCOPE,display_sweep=display,gram_comparisons=gram,note=note),indent=2)+'\n')
 report=['# Visual Compute Renaissance physical comparison','','Firmware/source, transcript, complete timing grids and native hashes validate.','',
  '| Variant | Preset | Cores | Workload | Mean interval ms | Software FPS | p95 ms |','| --- | ---: | ---: | --- | ---: | ---: | ---: |']
 for r in summary:
  if r['scope']=='VTI':report.append('| {variant} | {preset} | {cores} | {command} | {ms:.3f} | {software_fps:.3f} | {p95:.3f} |'.format(**r,cores=2 if r['mode']==3 else 1,ms=r['mean_us']/1000,p95=r['p95_us']/1000))
 if gram:report+=['',f'LCD GRAM: {len(gram)} complete 76,800-pixel frames match native RGB565 bytes exactly. See gram-comparisons.json.']
 if display:
  report+=['','## Prefilled display-only path','','These full-screen timings include driver/transfer work without scene generation. They measure this prefilled submission strategy; they do not measure panel scanout.','',
   '| Strategy | Strip rows | Mean transfer ms | Prefilled payloads/s |','| --- | ---: | ---: | ---: |']
  for d in display:
   if d['rows'] in (4,8,16):report.append('| {strategy} | {rows} | {ms:.3f} | {prefilled_software_fps:.3f} |'.format(**d,ms=d['mean_us']/1000))
 report+=['',note,'','A 153,600-byte payload at 40 MHz has a calculated 30.72 ms wire floor (32.552 payloads/s before commands/gaps). This is not measured panel refresh. Use matched VCRCOMPUTE VTT for LCD-free compute, and LCD for measured display-only timing.','']
 (output/'report.md').write_text('\n'.join(report),encoding='utf-8');return summary

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('capture',type=Path);p.add_argument('output',type=Path)
 p.add_argument('--firmware',type=Path,required=True);p.add_argument('--native-log',type=Path,required=True)
 p.add_argument('--native-images',type=Path)
 a=p.parse_args();summarize(a.capture,a.output,a.firmware,a.native_log,a.native_images);print(a.output/'report.md')
if __name__=='__main__':main()
