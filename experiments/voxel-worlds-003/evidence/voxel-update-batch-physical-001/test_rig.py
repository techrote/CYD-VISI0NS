"""Offline synthetic mutations in removed temp files; no new measurements/ports."""
import argparse
from copy import deepcopy
import errno
import json
from pathlib import Path
import tempfile
import types
import unittest
from unittest.mock import patch
import batch_rig as rig
import analyze
import capture

PACKAGE=rig.core.load_package(rig.OLD/'installed-image-001/ota-app-only')
PRIMARY=json.loads((rig.OLD/'qualification-001/results.json').read_text())
KERNELS=json.loads((rig.OLD/'kernels-001/results.json').read_text())

def fixture(profile):
    data=dict(outcome='MEASURED' if profile=='fixed' else 'CAPTURED_PENDING_NATIVE',profile=profile,
        rig_package=PACKAGE,source_tree_sha256=PACKAGE['source_tree_sha256'],firmware_sha256=PACKAGE['image_sha256'],
        rig_plan=rig.plan(profile),transactions=[],cohorts=[],invalid_attempts=[])
    raw=dict(cohorts={},statuses={},transactions=[]);index={};rid=1
    current=deepcopy(PRIMARY['initial_status'])
    current['status'].update(prepare_before_wait=True,batch_updates=False,bench_steps=1,cap_fps=0,
        hud=False,damage=False,paused=False,transport='window',strip_rows=16,parallel=True,compute=True,
        x=.5,y=.5,horizon_override_row=-1,model='default',telemetry_drops=0,input_drops=0,dropped_steps=0,clamped_simulation_us=0)
    def status(command):
        nonlocal rid
        current['status'].update(analyze.command_changes(command))
        current['resource_status']['scene']=current['status']['scene']
        bundle=deepcopy(current)
        for row in bundle.values():row['request_id']=rid
        data['transactions'].append(dict(request_id=rid,command=command,kind='status',bundle=bundle))
        raw['statuses'][rid]=deepcopy(bundle);raw['transactions'].append(dict(request_id=rid,command=command))
        rid+=1;return bundle
    data['initial_status']=status('status')
    for planned in rig.plan(profile):
        case=dict(planned);source=KERNELS if case['scene'].endswith('interleaved') else PRIMARY
        c=deepcopy(next(c for c in source['cohorts'] if c['case']['scene']==case['scene'] and
            c['case']['preset']==0 and c['case']['transport']=='window' and c['case']['compute']==1))
        current['status']['seed']=c['begin']['seed']
        for cmd in ('benchsteps '+str(case['bench_steps']),'batch '+str(int(case['batch_updates'])),
            'scene '+case['scene'],'palette '+str(case['palette']),'cap '+str(case['cap_fps'])):
            bundle=status(cmd)
        case.update(seed=c['begin']['seed'],telemetry_drops_baseline=0)
        c.update(case=case,configured_status=bundle)
        for row in (c['begin'],*c['samples'],c['end']):row['request_id']=rid
        c['begin'].update(prepare_before_wait=True,batch_updates=case['batch_updates'],bench_steps=case['bench_steps'],cap_fps=case['cap_fps'])
        c['end'].update(batch_updates=case['batch_updates'],bench_steps=case['bench_steps'])
        if profile=='fixed':
            c['begin'].update(simulation='one-fixed-step-per-present' if case['bench_steps']==1 else 'fixed-steps-per-present',steps_per_present=case['bench_steps'])
            for sample in c['samples']:sample['steps']=case['bench_steps']
            steps=126*case['bench_steps'];c['end'].update(app_step_end=steps,steps_per_present=case['bench_steps'])
        else:
            c['begin']['type']='trace_begin';c['end']['type']='trace_end'
            c['end'].update(simulation='interactive-accumulator');c['end'].pop('steps_per_present',None)
            start=current['status'];warmup=90 if case['batch_updates'] else 60
            c['begin'].pop('steps_per_present',None)
            c['begin'].update(simulation='interactive-accumulator',app_step_begin=0,accumulator_us_begin=0,
                dropped_steps_begin=start['dropped_steps'],clamped_simulation_us_begin=start['clamped_simulation_us'])
            for i,sample in enumerate(c['samples']):sample['steps']=i%4+int(case['batch_updates'])
            steps=warmup+sum(s['steps'] for s in c['samples'])
            c['end'].update(app_step_collect_begin=warmup,app_step_end=steps,
                dropped_steps_collect_begin=start['dropped_steps']+1,dropped_steps_end=start['dropped_steps']+3,
                clamped_simulation_us_collect_begin=start['clamped_simulation_us']+50,clamped_simulation_us_end=start['clamped_simulation_us']+100,
                accumulator_us_collect_begin=20,accumulator_us_end=30)
            current['status'].update(dropped_steps=c['end']['dropped_steps_end'],clamped_simulation_us=c['end']['clamped_simulation_us_end'])
        for s in c['samples']:s['prepare_us']=200
        current['status']['step']=steps
        current['status']['worker_stack_hwm_bytes']=3000
        c['post_status']=deepcopy(current)
        for row in c['post_status'].values():row['request_id']=rid
        raw['statuses'][rid]=deepcopy(c['post_status'])
        c['final_App_steps']=steps
        data['cohorts'].append(c);raw['cohorts'][rid]={k:deepcopy(c[k]) for k in ('begin','samples','end')}
        command='bench 96' if profile=='fixed' else 'trace 96'
        data['transactions'].append(dict(request_id=rid,command=command,kind='timed'));raw['transactions'].append(dict(request_id=rid,command=command));rid+=1
        key=rig.oracle_key(case['scene'],0,case['palette'],case['seed'],steps)
        index[key]={k:c['end'][k] for k in ('frame_hash','state_hash')}
    data['final_status']=status('status')
    return data,raw,index

def wire_rows(raw):
    rows=[];clock=0
    for tx in raw['transactions']:
        clock+=1;rows.append(dict(t_ns=clock,direction='tx',hex=f"@{tx['request_id']} {tx['command']}\n".encode().hex()))
        rid=tx['request_id']
        events=([raw['cohorts'][rid]['begin'],*raw['cohorts'][rid]['samples'],raw['cohorts'][rid]['end']] if rid in raw['cohorts'] else [])+list(raw['statuses'][rid].values())
        for event in events:
            clock+=1;rows.append(dict(t_ns=clock,direction='rx',hex=(json.dumps(event)+'\n').encode().hex()))
    return rows

def parse(rows,profile):
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'uart.jsonl';path.write_text(''.join(json.dumps(r)+'\n' for r in rows),encoding='ascii')
        return rig.raw_uart(path,profile)

class RigTests(unittest.TestCase):
    def test_plan_counts_and_abba(self):
        for profile,count in (('fixed',48),('trace',24)):
            cases=rig.plan(profile);self.assertEqual(len(cases),count)
            for i in range(0,count,4):self.assertEqual([c['batch_updates'] for c in cases[i:i+4]],[False,True,True,False])
    def test_fixed_full_matrix_and_native_final_steps(self):
        data,raw,index=fixture('fixed');result=analyze.audit(data,PACKAGE,raw,index)
        self.assertEqual((result['cohorts'],result['samples'],len(result['groups']),len(result['comparisons'])),(48,4608,24,12))
        self.assertEqual({c['final_App_steps'] for c in data['cohorts']},{126,252,378,504})
    def test_interactive_actual_steps_and_accounting(self):
        data,raw,index=fixture('trace');result=analyze.audit(data,PACKAGE,raw,index)
        self.assertEqual((result['cohorts'],result['samples'],len(result['trace_counters'])),(24,2304,24))
        self.assertEqual({c['final_App_steps'] for c in data['cohorts']},{204,330})
        self.assertTrue(all(c['measured_dropped_steps']==2 for c in result['trace_counters']))
        self.assertTrue(all(c['supplied_steps_off']!=c['supplied_steps_on'] for c in result['comparisons']))
    def test_steps_modes_and_hash_mismatches_reject(self):
        changes=(lambda c:c['samples'][0].update(steps=4),lambda c:c['begin'].update(batch_updates=True),
                 lambda c:c['end'].update(app_step_end=125),lambda c:c['end'].update(frame_hash='0'*16))
        for mutate in changes:
            data,raw,index=fixture('fixed');c=data['cohorts'][0];mutate(c)
            raw['cohorts'][c['begin']['request_id']]={k:deepcopy(c[k]) for k in ('begin','samples','end')}
            with self.assertRaises(ValueError):analyze.audit(data,PACKAGE,raw,index)
        data,raw,index=fixture('trace');c=data['cohorts'][0];c['end']['app_step_collect_begin']+=1
        with self.assertRaisesRegex(ValueError,'step accounting'):rig.cohort(c,PACKAGE,'trace')
    def test_identity_valid_slot_and_native_binding(self):
        data,raw,index=fixture('fixed')
        for mutate in (lambda b:b['ota_status'].update(image_state=1),
                       lambda b:b['ota_status'].update(source_tree_sha256='0'*64),
                       lambda b:b['status'].update(batch_updates=1),lambda b:b['status'].pop('bench_steps')):
            bundle=deepcopy(data['initial_status']);mutate(bundle)
            with self.assertRaises(ValueError):rig.identity(bundle,PACKAGE)
        manifest,index,record=rig.native_manifest(rig.OLD/'host-oracles-001/manifest.json',PACKAGE)
        self.assertEqual(len(index),21)
        with self.assertRaises(ValueError):rig.native_manifest(rig.OLD/'host-oracles-001/manifest.json',dict(PACKAGE,image_sha256='0'*64))
    def test_raw_roundtrip_temporal_order_and_missing_case(self):
        data,raw,index=fixture('fixed');parsed=parse(wire_rows(raw),'fixed');analyze.audit(data,PACKAGE,parsed,index)
        reversed_raw=dict(parsed,cohorts=dict(reversed(list(parsed['cohorts'].items()))))
        with self.assertRaisesRegex(ValueError,'temporal ABBA'):analyze.audit(data,PACKAGE,reversed_raw,index)
        data['cohorts'].pop()
        with self.assertRaises(ValueError):analyze.audit(data,PACKAGE,parsed,index)
    def test_raw_timed_tx_noise_and_partial_reject(self):
        data,raw,index=fixture('trace');rows=wire_rows(raw)
        start=next(i for i,r in enumerate(rows) if b'"type": "trace_begin"' in bytes.fromhex(r['hex']))
        for mutation in ('tx','noise','partial'):
            changed=deepcopy(rows)
            if mutation=='tx':changed.insert(start+1,dict(t_ns=changed[start]['t_ns'],direction='tx',hex=b'@999999 status\n'.hex()))
            elif mutation=='noise':changed[start+1]['hex']=b'PANIC/reset\n'.hex()
            else:changed[-1]['hex']=bytes.fromhex(changed[-1]['hex']).rstrip(b'\n').hex()
            with self.assertRaises(ValueError):parse(changed,'trace')
    def test_post_end_quartet_and_final_identity_are_required(self):
        data,raw,index=fixture('fixed');c=data['cohorts'][0]
        class Probe:
            def __init__(self,complete):self.records=[];self.commands=[];self.complete=complete
            def send(self,rid,command):self.commands.append((rid,command))
            def wait(self,predicate,timeout,label):
                self.records.extend([c['begin'],*c['samples'],c['end']])
                if predicate(self.records) is not None:raise AssertionError('returned at end without quartet')
                self.records.extend(list(c['post_status'].values())[:3])
                if predicate(self.records) is not None:raise AssertionError('returned at partial quartet')
                if not self.complete:raise TimeoutError('synthetic missing fourth post-end row')
                self.records.append(list(c['post_status'].values())[3]);return predicate(self.records)
        probe=Probe(True);value=capture.timed(probe,c['begin']['request_id'],'fixed')
        self.assertEqual(value['post_status'],c['post_status']);self.assertEqual(len(probe.commands),1)
        probe=Probe(False)
        with self.assertRaises(TimeoutError):capture.timed(probe,c['begin']['request_id'],'fixed')
        self.assertEqual(len(probe.commands),1)
        changed=deepcopy(c);changed['post_status']['status']['step']+=1
        with self.assertRaisesRegex(ValueError,'post-end App step'):rig.cohort(changed,PACKAGE,'fixed')
        rows=wire_rows(raw);end=next(i for i,r in enumerate(rows) if b'"type": "bench_end"' in bytes.fromhex(r['hex']))
        del rows[end+1:end+5]
        with self.assertRaisesRegex(ValueError,'post-end status completed'):parse(rows,'fixed')
    def test_atomic_transient_and_permanent_failure(self):
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'receipt.json';old=b'{"old":true}\n';path.write_bytes(old)
            original=rig.os.replace;calls=0
            def replace(src,dst):
                nonlocal calls
                calls+=1
                if calls==1:raise OSError(errno.EINVAL,'synthetic transient')
                original(src,dst)
            with patch.object(rig.os,'replace',replace),patch.object(rig.time,'sleep'):rig.atomic_json(path,{'new':True})
            self.assertEqual(json.loads(path.read_text()),{'new':True});self.assertEqual(calls,2)
            retained=path.read_bytes()
            with patch.object(rig.os,'replace',side_effect=OSError(errno.EINVAL,'permanent')) as replaced,patch.object(rig.time,'sleep'):
                with self.assertRaises(OSError):rig.atomic_json(path,{'bad':True})
            self.assertEqual(path.read_bytes(),retained);self.assertEqual(replaced.call_count,3)
    def test_capture_stops_after_uncertain_response_or_receipt_failure(self):
        class FakeLink:
            instance=None;timeout=False
            def __init__(self,port,path):
                if port!='COM28':raise AssertionError('unexpected port')
                path.write_text('',encoding='ascii');self.records=[];self.buffer=bytearray();self.commands=[];self.closed=False
                self.bundle=deepcopy(fixture('fixed')[0]['initial_status']);FakeLink.instance=self
            def status_bundle(self,rid,command='status'):
                self.commands.append(command)
                if self.timeout and command=='batch 0':raise TimeoutError('synthetic uncertain batch response')
                self.bundle['status'].update(analyze.command_changes(command))
                self.bundle['resource_status']['scene']=self.bundle['status']['scene']
                b=deepcopy(self.bundle)
                for row in b.values():row['request_id']=rid
                self.records.extend(b.values());return b
            def close(self):self.closed=True
        legacy=types.SimpleNamespace(Link=FakeLink,__file__=str(rig.core.LEGACY))
        for failure in ('timeout','receipt'):
            FakeLink.timeout=failure=='timeout'
            with tempfile.TemporaryDirectory() as temp:
                args=argparse.Namespace(output=Path(temp)/'run',profile='fixed',command='capture')
                original_replace=rig.os.replace
                def replace(src,dst):
                    if failure=='receipt' and FakeLink.instance and FakeLink.instance.commands[-1:]==['prepare 1']:
                        raise OSError(errno.EINVAL,'synthetic permanent receipt failure')
                    original_replace(src,dst)
                FakeLink.instance=None
                with patch.object(rig.core,'load_legacy',return_value=legacy),patch.object(rig.os,'replace',replace),patch.object(rig.time,'sleep'):
                    with self.assertRaises((TimeoutError,OSError)):capture.run(args,PACKAGE,{'offline_fake':True},None,None)
                self.assertTrue(FakeLink.instance.closed)
                self.assertEqual(FakeLink.instance.commands[-1],'batch 0' if failure=='timeout' else 'prepare 1')
                self.assertNotIn('stop',FakeLink.instance.commands);self.assertNotIn('cap 30',FakeLink.instance.commands)

if __name__=='__main__':unittest.main(verbosity=2)
