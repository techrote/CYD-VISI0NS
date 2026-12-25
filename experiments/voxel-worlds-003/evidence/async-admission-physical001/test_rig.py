"""Synthetic protocol/controller tests only. No serial object is instantiated."""
from copy import deepcopy
import io
import json
from pathlib import Path
import tempfile
import types
import unittest
from unittest.mock import patch
import admission_rig as rig
import capture
import analyze

PACKAGE=rig.load_package(rig.HERE.parent/'async-admission-integration-001/candidate-image-001/ota-app-only')
OLD=rig.HERE.parent/'amber003-physical-001'
old=json.loads((OLD/'postinstall-preflight-001/results.json').read_text())
TEMPLATE=old.get('final_status',old.get('initial_status'))
commands=[json.loads(x) for x in (rig.ROOT/'experiments/voxel-worlds-003/prototype-async-admission-001/evidence/host-007/commands.jsonl').read_text().splitlines()]
raw=next(r['stdout'] for r in commands if 'BEGIN_SYNTHETIC_ADAPTER_UART' in r['stdout'])
events=[json.loads(s) for s in raw.split('BEGIN_SYNTHETIC_ADAPTER_UART\n')[1].split('END_SYNTHETIC_ADAPTER_UART')[0].splitlines()]

def board():
    b=deepcopy(TEMPLATE);s=b['status'];s.update(source=PACKAGE['source_commit'][:12],build_identity=rig.marker(PACKAGE),
        source_dirty=False,scene='amber003-worker',preset=0,palette=1,seed=0x414d4252,model='default',
        x=.12346,y=.87654,step=17,paused=False,hud=True,cap_fps=0,telemetry_drops=0,input_drops=0)
    b['ota_status'].update(source_commit=PACKAGE['source_commit'],source_tree_sha256=PACKAGE['source_tree_sha256'])
    b['resource_status']['scene']=s['scene']
    return b

def response(bundle,rid,mode='pass'):
    before=bundle['status'];rows=deepcopy([e for e in events if e['type'].startswith('async_probe_')])
    beg=rows[0];beg.update(source=PACKAGE['source_commit'][:12],build_identity=rig.marker(PACKAGE),scene=before['scene'],
        prior_step=before['step'],engine_static_bytes=4,driver_static_bytes=64,control_request_bytes=2272,control_alignment=8,
        producer_stack_request_bytes=8192,tcb_api_bytes=344)
    for row in rows:
        if row['type']=='async_probe_resource':
            row.update(free_internal8=90000,largest_internal8=80000,minimum_internal8=80000,owner_stack_hwm_bytes=4000)
    end=rows[-1];end.update(scene=before['scene'],preset=before['preset'],palette=before['palette'],seed=before['seed'],
        x=.123456,y=.876543,horizon_override_row=before['horizon_override_row'],saved_model_enum=0,
        saved_paused=True,saved_hud=False,prior_step=before['step'],restored_step=0,producer_stack_hwm_bytes=4096,
        telemetry_drops_before=0,telemetry_drops_end=0,rx_pending_bytes=0)
    post=deepcopy(bundle);post['status']['step']=0
    if mode=='back':
        rows=[r for r in rows if r.get('phase') not in ('back-allocated','engine-started','job-promoted')]
        end=rows[-1]
        end.update({'pass':False,'outcome':'back-allocation','back_allocated':False,'started':False,'submitted':False,'job_info_valid':False,
                    'accepted_jobs':0,'completed_jobs':0,'completed_contexts':0,'promoted_jobs':0,'front_sequence':0,'prepared_frame':0,'producer_stack_hwm_bytes':0})
    if mode=='quarantine':
        rows=[r for r in rows if r.get('phase') not in ('engine-stopped','back-freed','idle-grace','restored')]
        end=rows[-1];end.update({'pass':False,'outcome':'engine-stop-quarantine','stopped':False,'restored':False,'arena_quarantined':True})
        post['status'].update(ready=False,failure='SYNTHETIC quarantine',scene='none');post['resource_status']['scene']='none'
    rows.extend(deepcopy(list(post.values())))
    for r in rows:r['request_id']=rid
    return rows,post

class FakeLink:
    instances=[];mode='pass';start_paused=False
    def __init__(self,port,path):
        self.port_name=port;self.records=[];self.buffer=bytearray();self.current=board();self.clock=0;self.calls=[];self.closed=False
        self.raw=path.open('x',encoding='ascii');self.instances.append(self);self.probe_count=0
        if self.start_paused:self.current['status'].update(step=0,paused=True,hud=False,cap_fps=30)
    def log(self,direction,wire):
        self.clock+=1000000;self.raw.write(json.dumps(dict(t_ns=self.clock,direction=direction,hex=wire.hex()))+'\n');self.raw.flush()
    def send(self,rid,command):
        self.pending=(rid,command);self.calls.append(command);self.log('tx',f'@{rid} {command}\n'.encode())
    def wait(self,done,timeout,label):
        rid,command=self.pending
        if command=='asyncprobe 1':
            self.probe_count+=1
            rows,post=response(self.current,rid,self.mode)
            if self.mode=='timeout':
                row=rows[0];self.records.append(row);self.log('rx',(json.dumps(row)+'\n').encode());raise TimeoutError('SYNTHETIC uncertain')
            self.current=post
        else:
            if command=='status' and self.probe_count:
                if self.mode=='heap-decline':self.current['status']['heap_free']-=8
                if self.mode=='largest-decline':self.current['status']['largest_block']-=8
            if command!='status':
                key,value={'pause 1':('paused',True),'hud 0':('hud',False),'cap 30':('cap_fps',30)}[command]
                self.current['status'][key]=value
            rows=deepcopy(list(self.current.values()))
            for r in rows:r['request_id']=rid
        for row in rows:self.records.append(row);self.log('rx',(json.dumps(row)+'\n').encode())
        return done(self.records)
    def close(self):self.closed=True;self.raw.close()

def controller(root,mode='pass',count=1,prior=None,start_paused=False):
    FakeLink.mode=mode;FakeLink.instances=[]
    FakeLink.start_paused=start_paused;args=types.SimpleNamespace(output=root/'capture',repeats=count)
    with patch.object(rig,'link_class',return_value=FakeLink),patch.object(capture.time,'sleep',side_effect=lambda seconds:setattr(FakeLink.instances[-1],'clock',FakeLink.instances[-1].clock+int(seconds*1e9))):
        return capture.run(args,PACKAGE,{'scope':'SYNTHETIC installation fixture'},prior)

class Tests(unittest.TestCase):
    def test_actual_controller_success_and_offline_replay(self):
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-admission-') as directory:
            root=Path(directory);d=controller(root);self.assertEqual(d['outcome'],'ADMISSION_PASS')
            a=analyze.analyze(root/'capture',PACKAGE,d['rig_installation'])
            self.assertEqual((a['probes'],len(a['resources']),len(a['jobs'])),(1,9,1))
            self.assertIn('NOT-MEASURED',a['restored_pixel_proof'])
            link=FakeLink.instances[-1];self.assertTrue(link.closed)
            self.assertEqual(link.calls,['status','pause 1','hud 0','cap 30','asyncprobe 1','status'])

    def test_negative_restore_and_quarantine_stop_without_more_uart(self):
        for mode,expected in (('back','NEGATIVE_RESTORED'),('quarantine','NEGATIVE_QUARANTINED')):
            with tempfile.TemporaryDirectory(prefix='SYNTHETIC-negative-') as directory:
                d=controller(Path(directory),mode);self.assertEqual(d['outcome'],'NEGATIVE_CLOSED')
                self.assertEqual(d['probes'][0]['classification'],expected)
                self.assertEqual(FakeLink.instances[-1].calls[-1],'asyncprobe 1');self.assertTrue(FakeLink.instances[-1].closed)

    def test_uncertain_timeout_closes_without_retry_cleanup(self):
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-timeout-') as directory:
            with self.assertRaises(TimeoutError):controller(Path(directory),'timeout')
            d=json.loads((Path(directory)/'capture/results.json').read_text())
            self.assertEqual(d['outcome'],'FAILED_UNCERTAIN');self.assertTrue(FakeLink.instances[-1].closed)
            self.assertEqual(FakeLink.instances[-1].calls.count('asyncprobe 1'),1)

    def test_phase_scalar_job_and_identity_mutations_reject(self):
        b=board();b['status'].update(paused=True,hud=False,cap_fps=30)
        for mutation in ('phase','frame','scalar','job','marker','pending','quartet'):
            rows,_=response(b,9);end=next(r for r in rows if r['type']=='async_probe_end')
            if mutation=='phase':rows[1],rows[2]=rows[2],rows[1]
            elif mutation=='frame':next(r for r in rows if r['type']=='status')['step']=1
            elif mutation=='scalar':next(r for r in rows if r['type']=='status')['palette']=7
            elif mutation=='job':end['prepared_frame']=2
            elif mutation=='marker':rows[0]['build_identity']='wrong'
            elif mutation=='pending':rows[1]['rx_pending_bytes']=1
            else:rows.pop()
            with self.assertRaises((ValueError,KeyError),msg=mutation):rig.probe(rows,PACKAGE,b['status'])

    def test_old_package_rejected_and_new_candidate_admitted_offline(self):
        self.assertEqual(PACKAGE['source_commit'],'3c8744f8eab50fea86a4654105c34ef2fd539aea')
        with self.assertRaisesRegex(ValueError,'environment'):rig.load_package(OLD/'installed-image-001/ota-app-only')
        with self.assertRaisesRegex(ValueError,'prior'):capture.prior_pass(None,PACKAGE,{},3)

    def test_bounded_repeat_progression_and_idle(self):
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-progression-') as directory:
            root=Path(directory);first=root/'first';first.mkdir();one=controller(first)
            prior=capture.prior_pass(first/'capture',PACKAGE,one['rig_installation'],3)
            second=root/'second';second.mkdir();three=controller(second,count=3,prior=prior,start_paused=True)
            self.assertEqual((three['outcome'],len(three['probes'])),('ADMISSION_PASS',3))
            self.assertEqual(FakeLink.instances[-1].calls.count('asyncprobe 1'),3)
            self.assertIsNotNone(capture.prior_pass(second/'capture',PACKAGE,three['rig_installation'],10))

    def test_raw_tx_before_closure_and_no_bench_commands(self):
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-raw-order-') as directory:
            root=Path(directory);controller(root)
            lines=[json.loads(x) for x in (root/'capture/uart.jsonl').read_text().splitlines()]
            i=next(i for i,r in enumerate(lines) if r['direction']=='rx' and b'async_probe_begin' in bytes.fromhex(r['hex']))
            lines.insert(i+1,dict(t_ns=lines[i]['t_ns'],direction='tx',hex=b'@99999 status\n'.hex()))
            altered=root/'SYNTHETIC-altered.jsonl';altered.write_text(''.join(json.dumps(r)+'\n' for r in lines))
            with self.assertRaisesRegex(ValueError,'closure'):rig.read_raw(altered)

    def test_saved_summaries_bound_before_prior_use(self):
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-saved-bindings-') as directory:
            root=Path(directory);data=controller(root);wire=rig.read_raw(root/'capture/uart.jsonl')
            for key in ('initial_status','configured_status','probes'):
                altered=json.loads(json.dumps(data)) # persisted summaries do not retain live object aliasing
                if key=='probes':altered[key][0]['classification']='FORGED'
                else:altered[key]['status']['palette']+=1
                with self.assertRaisesRegex(ValueError,'saved/raw derived mismatch',msg=key):rig.audit(altered,PACKAGE,wire)
            data=json.loads(json.dumps(data));data['configured_status']['status']['x']=.77777
            rig.atomic_json(root/'capture/results.json',data)
            with self.assertRaisesRegex(ValueError,'saved/raw derived mismatch'):capture.prior_pass(root/'capture',PACKAGE,data['rig_installation'],3)

    def test_independent_heap_or_fragmentation_trend_stops(self):
        for mode,reason in (('heap-decline','heap_free_progressive_loss'),('largest-decline','largest_block_progressive_loss')):
            with tempfile.TemporaryDirectory(prefix='SYNTHETIC-resource-trend-') as directory:
                root=Path(directory);first=root/'first';first.mkdir();one=controller(first)
                prior=capture.prior_pass(first/'capture',PACKAGE,one['rig_installation'],3)
                second=root/'second';second.mkdir();three=controller(second,mode,count=3,prior=prior,start_paused=True)
                self.assertEqual((three['outcome'],three['resource_stop_reasons']),('STOPPED_RESOURCE_TREND',[reason]))
                self.assertEqual(FakeLink.instances[-1].calls.count('asyncprobe 1'),3)
                self.assertEqual(FakeLink.instances[-1].calls[-1],'status')
                with self.assertRaisesRegex(ValueError,'prior PASS'):capture.prior_pass(second/'capture',PACKAGE,three['rig_installation'],10)

if __name__=='__main__':
    print('SYNTHETIC OFFLINE ONLY; fake future board/status/heap/self-test and Link; actual package bytes validated, no serial objects.',flush=True)
    unittest.main(verbosity=2)
