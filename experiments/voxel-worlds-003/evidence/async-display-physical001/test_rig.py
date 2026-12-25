"""SYNTHETIC temporary packages/packets/clock/Link only; no serial objects."""
from copy import deepcopy
import json
from pathlib import Path
import tempfile,types,unittest
from unittest.mock import patch
import display_rig as rig
import capture,analyze
PROTO=rig.ROOT/'experiments/voxel-worlds-003/prototype-async-display-integration-001'
commands=[json.loads(s) for s in (PROTO/'evidence/host-002/commands.jsonl').read_text().splitlines()]
stdout=next(c['stdout'] for c in commands if 'BEGIN_SYNTHETIC_DISPLAY_UART' in c.get('stdout',''))
EVENTS=[json.loads(s) for s in stdout.split('BEGIN_SYNTHETIC_DISPLAY_UART\n')[1].split('END_SYNTHETIC_DISPLAY_UART')[0].splitlines()]
TEMPLATE=json.loads((rig.HERE.parent/'async-admission-physical001/probe-001/results.json').read_text())['initial_status']
INSTALL={'scope':'SYNTHETIC installation fixture; CLI always verifies actual retained receipt'}
def package(root):
 folder=root/'SYNTHETIC-NOT-FLASHABLE';(folder/'firmware').mkdir(parents=True)
 original=rig.HERE.parent/'async-admission-integration-001/candidate-image-001/ota-app-only/manifest.json'
 m=json.loads(original.read_text());m.update(source_commit='1'*40,source_tree_sha256='2'*64,source_dirty=False)
 m['build']['environment']=rig.ENV;m['build']['resolved_build_flags']=[s for s in m['build']['resolved_build_flags'] if 'VISIONS_ASYNC_ADMISSION_EXPERIMENT' not in s]+['-DVISIONS_ASYNC_DISPLAY_EXPERIMENT=1']
 image=b'\xe9SYNTHETIC NOT FLASHABLE '+f"VISIONS_BUILD:{'1'*12}:clean:{'2'*64}".encode()
 (folder/'firmware/firmware.bin').write_bytes(image);m['files']['firmware/firmware.bin']=dict(bytes=len(image),sha256=rig.digest(folder/'firmware/firmware.bin'))
 rig.atomic_json(folder/'manifest.json',m);return rig.load_package(folder)
def board(p,paused=False,transport='window'):
 b=deepcopy(TEMPLATE);s=b['status'];s.update(source=p['source_commit'][:12],build_identity=rig.marker(p),source_dirty=False,scene='amber003-worker',preset=0,palette=1,seed=0x414d4252,x=.12346,y=.87654,step=0 if paused else 17,paused=paused,hud=False,cap_fps=30,telemetry_drops=0,input_drops=0,transport=transport)
 b['ota_status'].update(source_commit=p['source_commit'],source_tree_sha256=p['source_tree_sha256']);b['resource_status']['scene']=s['scene'];return b
def response(bundle,p,rid,count,n,mode='pass'):
 before=bundle['status'];begin=deepcopy(next(e for e in EVENTS if e['type']=='async_display_begin'))
 begin.update(source=p['source_commit'][:12],build_identity=rig.marker(p),samples=count,contexts_per_job=n,preset=before['preset'],palette=before['palette'],x=.123456 if before['x']==.12346 else before['x'],y=.876543 if before['y']==.87654 else before['y'],horizon_override_row=before['horizon_override_row'],transport=before['transport'])
 phases=deepcopy([e for e in EVENTS if e['type']=='async_display_resource'])
 for r in phases:r.update(free_internal8=90000,largest_internal8=80000,minimum_internal8=80000,owner_stack_hwm_bytes=4000)
 template=next(e for e in EVENTS if e['type']=='async_display_sample');samples=[]
 for i in range(count):
  r=deepcopy(template);r.update(i=i,queue_us=10,present_us=32000,advance_outside_present_us=1000,owner_cycle_us=33010,raster_us=500,owner_render_us=450,submit_us=50,dma_wait_us=31000,prepare_us=75,display_interval_us=0 if i==0 else 35000,prepared_valid=True,presented_sequence=i,prepared_sequence=i+1,presented_frame=i*n,prepared_frame=(i+1)*n,presented_revision=i,prepared_revision=i+1,submitted_contexts=n,heap_free=40000,largest_block=14000);samples.append(r)
 end=deepcopy(next(e for e in EVENTS if e['type']=='async_display_end'));end.update(displayed=count,recorded=count,queued=count,contexts_per_job=n,accepted_jobs=count,completed_jobs=count,completed_contexts=count*n,promoted_jobs=count,last_displayed_sequence=count-1,last_displayed_frame=(count-1)*n,last_displayed_revision=count-1,final_prepared_sequence=count,final_prepared_frame=count*n,producer_stack_hwm_bytes=4096,saved_scene=before['scene'])
 post=deepcopy(bundle);post['status']['step']=0
 if mode=='back':
  phases=[r for r in phases if r['phase'] not in ('back-allocated','engine-started','demo-complete')];samples=[]
  end.update({'pass':False,'outcome':'back-allocation','back_allocated':False,'started':False,'job_info_valid':False,'displayed':0,'recorded':0,'queued':0,'accepted_jobs':0,'completed_jobs':0,'completed_contexts':0,'promoted_jobs':0,'producer_stack_hwm_bytes':0,'last_displayed_sequence':0,'last_displayed_frame':0,'last_displayed_revision':0,'final_prepared_sequence':0,'final_prepared_frame':0,'final_unshown_verified':False})
 if mode=='quarantine':
  phases=[r for r in phases if r['phase'] not in ('engine-stopped','back-freed','idle-grace','restored')]
  end.update({'pass':False,'outcome':'engine-stop-quarantine','stopped':False,'restored':False,'arena_quarantined':True,'final_unshown_verified':False});post['status'].update(ready=False,failure='SYNTHETIC quarantine',scene='none');post['resource_status']['scene']='none'
 if mode=='advance-failure':
  samples[-1].update(prepared_valid=False,prepared_sequence=0,prepared_revision=0,prepared_frame=0)
  end.update({'pass':False,'outcome':'present-or-advance','promoted_jobs':max(0,count-1),'final_prepared_sequence':max(0,count-1),'final_prepared_frame':max(0,count-1)*n,'final_unshown_verified':False})
 rows=[begin,*phases,*samples,end,*deepcopy(list(post.values()))]
 for r in rows:r['request_id']=rid
 return rows,post
class FakeLink:
 instances=[];mode='pass';p=None;paused=False;transport='window'
 def __init__(self,port,path):
  self.records=[];self.buffer=bytearray();self.current=board(self.p,self.paused,self.transport);self.clock=0;self.calls=[];self.closed=False;self.probes=0;self.raw=path.open('x',encoding='ascii');self.instances.append(self)
 def log(self,direction,wire):self.clock+=1000000;self.raw.write(json.dumps(dict(t_ns=self.clock,direction=direction,hex=wire.hex()))+'\n');self.raw.flush()
 def send(self,rid,command):self.pending=(rid,command);self.calls.append(command);self.log('tx',f'@{rid} {command}\n'.encode())
 def wait(self,done,timeout,label):
  rid,command=self.pending
  if command.startswith('asyncdisplay '):
   self.probes+=1;_,count,n=command.split();rows,post=response(self.current,self.p,rid,int(count),int(n),self.mode)
   if self.mode=='timeout':self.records.append(rows[0]);self.log('rx',(json.dumps(rows[0])+'\n').encode());raise TimeoutError('SYNTHETIC uncertain loan')
   self.current=post
  else:
   for c,k,v in rig.configuration(self.transport):
    if c==command:self.current['status'][k]=v
   if command=='status' and self.probes:
    if self.mode=='heap-decline':self.current['status']['heap_free']-=8
    if self.mode=='largest-decline':self.current['status']['largest_block']-=8
   rows=deepcopy(list(self.current.values()))
   for r in rows:r['request_id']=rid
  for r in rows:self.records.append(r);self.log('rx',(json.dumps(r)+'\n').encode())
  return done(self.records)
 def close(self):self.closed=True;self.raw.close()
def run(root,p,stage='smoke',transport='window',prior=None,mode='pass'):
 FakeLink.instances=[];FakeLink.mode=mode;FakeLink.p=p;FakeLink.paused=stage!='smoke';FakeLink.transport=transport
 a=types.SimpleNamespace(output=root/'capture',stage=stage,transport=transport)
 with patch.object(rig,'link_class',return_value=FakeLink),patch.object(capture.time,'sleep',side_effect=lambda s:setattr(FakeLink.instances[-1],'clock',FakeLink.instances[-1].clock+int(s*1e9))):return capture.run(a,p,INSTALL,prior)
class Tests(unittest.TestCase):
 def test_actual_controller_full_chain_both_transports(self):
  for transport in ('window','stream'):
   with tempfile.TemporaryDirectory(prefix='SYNTHETIC-finite-chain-') as folder:
    root=Path(folder);p=package(root);prior=None;previous=None
    for stage,total,intervals in (('smoke',1,0),('short',16,14),('qualification',384,380)):
     here=root/stage;here.mkdir()
     if previous:prior=capture.prior_pass(previous,p,INSTALL,stage,transport)
     d=run(here,p,stage,transport,prior);a=analyze.analyze(here/'capture',p,INSTALL);self.assertEqual((d['outcome'],a['total_presents'],a['total_display_intervals']),('FINITE_PASS',total,intervals));self.assertTrue(FakeLink.instances[-1].closed)
     if stage=='smoke':self.assertIsNone(a['summaries'][0]['completion_average_fps']);self.assertIsNone(a['summaries'][0]['cadence_floor_counts'])
     else:self.assertTrue(all(s['completion_intervals']['count']==7 if stage=='short' else s['completion_intervals']['count']==95 for s in a['summaries']))
     previous=here/'capture'
 def test_known_negatives_and_uncertainty_stop_uart(self):
  for mode,kind in (('back','NEGATIVE_RESTORED'),('quarantine','NEGATIVE_QUARANTINED'),('advance-failure','NEGATIVE_RESTORED')):
   with tempfile.TemporaryDirectory(prefix='SYNTHETIC-finite-negative-') as folder:
    root=Path(folder);p=package(root);d=run(root,p,mode=mode);self.assertEqual(d['outcome'],'NEGATIVE_CLOSED');self.assertEqual(d['cohorts'][0]['classification'],kind);self.assertEqual(FakeLink.instances[-1].calls[-1],'asyncdisplay 1 1');self.assertTrue(FakeLink.instances[-1].closed)
  with tempfile.TemporaryDirectory(prefix='SYNTHETIC-finite-timeout-') as folder:
   root=Path(folder);p=package(root)
   with self.assertRaises(TimeoutError):run(root,p,mode='timeout')
   self.assertEqual(FakeLink.instances[-1].calls[-1],'asyncdisplay 1 1');self.assertTrue(FakeLink.instances[-1].closed)
   self.assertEqual(json.loads((root/'capture/results.json').read_text())['outcome'],'FAILED_UNCERTAIN')
 def test_packet_mutations_reject(self):
  with tempfile.TemporaryDirectory(prefix='SYNTHETIC-finite-mutations-') as folder:
   p=package(Path(folder));b=board(p,True);case=rig.plan('short','window')[1]
   for name in ('count','n','warmup','raster','marker','phase','samples-before-restore','presented','prepared','revision','unshown','pixel','submissions','interval0','timing','scalar','stack','quartet'):
    rows,_=response(b,p,91,8,4);beg=rows[0];end=next(r for r in rows if r['type']=='async_display_end');s=next(r for r in rows if r['type']=='async_display_sample')
    if name=='count':beg['samples']=7
    elif name=='n':beg['contexts_per_job']=1
    elif name=='warmup':beg['warmup']=30
    elif name=='raster':beg['raster']='parallel'
    elif name=='marker':beg['build_identity']='shadow'
    elif name=='phase':rows[1],rows[2]=rows[2],rows[1]
    elif name=='samples-before-restore':rows.remove(s);rows.insert(2,s)
    elif name=='presented':s['presented_frame']=4
    elif name=='prepared':s['prepared_frame']=0
    elif name=='revision':s['prepared_revision']=99
    elif name=='unshown':end['final_prepared_frame']=28
    elif name=='pixel':s['transmitted_pixels']=38400
    elif name=='submissions':s['submissions']=30
    elif name=='interval0':s['display_interval_us']=35000
    elif name=='timing':s['owner_cycle_us']=1
    elif name=='scalar':next(r for r in rows if r['type']=='status')['palette']=7
    elif name=='stack':end['producer_stack_hwm_bytes']=0
    else:rows.pop()
    with self.assertRaises((ValueError,KeyError),msg=name):rig.finite(rows,p,b['status'],case)
 def test_saved_summary_prior_and_raw_order_bound(self):
  with tempfile.TemporaryDirectory(prefix='SYNTHETIC-finite-raw-') as folder:
   root=Path(folder);p=package(root);d=run(root,p);raw=rig.read_raw(root/'capture/uart.jsonl')
   for key in ('initial_status','configured_status','cohorts'):
    altered=json.loads(json.dumps(d))
    if key=='cohorts':altered[key][0]['classification']='FORGED'
    else:altered[key]['status']['palette']=6
    with self.assertRaisesRegex(ValueError,'derived mismatch'):rig.audit(altered,p,raw)
   with self.assertRaises(ValueError):capture.prior_pass(root/'capture',p,INSTALL,'short','stream')
   lines=[json.loads(s) for s in (root/'capture/uart.jsonl').read_text().splitlines()];i=next(i for i,r in enumerate(lines) if b'async_display_begin' in bytes.fromhex(r['hex']))
   lines.insert(i+1,dict(t_ns=lines[i]['t_ns'],direction='tx',hex=b'@99999 status\n'.hex()));bad=root/'SYNTHETIC-bad.jsonl';bad.write_text(''.join(json.dumps(r)+'\n' for r in lines))
   with self.assertRaisesRegex(ValueError,'closure'):rig.read_raw(bad)
 def test_package_guards(self):
  with tempfile.TemporaryDirectory(prefix='SYNTHETIC-finite-package-') as folder:
   p=package(Path(folder));path=Path(p['path']);m=json.loads((path/'manifest.json').read_text());m['source_dirty']=True;rig.atomic_json(path/'manifest.json',m)
   with self.assertRaisesRegex(ValueError,'clean'):rig.load_package(path)
   m['source_dirty']=False;m['build']['environment']='cyd-serial-ota-async-admission';rig.atomic_json(path/'manifest.json',m)
   with self.assertRaisesRegex(ValueError,'environment'):rig.load_package(path)
  with self.assertRaises(ValueError):rig.load_package(rig.HERE.parent/'async-admission-integration-001/candidate-image-001/ota-app-only')
  with self.assertRaises(ValueError):capture.prior_pass(None,{},INSTALL,'short','window')
 def test_progressive_resource_loss_either_metric_stops(self):
  for mode,reason in (('heap-decline','heap_free_progressive_loss'),('largest-decline','largest_block_progressive_loss')):
   with tempfile.TemporaryDirectory(prefix='SYNTHETIC-finite-resource-') as folder:
    root=Path(folder);p=package(root);one=root/'one';one.mkdir();run(one,p);prior=capture.prior_pass(one/'capture',p,INSTALL,'short','window')
    short=root/'short';short.mkdir();run(short,p,'short',prior=prior);prior=capture.prior_pass(short/'capture',p,INSTALL,'qualification','window')
    q=root/'qual';q.mkdir();d=run(q,p,'qualification',prior=prior,mode=mode)
    self.assertEqual((d['outcome'],d['resource_stop_reasons']),('STOPPED_RESOURCE_TREND',[reason]));self.assertEqual(len(d['cohorts']),3);self.assertEqual(FakeLink.instances[-1].calls[-1],'status')
    self.assertEqual(analyze.analyze(q/'capture',p,INSTALL)['outcome'],'STOPPED_RESOURCE_TREND')
 def test_prior_chain_recursively_bound(self):
  with tempfile.TemporaryDirectory(prefix='SYNTHETIC-finite-chain-mutation-') as folder:
   root=Path(folder);p=package(root);one=root/'one';one.mkdir();run(one,p);prior=capture.prior_pass(one/'capture',p,INSTALL,'short','window');short=root/'short';short.mkdir();run(short,p,'short',prior=prior)
   d=json.loads((short/'capture/results.json').read_text());d['prior_pass']['sha256']='0'*64;rig.atomic_json(short/'capture/results.json',d)
   with self.assertRaisesRegex(ValueError,'recursive prior'):capture.prior_pass(short/'capture',p,INSTALL,'qualification','window')
 def test_custom_controls_restored_private_seed_stays_explicit(self):
  with tempfile.TemporaryDirectory(prefix='SYNTHETIC-finite-controls-') as folder:
   p=package(Path(folder));b=board(p,True);b['status'].update(seed=0x12345678,preset=2,palette=7,model='float',x=.13,y=.87,horizon_override_row=144)
   rows,_=response(b,p,87,8,4);case=rig.plan('short','window')[1];j=rig.finite(rows,p,b['status'],case)
   self.assertEqual(j['begin']['private_seed'],0x414d4252);self.assertEqual(j['post_status']['status']['seed'],0x12345678)
   for key in rig.old.SCALARS:
    altered=deepcopy(rows);s=next(r for r in altered if r['type']=='status');value=s[key]
    if type(value) is bool:s[key]=not value
    elif type(value) is int:s[key]=value+1
    elif type(value) is float:s[key]=value+.01
    else:s[key]='default' if key=='model' else value+'-changed'
    with self.assertRaises((ValueError,KeyError),msg=key):rig.finite(altered,p,b['status'],case)
if __name__=='__main__':
 print('SYNTHETIC temporary nonflashable packages/packets/timing/heap/Link. No serial objects or real physical results.',flush=True);unittest.main(verbosity=2)
