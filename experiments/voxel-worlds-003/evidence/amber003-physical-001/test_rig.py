"""Synthetic admission/order/native mutations; temporary files only, no UART."""
from copy import deepcopy
import json
from pathlib import Path
import tempfile
import types
import unittest
from unittest.mock import patch
import amber_rig as rig
import analyze
import capture
import install
from contextlib import redirect_stderr
import io

BASE=rig.HERE.parent/'voxel-update-batch-physical-001'
PACKAGE=rig.core.load_package(BASE/'installed-image-001/ota-app-only')
CAPTURES={profile:json.loads((BASE/(profile+'-abba-001')/'results.json').read_text())
          for profile in ('fixed','trace')}

def fixture(profile):
    """Adapt retained samples as labelled synthetic guard data, never evidence."""
    source=CAPTURES[profile]
    data=dict(outcome='MEASURED' if profile=='fixed' else 'CAPTURED_PENDING_NATIVE',profile=profile,
        rig_package=PACKAGE,source_tree_sha256=PACKAGE['source_tree_sha256'],firmware_sha256=PACKAGE['image_sha256'],
        rig_plan=rig.plan(profile),transactions=[],cohorts=[],invalid_attempts=[])
    current=deepcopy(source['initial_status']);rid=1;index={}
    current['status'].update(scene=rig.REFERENCE,preset=0,palette=1,step=0,model='default',
        x=.5,y=.5,horizon_override_row=-1,prepare_before_wait=True,batch_updates=True,bench_steps=1,
        cap_fps=0,hud=False,damage=False,paused=False,transport='window',strip_rows=16,
        parallel=True,compute=True,telemetry_drops=0,input_drops=0,dropped_steps=0,clamped_simulation_us=0)

    def status(command):
        nonlocal rid
        current['status'].update(analyze.command_changes(command))
        if command.startswith('scene '):current['status'].update(step=0,seed=0x414d4252)
        current['resource_status'].update(scene=current['status']['scene'],
            compute_supported=current['status']['scene']=='amber003-worker')
        result=deepcopy(current)
        for row in result.values():row['request_id']=rid
        data['transactions'].append(dict(request_id=rid,command=command,kind='status',bundle=result))
        rid+=1
        return result

    data['initial_status']=status('status')
    for planned in rig.plan(profile):
        case=dict(planned)
        template=next(c for c in source['cohorts'] if c['case']['scene']==rig.REFERENCE
            and c['case']['batch_updates'] and c['case']['bench_steps']==case['bench_steps']
            and c['case']['cap_fps']==case['cap_fps'])
        c=deepcopy(template)
        for command in ('cap '+str(case['cap_fps']),'batch 1','benchsteps '+str(case['bench_steps']),
                        'scene '+case['scene'],'palette 1'):
            bundle=status(command)
        case.update(seed=c['begin']['seed'],telemetry_drops_baseline=0)
        c.update(case=case,configured_status=bundle)
        for row in (c['begin'],*c['samples'],c['end']):row['request_id']=rid
        c['begin'].update(scene=case['scene'],palette=1,batch_updates=True,bench_steps=case['bench_steps'])
        c['end'].update(batch_updates=True,bench_steps=case['bench_steps'],telemetry_drops=0,external_commands=0)
        if profile=='trace':
            for field in ('dropped_steps','clamped_simulation_us'):
                c['begin'][field+'_begin']=0
                c['end'][field+'_collect_begin']=c['end'][field+'_end']=0
        current['status']['step']=c['end']['app_step_end']
        current['status']['worker_stack_hwm_bytes']=3000
        c['post_status']=deepcopy(current)
        c['post_status']['resource_status'].update(scene=case['scene'],compute_supported=case['scene']=='amber003-worker')
        for row in c['post_status'].values():row['request_id']=rid
        c['final_App_steps']=c['end']['app_step_end']
        data['cohorts'].append(c)
        command='bench 96' if profile=='fixed' else 'trace 96'
        data['transactions'].append(dict(request_id=rid,command=command,kind='timed'))
        key=rig.oracle_key(case['scene'],0,1,case['seed'],c['final_App_steps'])
        index[key]={field:c['end'][field] for field in ('frame_hash','state_hash')}
        rid+=1
    data['final_status']=status('status')
    return data,index

def raw(data):
    events=[];clock=0;cohorts={c['begin']['request_id']:c for c in data['cohorts']}
    for tx in data['transactions']:
        clock+=1
        events.append(dict(t_ns=clock,direction='tx',hex=f"@{tx['request_id']} {tx['command']}\n".encode().hex()))
        rid=tx['request_id']
        if tx['kind']=='timed':
            c=cohorts[rid];rows=[c['begin'],*c['samples'],c['end'],*c['post_status'].values()]
        else:rows=list(tx['bundle'].values())
        for row in rows:
            clock+=1
            events.append(dict(t_ns=clock,direction='rx',hex=(json.dumps(row)+'\n').encode().hex()))
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'synthetic-uart.jsonl'
        path.write_text(''.join(json.dumps(row)+'\n' for row in events),encoding='ascii')
        return rig.raw_uart(path,data['profile'])

class RigTests(unittest.TestCase):
    def test_complete_profiles_and_grouping(self):
        for profile in ('fixed','trace'):
            data,index=fixture(profile)
            result=analyze.audit(data,PACKAGE,raw(data),index)
            self.assertEqual((result['cohorts'],result['samples'],len(result['groups']),len(result['comparisons'])),
                             (24,2304,12,6))
            self.assertEqual({c['candidate_scene'] for c in result['comparisons']},set(rig.VARIANTS))
            self.assertTrue(all(row['batch_updates'] for row in result['groups']))
            self.assertTrue(all(row['samples']==192 for row in result['groups']))

    def test_abba_and_fixed_work(self):
        for profile in ('fixed','trace'):
            plan=rig.plan(profile)
            self.assertEqual(len(plan),24)
            for begin in range(0,24,4):
                group=plan[begin:begin+4]
                self.assertEqual([c['arm'] for c in group],['reference','candidate','candidate','reference'])
                self.assertEqual([c['repeat'] for c in group],[0,0,1,1])
                self.assertEqual(len({c['trial_variant'] for c in group}),1)
                self.assertTrue(all(c['batch_updates'] and c['compute']==1 for c in group))

    def test_plan_or_temporal_reordering_rejects(self):
        for field in ('arm','trial_variant','ordinal'):
            data,index=fixture('fixed');data['cohorts'][0]['case'][field]='wrong'
            with self.assertRaises(ValueError):analyze.audit(data,PACKAGE,raw(data),index)
        data,index=fixture('fixed');data['cohorts'][0],data['cohorts'][1]=data['cohorts'][1],data['cohorts'][0]
        with self.assertRaises(ValueError):analyze.audit(data,PACKAGE,raw(data),index)

    def test_parallel_capability_must_be_truthful(self):
        data,index=fixture('fixed')
        for alias in rig.SCENES:
            c=deepcopy(next(c for c in data['cohorts'] if c['case']['scene']==alias))
            c['configured_status']['resource_status']['compute_supported']=alias!='amber003-worker'
            with self.assertRaises(ValueError):rig.cohort(c,PACKAGE,'fixed')
            c=deepcopy(next(c for c in data['cohorts'] if c['case']['scene']==alias))
            c['post_status']['resource_status']['compute_supported']=alias!='amber003-worker'
            with self.assertRaises(ValueError):rig.cohort(c,PACKAGE,'fixed')

    def test_native_mismatch_and_full_pixel_contract(self):
        data,index=fixture('fixed');bad=deepcopy(index)
        next(iter(bad.values()))['state_hash']='0000000000000000'
        with self.assertRaises(ValueError):analyze.audit(data,PACKAGE,raw(data),bad)
        for field,value in (('transmitted_pixels',76799),('steps',0),('interval_us',0),('prepare_us',-1)):
            data,index=fixture('fixed');data['cohorts'][0]['samples'][0][field]=value
            with self.assertRaises(ValueError):analyze.audit(data,PACKAGE,raw(data),index)

    def test_trace_actual_step_accounting(self):
        data,index=fixture('trace');data['cohorts'][0]['end']['app_step_end']+=1
        with self.assertRaises(ValueError):analyze.audit(data,PACKAGE,raw(data),index)

    def test_alias_seed_must_remain_the_reference_seed(self):
        data,index=fixture('fixed')
        for c in data['cohorts']:
            bad=deepcopy(c);bad['configured_status']['status']['seed']=1
            with self.assertRaisesRegex(ValueError,'seed mismatch'):rig.cohort(bad,PACKAGE,'fixed')

    def test_incomplete_or_wrong_identity_rejects(self):
        for mutation in ('partial','tree','drop','post-quartet'):
            data,index=fixture('fixed')
            if mutation=='partial':data['cohorts'].pop()
            elif mutation=='tree':data['initial_status']['ota_status']['source_tree_sha256']='f'*64
            elif mutation=='drop':data['cohorts'][0]['end']['external_commands']=1
            else:data['cohorts'][0]['post_status'].pop('ota_status')
            with self.assertRaises((ValueError,KeyError)):analyze.audit(data,PACKAGE,raw(data),index)

    def test_old_package_rejected_before_uart(self):
        with self.assertRaisesRegex(ValueError,'environment'):rig.load_package(BASE/'installed-image-001/ota-app-only')

    def test_install_requires_both_deliberate_flags(self):
        paths=['--package','missing','--baseline-package','missing',
               '--baseline-install-receipt','missing','--output','missing']
        for flags in ([],['--physical'],['--commit']):
            with redirect_stderr(io.StringIO()),self.assertRaises(SystemExit):install.arguments(paths+flags)
        self.assertTrue(install.arguments(paths+['--physical','--commit']).commit)

    def test_retained_install_two_row_identity_without_fabricated_quartet(self):
        receipt=json.loads((BASE/'install-candidate-001/receipt.json').read_text())
        snapshot=receipt['cases'][-1]['snapshot_after']
        self.assertEqual(set(snapshot),{'status','ota_status'})
        install.check_install_identity(snapshot,PACKAGE)
        bad=deepcopy(snapshot);bad['status']['build_identity']='wrong'
        with self.assertRaises(ValueError):install.check_install_identity(bad,PACKAGE)

    def test_capture_failure_closes_without_restoration_or_retry(self):
        calls=[]
        class Link:
            def __init__(self,port,path):
                self.records=[];self.buffer=bytearray();calls.append(('open',port))
            def status_bundle(self,rid,command):
                calls.append(('query',rid,command));raise ValueError('synthetic preflight rejection')
            def close(self):calls.append(('close',))
        with tempfile.TemporaryDirectory() as folder:
            output=Path(folder)/'synthetic-failed'
            args=types.SimpleNamespace(output=output,profile='fixed',command='capture')
            with patch.object(rig.core,'load_legacy',return_value=types.SimpleNamespace(Link=Link,__file__=str(__file__))):
                with self.assertRaisesRegex(ValueError,'synthetic preflight'):capture.run(args,PACKAGE,{},None,None)
            self.assertEqual(json.loads((output/'results.json').read_text())['outcome'],'FAILED_CAPTURE')
        self.assertEqual(calls,[('open','COM28'),('query',70000,'status'),('close',)])

if __name__=='__main__':
    unittest.main(verbosity=2)
