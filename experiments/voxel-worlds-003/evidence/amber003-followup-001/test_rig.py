"""Temporary labelled synthetic follow-up tests; no serial object is opened."""
from contextlib import redirect_stdout
from copy import deepcopy
import hashlib
import io
import json
from pathlib import Path
import tempfile
import types
import unittest
from unittest.mock import patch
import followup_rig as rig
import analyze
import capture

BASE=rig.HERE.parent/'amber003-physical-001'
PACKAGE=rig.load_package(BASE/'installed-image-001/ota-app-only')
SOURCE=json.loads((BASE/'fixed-abba-001/results.json').read_text())


def native_fixture():
    rows=[]
    for scene in rig.SCENES:
        for preset in rig.PRESETS:
            for n in rig.BENCH_STEPS:
                key=f'SYNTHETIC preset{preset} steps{126*n}'
                rows.append(dict(scene=scene,preset=preset,palette=1,seed=rig.SEED,steps=126*n,
                    arena_bytes=101376,compute_modes_match=[0,1],
                    frame_hash=hashlib.sha256(key.encode()).hexdigest()[:16],
                    state_hash=hashlib.sha256(('state'+key).encode()).hexdigest()[:16]))
    return dict(profile='fixed',records=rows),{rig.oracle_key(*(r[k] for k in ('scene','preset','palette','seed','steps'))):r for r in rows}


def fixture():
    _,index=native_fixture()
    data=dict(outcome='MEASURED',profile='fixed',scope='SYNTHETIC TEMPORARY; NOT NEW CYD MEASUREMENTS',
        rig_package=PACKAGE,source_tree_sha256=PACKAGE['source_tree_sha256'],firmware_sha256=PACKAGE['image_sha256'],
        rig_plan=rig.plan(),transactions=[],cohorts=[],invalid_attempts=[])
    current=deepcopy(SOURCE['initial_status']);rid=1
    current['status'].update(scene='stormglass-v2m',preset=0,palette=1,step=0,seed=rig.SEED,model='default',
        x=.5,y=.5,horizon_override_row=-1,prepare_before_wait=True,batch_updates=True,bench_steps=1,
        cap_fps=0,hud=False,damage=False,paused=False,transport='window',strip_rows=16,parallel=True,
        compute=True,telemetry_drops=0,input_drops=0,dropped_steps=0,clamped_simulation_us=0)
    def status(command):
        nonlocal rid
        current['status'].update(analyze.command_changes(command))
        if command.startswith(('scene ','preset ')):current['status'].update(step=0,seed=rig.SEED)
        current['resource_status'].update(scene=current['status']['scene'],compute_supported=current['status']['scene']=='amber003-worker')
        result=deepcopy(current)
        for row in result.values():row['request_id']=rid
        data['transactions'].append(dict(request_id=rid,command=command,kind='status',bundle=result));rid+=1
        return result
    data['initial_status']=status('status')
    for planned in rig.plan():
        case=dict(planned)
        template=next(c for c in SOURCE['cohorts'] if c['case']['scene']==case['scene'] and c['case']['bench_steps']==case['bench_steps'])
        c=deepcopy(template)
        for command in rig.configuration_commands(case):bundle=status(command)
        case.update(seed=rig.SEED,telemetry_drops_baseline=0);c.update(case=case,configured_status=bundle)
        c['begin'].update(scene=case['scene'],preset=case['preset'],palette=1,seed=rig.SEED,compute=bool(case['compute']))
        end_steps=126*case['bench_steps'];oracle=index[rig.oracle_key(case['scene'],case['preset'],1,rig.SEED,end_steps)]
        c['end'].update(app_step_end=end_steps,frame_hash=oracle['frame_hash'],state_hash=oracle['state_hash'],telemetry_drops=0,external_commands=0)
        for row in (c['begin'],*c['samples'],c['end']):row['request_id']=rid
        current['status']['step']=end_steps;c['post_status']=deepcopy(current)
        for row in c['post_status'].values():row['request_id']=rid
        c['final_App_steps']=end_steps;data['cohorts'].append(c)
        data['transactions'].append(dict(request_id=rid,command='bench 96',kind='timed'));rid+=1
    data['final_status']=status('status')
    return data,index


def raw(data):
    events=[];clock=0;cohorts={c['begin']['request_id']:c for c in data['cohorts']}
    for tx in data['transactions']:
        clock+=1;events.append(dict(t_ns=clock,direction='tx',hex=f"@{tx['request_id']} {tx['command']}\n".encode().hex()))
        if tx['kind']=='timed':
            c=cohorts[tx['request_id']];rows=[c['begin'],*c['samples'],c['end'],*c['post_status'].values()]
        else:rows=list(tx['bundle'].values())
        for row in rows:
            clock+=1;events.append(dict(t_ns=clock,direction='rx',hex=(json.dumps(row)+'\n').encode().hex()))
    with tempfile.TemporaryDirectory(prefix='SYNTHETIC-followup-') as directory:
        path=Path(directory)/'SYNTHETIC-uart.jsonl';path.write_text(''.join(json.dumps(e)+'\n' for e in events),encoding='ascii')
        return rig.raw_uart(path,'fixed')


class Followup(unittest.TestCase):
    def test_complete_plan_groups_and_actual_compute(self):
        data,index=fixture();result=analyze.audit(data,PACKAGE,raw(data),index)
        self.assertEqual((result['cohorts'],result['samples'],len(result['groups']),len(result['comparisons'])),(48,4608,24,12))
        self.assertTrue(all(g['samples']==192 for g in result['groups']))
        self.assertEqual({(r['study'],r['preset'],r['bench_steps']) for r in result['comparisons']},
                         {(s,p,n) for s in rig.STUDIES for p in rig.PRESETS for n in rig.BENCH_STEPS})
        for r in result['comparisons']:
            self.assertEqual((r['reference_compute'],r['candidate_compute']),(0,0) if r['study']=='cache-to-math' else (0,1))

    def test_preset_compute_and_capability_mutations_reject(self):
        data,_=fixture()
        for field,value in (('preset',0),('compute',True)):
            c=deepcopy(next(c for c in data['cohorts'] if c['case']['preset']==2 and c['case']['compute']==0))
            c['begin'][field]=value
            with self.assertRaisesRegex(ValueError,'begin context'):rig.cohort(c,PACKAGE)
        for field in ('preset','compute'):
            c=deepcopy(next(c for c in data['cohorts'] if c['case']['preset']==2 and c['case']['compute']==0))
            c['configured_status']['status'][field]=0 if field=='preset' else True
            with self.assertRaises(ValueError):rig.cohort(c,PACKAGE)
        c=deepcopy(next(c for c in data['cohorts'] if c['case']['scene']=='amber003-worker' and c['case']['compute']==0))
        c['post_status']['resource_status']['compute_supported']=False
        with self.assertRaisesRegex(ValueError,'capability'):rig.cohort(c,PACKAGE)

    def test_explicit_preset_compute_commands_required(self):
        for name in ('preset ','compute '):
            data,index=fixture();position=next(i for i,t in enumerate(data['transactions']) if t['command'].startswith(name))
            data['transactions'].pop(position)
            with self.assertRaisesRegex(ValueError,'explicit study configuration'):analyze.audit(data,PACKAGE,raw(data),index)
        self.assertEqual(analyze.command_changes('preset 2'),dict(preset=2,x=.5,y=.5))
        self.assertEqual(analyze.command_changes('compute 0'),{'compute':False})

    def test_study_preset_order_and_native_mismatch_reject(self):
        for field,value in (('study','wrong'),('preset',2),('ordinal',100)):
            data,index=fixture();data['cohorts'][0]['case'][field]=value
            with self.assertRaises(ValueError):analyze.audit(data,PACKAGE,raw(data),index)
        data,index=fixture();next(iter(index.values()))['state_hash']='0'*16
        # Mutate a physically requested key, not the unmeasured M oracle.
        index[rig.oracle_key('amber003-cache',0,1,rig.SEED,126)]['state_hash']='0'*16
        with self.assertRaisesRegex(ValueError,'native/target'):analyze.audit(data,PACKAGE,raw(data),index)

    def test_native24_keys_presets_and_cross_alias_equality(self):
        m,index=native_fixture();rig.validate_native_coverage(m,index)
        for mutation in ('missing','preset','compute','alias','arena'):
            m,index=native_fixture();key=next(iter(index));row=index[key]
            if mutation=='missing':index.pop(key)
            elif mutation=='preset':index[(key[0],9,*key[2:])]=index.pop(key)
            elif mutation=='compute':row['compute_modes_match']=[1]
            elif mutation=='alias':row['state_hash']='0'*16
            else:row['arena_bytes']=101375
            with self.assertRaises(ValueError,msg=mutation):rig.validate_native_coverage(m,index)

    def test_capture_failure_no_retry_or_restore(self):
        calls=[]
        class Link:
            def __init__(self,port,path):self.records=[];self.buffer=bytearray();calls.append(('open',port))
            def status_bundle(self,rid,command):calls.append(('query',rid,command));raise ValueError('synthetic preflight rejection')
            def close(self):calls.append(('close',))
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-followup-failure-') as directory:
            args=types.SimpleNamespace(output=Path(directory)/'new',profile='fixed',command='capture')
            with patch.object(rig.core,'load_legacy',return_value=types.SimpleNamespace(Link=Link,__file__=__file__)):
                with self.assertRaisesRegex(ValueError,'synthetic preflight'):capture.run(args,PACKAGE,{},None,None)
            self.assertEqual(json.loads((args.output/'results.json').read_text())['outcome'],'FAILED_CAPTURE')
        self.assertEqual(calls,[('open','COM28'),('query',70000,'status'),('close',)])

    def test_actual_controller_all48_cases_without_uart(self):
        data,index=fixture();calls=[];saved={};active=[];cursor=0
        class Link:
            def __init__(self,port,path):
                self.records=[];self.buffer=bytearray();self.current=deepcopy(data['initial_status']);self.closed=False
                active.append(self);self.port=port
            def status_bundle(self,rid,command):
                calls.append(command);self.current['status'].update(analyze.command_changes(command))
                if command.startswith(('scene ','preset ')):self.current['status'].update(step=0,seed=rig.SEED)
                self.current['resource_status'].update(scene=self.current['status']['scene'],compute_supported=self.current['status']['scene']=='amber003-worker')
                result=deepcopy(self.current)
                for row in result.values():row['request_id']=rid
                self.records.extend(deepcopy(list(result.values())));return result
            def close(self):self.closed=True
        def timed(link,rid,profile):
            nonlocal cursor
            c=deepcopy(data['cohorts'][cursor]);cursor+=1
            rig.configured(link.current,PACKAGE,c['case'])
            self.assertEqual(calls[-7:],rig.configuration_commands(c['case']))
            for row in (c['begin'],*c['samples'],c['end'],*c['post_status'].values()):row['request_id']=rid
            link.current=deepcopy(c['post_status'])
            return {key:c[key] for key in ('begin','samples','end','post_status')}
        def save(path,value):saved['last']=value
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-followup-controller-') as directory:
            args=types.SimpleNamespace(output=Path(directory)/'new',profile='fixed',command='capture')
            with patch.object(rig.core,'load_legacy',return_value=types.SimpleNamespace(Link=Link,__file__=__file__)),\
                 patch.object(capture,'timed',side_effect=timed),patch.object(rig,'atomic_json',side_effect=save),redirect_stdout(io.StringIO()):
                capture.run(args,PACKAGE,{},index,{'scope':'SYNTHETIC'})
        self.assertEqual(cursor,48);self.assertTrue(active[0].closed)
        self.assertEqual(saved['last']['outcome'],'MEASURED');self.assertEqual(len(saved['last']['cohorts']),48)
        final=saved['last']['final_status']['status']
        self.assertEqual((final['scene'],final['preset'],final['compute'],final['cap_fps']),('amber003-worker',0,True,30))


if __name__=='__main__':
    print('SYNTHETIC TEMPORARY TESTS ONLY; intervals adapted, endpoint hashes synthetic, no UART.',flush=True)
    unittest.main(verbosity=2)
