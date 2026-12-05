"""Offline synthetic mutation tests; no measurement artifacts or serial access."""
from copy import deepcopy
import json
from pathlib import Path
import tempfile
import unittest
import analyze_dma
import rig

class RigTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.package=rig.core.load_package(rig.OLD/'installed-image-001/ota-app-only')
        cls.native,_=rig.oracles(rig.OLD/'host-oracles-001/manifest.json',cls.package)
        cls.primary=json.loads((rig.OLD/'qualification-001/results.json').read_text())
        cls.kernels=json.loads((rig.OLD/'kernels-001/results.json').read_text())

    def fixture(self):
        cohorts=[];raw={}
        for case in rig.plan():
            source=self.primary if case['scene']!='stormglass-v2n-interleaved' else self.kernels
            c=deepcopy(next(c for c in source['cohorts'] if c['case']['scene']==case['scene'] and
                c['case']['preset']==0 and c['case']['transport']=='window' and c['case']['compute']==1))
            rid=50000+case['ordinal']
            c['case']=dict(case,seed=c['begin']['seed'],telemetry_drops_baseline=0)
            c['begin'].update(prepare_before_wait=case['prepare_before_wait'],transport=case['transport'])
            for row in [c['begin'],*c['samples'],c['end']]:row['request_id']=rid
            for s in c['samples']:s['prepare_us']=200 if case['prepare_before_wait'] else 0
            bundle=deepcopy(self.primary['initial_status'])
            bundle['status']['prepare_before_wait']=case['prepare_before_wait']
            c['configured_status']=bundle
            cohorts.append(c);raw[rid]={k:deepcopy(c[k]) for k in ('begin','samples','end')}
        initial=deepcopy(self.primary['initial_status']);final=deepcopy(self.primary['final_status'])
        initial['status']['prepare_before_wait']=False;final['status']['prepare_before_wait']=False
        return dict(outcome='MEASURED',profile='dma-prepare-abba-001',rig_package=self.package,
            source_tree_sha256=self.package['source_tree_sha256'],firmware_sha256=self.package['image_sha256'],
            samples_per_cohort=96,invalid_attempts=[],rig_plan=rig.plan(),cohorts=cohorts,initial_status=initial,final_status=final),raw

    def test_exact_plan_and_grouping(self):
        p=rig.plan();self.assertEqual(len(p),24)
        for start in range(0,24,4):self.assertEqual([c['prepare_before_wait'] for c in p[start:start+4]],[False,True,True,False])
        data,raw=self.fixture();a=analyze_dma.audit(data,self.package,self.native,raw)
        self.assertEqual(len(a['groups']),12);self.assertEqual(a['samples'],2304)
        self.assertEqual(len(a['comparisons']),6)
        self.assertEqual(a['native_audit']['cohorts'],24)

    def test_prepare_mode_and_missing_metric(self):
        for mutation in (lambda c:c['begin'].update(prepare_before_wait=True),
                         lambda c:c['samples'][0].update(prepare_us=1),
                         lambda c:c['samples'][0].pop('prepare_us'),
                         lambda c:c['configured_status']['status'].update(prepare_before_wait=True)):
            data,raw=self.fixture();mutation(data['cohorts'][0])
            with self.assertRaises(ValueError):analyze_dma.audit(data,self.package,self.native,raw)

    def test_abba_case_order_and_full_count(self):
        data,raw=self.fixture();data['cohorts'].pop()
        with self.assertRaises(ValueError):analyze_dma.audit(data,self.package,self.native,raw)
        data,raw=self.fixture();data['cohorts'][0],data['cohorts'][1]=data['cohorts'][1],data['cohorts'][0]
        with self.assertRaises(ValueError):analyze_dma.audit(data,self.package,self.native,raw)

    def test_raw_cohort_order_is_abba_order(self):
        data,raw=self.fixture()
        items=list(raw.items())
        # Change only the wire/completion order, preserving every body and ID.
        for changed in (list(reversed(items)),[items[1],items[0],*items[2:]]):
            self.assertEqual(set(dict(changed)),set(raw))
            with self.assertRaisesRegex(ValueError,'raw cohort order differs'):
                analyze_dma.audit(data,self.package,self.native,dict(changed))

    def test_changed_raw_and_native_state(self):
        data,raw=self.fixture();data['cohorts'][0]['samples'][0]['interval_us']+=1
        with self.assertRaises(ValueError):analyze_dma.audit(data,self.package,self.native,raw)
        data,raw=self.fixture();c=data['cohorts'][0];c['end']['state_hash']='0'*16
        raw[c['begin']['request_id']]['end']['state_hash']='0'*16
        with self.assertRaises(ValueError):analyze_dma.audit(data,self.package,self.native,raw)

    def test_source_and_valid_slot(self):
        data,raw=self.fixture();data['initial_status']['ota_status']['image_state']=1
        with self.assertRaises(ValueError):analyze_dma.audit(data,self.package,self.native,raw)
        data,raw=self.fixture();data['source_tree_sha256']='0'*64
        with self.assertRaises(ValueError):analyze_dma.audit(data,self.package,self.native,raw)

    def test_oracle_manifest_image_binding(self):
        with tempfile.TemporaryDirectory() as td:
            m=deepcopy(self.native);m['package_image_sha256']='0'*64
            p=Path(td)/'manifest.json';p.write_text(json.dumps(m))
            with self.assertRaises(ValueError):rig.oracles(p,self.package)

    def test_raw_guard_reuse_and_identity_binding(self):
        data,raw=self.fixture();c=data['cohorts'][0]
        lines=[c['begin'],*c['samples'],c['end']]
        wire=b''.join((json.dumps(s)+'\n').encode() for s in lines)
        with tempfile.TemporaryDirectory() as td:
            p=Path(td)/'uart.jsonl'
            p.write_text(json.dumps(dict(direction='rx',hex=wire.hex())))
            self.assertEqual(len(rig.raw_core.raw_cohorts(p)),1)
            with self.assertRaises(ValueError):analyze_dma.raw_status(p,[data['initial_status']])
            first=(json.dumps(c['begin'])+'\n').encode()
            p.write_text('\n'.join(json.dumps(r) for r in [dict(direction='rx',hex=first.hex()),dict(direction='tx',hex='00')]))
            with self.assertRaises(ValueError):rig.raw_core.raw_cohorts(p)

if __name__=='__main__':unittest.main(verbosity=2)
