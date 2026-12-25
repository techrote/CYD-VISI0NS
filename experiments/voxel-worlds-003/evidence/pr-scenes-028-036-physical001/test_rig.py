"""SYNTHETIC guard/controller fixtures only; temp files; no serial objects."""
from copy import deepcopy
from pathlib import Path
import json,tempfile,types,unittest
from unittest.mock import patch
import pr_rig as rig
import capture,analyze

PACKAGE=rig.load_package(rig.HERE/'candidate-image-001/ota-app-only')
OLDER=json.loads((rig.OLD/'fixed-abba-001/results.json').read_text())
TEMPLATE=OLDER['cohorts'][0]
INSTALL=dict(scope='SYNTHETIC fixture; CLI requires actual successful retained receipt')

def board():
 b=deepcopy(TEMPLATE['configured_status']);s=b['status']
 s.update(source=PACKAGE['source_commit'][:12],source_dirty=False,build_identity=rig.marker(PACKAGE),telemetry_drops=0,input_drops=0,dropped_steps=0,clamped_simulation_us=0)
 b['ota_status'].update(source_commit=PACKAGE['source_commit'],source_tree_sha256=PACKAGE['source_tree_sha256'])
 return b

def changed(bundle,command):
 b=deepcopy(bundle);b['status'].update(analyze.command_changes(command))
 if command.startswith('scene '):b['status']['arena_used']=next(c['arena_bytes'] for c in rig.CATALOG['presets'] if c['scene']==b['status']['scene'])
 b['resource_status']['scene']=b['status']['scene'];return b

def cohort(case,bundle,rid,profile):
 c=deepcopy(TEMPLATE);case=dict(case,telemetry_drops_baseline=bundle['status']['telemetry_drops'])
 c.update(case=case,configured_status=deepcopy(bundle))
 begin,end=c['begin'],c['end']
 begin.update(source=PACKAGE['source_commit'][:12],scene=case['scene'],preset=case['preset'],palette=case['palette'],seed=case['seed'],model='default',x=.5,y=.5,horizon_override_row=-1,cap_fps=case['cap_fps'],prepare_before_wait=True,batch_updates=False,bench_steps=1,steps_per_present=1,simulation='one-fixed-step-per-present')
 end.update(batch_updates=False,bench_steps=1,steps_per_present=1,app_step_end=126,external_commands=0,telemetry_drops=0)
 for i,s in enumerate(c['samples']):s.update(i=i,steps=1,prepare_us=200)
 if profile=='trace':
  begin.update(type='trace_begin',simulation='interactive-accumulator',app_step_begin=0,accumulator_us_begin=0,dropped_steps_begin=bundle['status']['dropped_steps'],clamped_simulation_us_begin=bundle['status']['clamped_simulation_us']);begin.pop('steps_per_present')
  for i,s in enumerate(c['samples']):s['steps']=i%4
  end.update(type='trace_end',simulation='interactive-accumulator',app_step_collect_begin=60,app_step_end=204,dropped_steps_collect_begin=begin['dropped_steps_begin']+1,dropped_steps_end=begin['dropped_steps_begin']+3,clamped_simulation_us_collect_begin=begin['clamped_simulation_us_begin']+50,clamped_simulation_us_end=begin['clamped_simulation_us_begin']+100,accumulator_us_collect_begin=20,accumulator_us_end=30);end.pop('steps_per_present')
 c['final_App_steps']=end['app_step_end'];post=deepcopy(bundle);post['status']['step']=end['app_step_end']
 if profile=='trace':post['status'].update(dropped_steps=end['dropped_steps_end'],clamped_simulation_us=end['clamped_simulation_us_end'])
 c['post_status']=post
 for row in [begin,*c['samples'],end,*post.values()]:row['request_id']=rid
 return c

def fixture(profile,repeats=1):
 plan=rig.plan(profile,repeats);data=dict(outcome='CAPTURED_PENDING_NATIVE' if profile=='trace' else 'MEASURED',profile=profile,repeats=repeats,rig_package=PACKAGE,rig_installation=INSTALL,source_tree_sha256=PACKAGE['source_tree_sha256'],firmware_sha256=PACKAGE['image_sha256'],catalog_sha256=rig.digest(rig.HERE/'catalog.json'),rig_plan=plan,transactions=[],cohorts=[],finished_utc='SYNTHETIC')
 raw=dict(cohorts={},statuses={},transactions=[]);index={};current=board();rid=1;ci=0
 for command in analyze.planned_commands(profile,repeats):
  if command in ('bench 96','trace 96'):
   c=cohort(plan[ci],current,rid,profile);ci+=1;current=deepcopy(c['post_status']);data['cohorts'].append(c)
   data['transactions'].append(dict(request_id=rid,command=command,kind='timed'));raw['cohorts'][rid]={k:deepcopy(c[k]) for k in ('begin','samples','end')}
   index[rig.oracle_key(c['begin']['scene'],c['begin']['preset'],c['begin']['palette'],c['begin']['seed'],c['final_App_steps'])]={k:c['end'][k] for k in ('frame_hash','state_hash')}
  else:
   current=changed(current,command)
   for row in current.values():row['request_id']=rid
   data['transactions'].append(dict(request_id=rid,command=command,kind='status',bundle=deepcopy(current)))
  raw['transactions'].append(dict(request_id=rid,command=command));raw['statuses'][rid]=deepcopy(current)
  if rid==1:data['initial_status']=deepcopy(current)
  rid+=1
 data['final_status']=deepcopy(current);return data,raw,index

def wire(raw):
 rows=[];tick=0
 for tx in raw['transactions']:
  tick+=1;rows.append(dict(t_ns=tick,direction='tx',hex=f"@{tx['request_id']} {tx['command']}\n".encode().hex()));rid=tx['request_id']
  events=([raw['cohorts'][rid]['begin'],*raw['cohorts'][rid]['samples'],raw['cohorts'][rid]['end']] if rid in raw['cohorts'] else [])+list(raw['statuses'][rid].values())
  for event in events:tick+=1;rows.append(dict(t_ns=tick,direction='rx',hex=(json.dumps(event)+'\n').encode().hex()))
 return rows

class FakeLink:
 instances=[];mode='pass'
 def __init__(self,port,path):
  assert port=='COM28';self.current=board();self.records=[];self.buffer=bytearray();self.calls=[];self.closed=False;self.tick=0;self.raw=path.open('x',encoding='ascii');self.instances.append(self)
 def log(self,direction,wire):self.tick+=1;self.raw.write(json.dumps(dict(t_ns=self.tick,direction=direction,hex=wire.hex()))+'\n');self.raw.flush()
 def send(self,rid,command):self.calls.append(command);self.pending=(rid,command);self.log('tx',f'@{rid} {command}\n'.encode())
 def receive(self,events):
  for event in events:self.records.append(event);self.log('rx',(json.dumps(event)+'\n').encode())
 def status_bundle(self,rid,command='status'):
  self.send(rid,command);self.current=changed(self.current,command)
  if self.mode=='input-config' and command=='prepare 1':self.current['status']['input_drops']+=1
  for row in self.current.values():row['request_id']=rid
  self.receive(deepcopy(list(self.current.values())));return deepcopy(self.current)
 def wait(self,done,timeout,label):
  rid,command=self.pending;profile='trace' if command=='trace 96' else 'smoke';base=next(c for c in rig.plan('fixed') if c['scene']==self.current['status']['scene'] and c['preset']==self.current['status']['preset']);base['cap_fps']=30 if profile=='trace' else 0
  c=cohort(base,self.current,rid,profile)
  if self.mode=='timeout':self.receive([c['begin']]);raise TimeoutError('SYNTHETIC uncertain window')
  self.current=c['post_status'];self.receive([c['begin'],*c['samples'],c['end'],*deepcopy(list(self.current.values()))]);return done(self.records)
 def close(self):self.closed=True;self.raw.close()

class Tests(unittest.TestCase):
 def test_all72_fixed_trace_and_repeat_structure(self):
  self.assertEqual([len(rig.plan(p)) for p in ('smoke','fixed','trace')],[1,72,72])
  for profile in ('smoke','fixed','trace'):
   d,raw,index=fixture(profile);result=analyze.audit(d,PACKAGE,raw,index)
   self.assertEqual(result['samples'],96*len(rig.plan(profile)))
   self.assertEqual({c['final_App_steps'] for c in d['cohorts']},{204} if profile=='trace' else {126})
  d,raw,index=fixture('fixed',2);self.assertEqual(len(analyze.audit(d,PACKAGE,raw,index)['groups']),144)
 def test_real_controller_smoke_and_uncertainty_no_more_uart(self):
  for mode in ('pass','timeout'):
   with tempfile.TemporaryDirectory(prefix='SYNTHETIC-PR-smoke-') as folder:
    FakeLink.instances=[];FakeLink.mode=mode;a=types.SimpleNamespace(command='capture',profile='smoke',repeats=1,output=Path(folder)/'capture')
    with patch.object(rig,'link_class',return_value=FakeLink):
     if mode=='timeout':
      with self.assertRaises(TimeoutError):capture.run(a,PACKAGE,INSTALL,None,None)
     else:capture.run(a,PACKAGE,INSTALL,None,None)
    link=FakeLink.instances[-1];self.assertTrue(link.closed);self.assertEqual(link.calls[-1],'bench 96')
    d=json.loads((a.output/'results.json').read_text());self.assertEqual(d['outcome'],'FAILED_CAPTURE' if mode=='timeout' else 'MEASURED')
    if mode=='pass':analyze.structure(d,PACKAGE,rig.raw_uart(a.output/'uart.jsonl','smoke'))
 def test_packet_identity_counter_preset_and_native_mutations(self):
  for name in ('preset','bool-i','steps','endpoint','native','valid','tree','pixels','input'):
   d,raw,index=fixture('smoke');c=d['cohorts'][0]
   if name=='preset':c['begin']['preset']=1
   elif name=='bool-i':c['samples'][0]['i']=False
   elif name=='steps':c['samples'][0]['steps']=4
   elif name=='endpoint':c['end']['app_step_end']=125
   elif name=='native':c['end']['frame_hash']='0'*16
   elif name=='valid':c['post_status']['ota_status']['image_state']=1
   elif name=='tree':c['post_status']['ota_status']['source_tree_sha256']='0'*64
   elif name=='pixels':c['samples'][0]['transmitted_pixels']=19200
   else:c['post_status']['status']['input_drops']+=1
   rid=c['begin']['request_id'];raw['cohorts'][rid]={k:deepcopy(c[k]) for k in ('begin','samples','end')};raw['statuses'][rid]=deepcopy(c['post_status']);d['final_status']=deepcopy(c['post_status'])
   with self.assertRaises(ValueError,msg=name):analyze.audit(d,PACKAGE,raw,index)
 def test_raw_roundtrip_noise_tx_and_missing_quartet(self):
  d,raw,index=fixture('smoke');rows=wire(raw)
  for name in ('pass','tx','noise','truncated'):
   changed_rows=deepcopy(rows);start=next(i for i,r in enumerate(rows) if b'bench_begin' in bytes.fromhex(r['hex']))
   if name=='tx':changed_rows.insert(start+1,dict(t_ns=changed_rows[start]['t_ns'],direction='tx',hex=b'@99999 status\n'.hex()))
   elif name=='noise':changed_rows[start+1]['hex']=b'PANIC\n'.hex()
   elif name=='truncated':changed_rows.pop()
   with tempfile.TemporaryDirectory(prefix='SYNTHETIC-PR-raw-') as folder:
    p=Path(folder)/'raw.jsonl';p.write_text(''.join(json.dumps(r)+'\n' for r in changed_rows),encoding='ascii')
    if name=='pass':analyze.audit(d,PACKAGE,rig.raw_uart(p,'smoke'),index)
    else:
     with self.assertRaises(ValueError):rig.raw_uart(p,'smoke')
 def test_plan_summary_order_and_old_packages_reject(self):
  d,raw,index=fixture('fixed');d['cohorts'].reverse()
  with self.assertRaises(ValueError):analyze.audit(d,PACKAGE,raw,index)
  for where in (rig.OLD/'installed-image-001/ota-app-only',rig.HERE.parent/'async-admission-integration-001/candidate-image-001/ota-app-only'):
   with self.assertRaises(ValueError):rig.load_package(where)
  d,raw,index=fixture('trace');d['cohorts'][0]['end']['app_step_collect_begin']+=1
  with self.assertRaises(ValueError):rig.cohort(d['cohorts'][0],PACKAGE,'trace')
 def test_saved_configuration_canonical_bound(self):
  for field in ('initial_status','final_status'):
   d,raw,index=fixture('smoke');d[field]['status']['palette']=7
   with self.assertRaises(ValueError):analyze.audit(d,PACKAGE,raw,index)
  d,raw,index=fixture('smoke');d['cohorts'][0]['configured_status']['status']['preset']=2
  with self.assertRaises(ValueError):analyze.audit(d,PACKAGE,raw,index)
 def test_configuration_input_loss_stops_before_further_uart(self):
  with tempfile.TemporaryDirectory(prefix='SYNTHETIC-PR-config-loss-') as folder:
   FakeLink.instances=[];FakeLink.mode='input-config';a=types.SimpleNamespace(command='capture',profile='smoke',repeats=1,output=Path(folder)/'capture')
   with patch.object(rig,'link_class',return_value=FakeLink):
    with self.assertRaisesRegex(ValueError,'input dropped'):capture.run(a,PACKAGE,INSTALL,None,None)
   link=FakeLink.instances[-1];self.assertTrue(link.closed);self.assertEqual(link.calls,['status','prepare 1'])
 def test_short_write_is_not_retried(self):
  cls=rig.link_class();obj=object.__new__(cls);calls=[];flushed=[]
  obj.port=types.SimpleNamespace(write=lambda wire:(calls.append(wire) or len(wire)-1),flush=lambda:flushed.append(True))
  obj.log=lambda *args:None
  with self.assertRaisesRegex(ValueError,'short UART write'):obj.send(5,'status')
  self.assertEqual(len(calls),1);self.assertEqual(flushed,[])

if __name__=='__main__':
 print('SYNTHETIC temporary guard/controller fixtures only; actual package validation; NO ports or new physical measurements.',flush=True);unittest.main(verbosity=2)
