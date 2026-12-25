"""Offline validators and fake-link fail-stop checks; never opens a serial port."""
import argparse
import copy
import errno
import json
from pathlib import Path
import tempfile
import types
import unittest
from unittest.mock import patch
import playback_smoke as smoke

HERE=Path(__file__).resolve().parent
PACKAGE=smoke.rig.core.load_package(HERE/'installed-image-001/ota-app-only')
INSTALL=smoke.rig.core.verify_install(HERE/'install-candidate-001/receipt.json',PACKAGE)
BUNDLE=json.loads((HERE/'preflight-001/results.json').read_text(encoding='utf-8'))['initial_status']

class FakeLink:
    instances=[]
    fail_command=None
    def __init__(self,port,raw):
        if port!='COM28':raise AssertionError('unexpected port')
        raw.write_text('',encoding='ascii')
        self.bundle=copy.deepcopy(BUNDLE);self.records=[];self.buffer=bytearray()
        self.commands=[];self.closed=False;self.instances.append(self)
    def close(self):self.closed=True
    def status_bundle(self,rid,command='status'):
        self.commands.append(command)
        if command==self.fail_command:raise TimeoutError('synthetic uncertain response')
        s=self.bundle['status'];parts=command.split();kind=parts[0]
        mapping={'prepare':'prepare_before_wait','hud':'hud','cap':'cap_fps','damage':'damage',
            'pipeline':'strip_rows','parallel':'parallel','compute':'compute','pause':'paused',
            'palette':'palette','transport':'transport'}
        if kind in mapping:
            field=mapping[kind]
            s[field]=(parts[1] if kind=='transport' else bool(int(parts[1])) if
                kind in ('prepare','hud','damage','parallel','compute','pause') else int(parts[1]))
        elif kind=='horizon':s['horizon_override_row']=-1
        elif kind=='params':s.update(x=float(parts[1]),y=float(parts[2]))
        elif kind in ('scene','preset'):
            if kind=='scene':s.update(scene=parts[1],preset=0,model='default')
            else:s['preset']=int(parts[1])
            s.update(step=0,x=.5,y=.5)
            self.bundle['resource_status']['scene']=s['scene']
        elif kind!='status':raise AssertionError('unexpected command '+command)
        if kind in ('parallel','compute') and parts[1]=='1':s['worker_stack_hwm_bytes']=4096
        s['step']+=1
        response=copy.deepcopy(self.bundle)
        for row in response.values():row['request_id']=rid
        self.records.extend(response.values())
        return response

class PlaybackSmokeTests(unittest.TestCase):
    def setUp(self):FakeLink.instances=[];FakeLink.fail_command=None
    def test_plan_has_nine_all_presets_and_two_transports(self):
        cases=smoke.plan()
        self.assertEqual(len(cases),9)
        self.assertEqual({(c['scene'],c['preset']) for c in cases},
                         {(s,p) for s in smoke.rig.SCENES for p in range(3)})
        self.assertEqual({c['transport'] for c in cases},{'window','stream'})
    def test_identity_mode_failure_and_counters_reject(self):
        valid=copy.deepcopy(BUNDLE)
        smoke.check_status(valid,PACKAGE,False,{},None)
        for field,value in [('prepare_before_wait',True),('ready',False),('failure','bad'),
                            ('heap_free',0),('touch_ready',False)]:
            broken=copy.deepcopy(valid);broken['status'][field]=value
            with self.assertRaises(ValueError):smoke.check_status(broken,PACKAGE,False,{},valid)
        broken=copy.deepcopy(valid);broken['status']['telemetry_drops']+=1
        with self.assertRaises(ValueError):smoke.check_status(broken,PACKAGE,False,{},valid)
        broken=copy.deepcopy(valid);broken['ota_status']['selected_offset']=65536
        with self.assertRaises(ValueError):smoke.check_status(broken,PACKAGE,False,{},valid)
        fresh=copy.deepcopy(valid);fresh['status'].update(compute=True,worker_stack_hwm_bytes=0)
        smoke.check_status(fresh,PACKAGE,False,{})
        with self.assertRaises(ValueError):smoke.check_status(fresh,PACKAGE,False,{},require_worker=True)
    def test_response_ordering_and_correlation(self):
        rows=[dict(type=t,request_id=7) for t in ('status','touch_status','resource_status','ota_status')]
        smoke.check_records(rows,7)
        for broken in (rows[:-1],rows+[rows[0]],rows[:-1]+[dict(type='busy',request_id=7)]):
            with self.assertRaises(ValueError):smoke.check_records(broken,7)
        with self.assertRaises(ValueError):smoke.check_records(rows,8)
    def test_advancement_rejects_stall_or_configuration_change(self):
        before=copy.deepcopy(BUNDLE);after=copy.deepcopy(before)
        with self.assertRaises(ValueError):smoke.advancement(before,after)
        after['status']['step']+=3
        self.assertEqual(smoke.advancement(before,after)['simulation_steps_advanced'],3)
        after['status']['preset']=(after['status']['preset']+1)%3
        with self.assertRaises(ValueError):smoke.advancement(before,after)
    def execute_fake(self,temp):
        args=argparse.Namespace(output=Path(temp)/'run',wait_seconds=2.)
        legacy=types.SimpleNamespace(Link=FakeLink,__file__=str(smoke.rig.core.LEGACY))
        with patch.object(smoke.rig.core,'load_legacy',return_value=legacy),patch.object(smoke,'quiet'):
            smoke.run(args,PACKAGE,INSTALL)
        return json.loads((args.output/'results.json').read_text(encoding='utf-8'))
    def test_fake_success_final_configuration_and_close(self):
        with tempfile.TemporaryDirectory() as temp:
            result=self.execute_fake(temp)
            self.assertEqual(result['outcome'],'PLAYBACK_LIVENESS_PASS')
            self.assertEqual(len(result['cases']),9)
            final=result['final_status']['status']
            self.assertEqual((final['scene'],final['preset'],final['transport'],final['cap_fps']),
                             ('stormglass-v2n-interleaved',0,'stream',30))
            self.assertIs(final['prepare_before_wait'],True)
        self.assertTrue(FakeLink.instances[-1].closed)
        self.assertEqual(FakeLink.instances[-1].commands[-2:],['status','status'])
    def test_uncertain_response_stops_without_restore(self):
        FakeLink.fail_command='preset 1'
        with tempfile.TemporaryDirectory() as temp:
            with self.assertRaises(TimeoutError):self.execute_fake(temp)
            result=json.loads((Path(temp)/'run/results.json').read_text(encoding='utf-8'))
            self.assertEqual(result['outcome'],'FAILED_PLAYBACK_SMOKE')
            self.assertEqual(result['pending_command']['command'],'preset 1')
        link=FakeLink.instances[-1]
        self.assertEqual(link.commands[-1],'preset 1')
        self.assertNotIn('prepare 0',link.commands)
        self.assertTrue(link.closed)
    def test_atomic_transient_open_and_replace_recover(self):
        with tempfile.TemporaryDirectory() as temp:
            target=Path(temp)/'results.json';target.write_text('{"old":true}\n',encoding='utf-8')
            original_open=Path.open;opened=0
            def flaky_open(path,*args,**kwargs):
                nonlocal opened
                if path.name.startswith('.results.json.'):
                    opened+=1
                    if opened==1:raise OSError(errno.EINVAL,'synthetic transient open')
                return original_open(path,*args,**kwargs)
            with patch.object(Path,'open',flaky_open),patch.object(smoke.time,'sleep'):
                smoke.atomic_receipt(target,{'after_open_retry':True})
            self.assertEqual(json.loads(target.read_text()),{'after_open_retry':True})
            original_replace=smoke.os.replace;replaced=0
            def flaky_replace(src,dst):
                nonlocal replaced
                replaced+=1
                if replaced==1:raise PermissionError(errno.EACCES,'synthetic sharing failure')
                original_replace(src,dst)
            with patch.object(smoke.os,'replace',flaky_replace),patch.object(smoke.time,'sleep'):
                smoke.atomic_receipt(target,{'after_replace_retry':True})
            self.assertEqual(json.loads(target.read_text()),{'after_replace_retry':True})
            self.assertEqual((opened,replaced),(2,2))
    def test_atomic_permanent_failure_preserves_old_receipt_and_stops_uart(self):
        with tempfile.TemporaryDirectory() as temp:
            target=Path(temp)/'results.json';old=b'{"old":true}\n';target.write_bytes(old)
            with patch.object(smoke.os,'replace',side_effect=OSError(errno.EINVAL,'permanent replace')) as replaced,patch.object(smoke.time,'sleep'):
                with self.assertRaises(OSError):smoke.atomic_receipt(target,{'new':True})
            self.assertEqual(target.read_bytes(),old);self.assertEqual(replaced.call_count,3)
            self.assertEqual(len(list(Path(temp).glob('.results.json.*.pending'))),1)
        with tempfile.TemporaryDirectory() as temp:
            original_replace=smoke.os.replace;retained=[]
            def fail_after_prepare(src,dst):
                if FakeLink.instances and FakeLink.instances[-1].commands[-1:] == ['prepare 1']:
                    if not retained:retained.append(Path(dst).read_bytes())
                    raise OSError(errno.EINVAL,'permanent receipt failure after response')
                original_replace(src,dst)
            with patch.object(smoke.os,'replace',fail_after_prepare),patch.object(smoke.time,'sleep'):
                with self.assertRaises(OSError):self.execute_fake(temp)
            receipt=Path(temp)/'run/results.json'
            self.assertEqual(receipt.read_bytes(),retained[0])
            self.assertEqual(FakeLink.instances[-1].commands,['status','prepare 1'])
            self.assertTrue(FakeLink.instances[-1].closed)

if __name__=='__main__':unittest.main(verbosity=2)
