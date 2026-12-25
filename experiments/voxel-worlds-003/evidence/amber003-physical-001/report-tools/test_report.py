"""Labelled temporary synthetic report tests; never new hardware evidence."""
from contextlib import contextmanager, ExitStack
from copy import deepcopy
import csv
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import report
import test_rig as fixtures


def dump(path,value):path.write_text(json.dumps(value,indent=2)+'\n',encoding='utf-8')


@contextmanager
def synthetic(profile):
    with tempfile.TemporaryDirectory(prefix='SYNTHETIC-Amber-report-') as directory:
        root=Path(directory);capture=root/'SYNTHETIC-capture';capture.mkdir()
        data,index=fixtures.fixture(profile)
        data['scope']='SYNTHETIC REPORT-TOOL FIXTURE; NOT NEW CYD MEASUREMENTS'
        for c in data['cohorts']:
            if c['case']['arm']=='candidate':
                factor=1.08 if c['case']['trial_variant']==report.rig.VARIANTS[0] else .92
                for sample in c['samples']:sample['interval_us']=int(sample['interval_us']*factor)
        install=root/'SYNTHETIC-install.json';dump(install,{'scope':'SYNTHETIC'})
        installation=dict(path=str(install),sha256=report.digest(install),self_test_pass=True)
        oracle=root/'SYNTHETIC-native.json';dump(oracle,{'scope':'SYNTHETIC; native validator replaced in this unit fixture'})
        record=dict(path=str(oracle),sha256=report.digest(oracle))
        data.update(rig_installation=installation,native_oracles=record if profile=='fixed' else None)
        uart=capture/'uart.jsonl';events=[];clock=0
        cohorts={c['begin']['request_id']:c for c in data['cohorts']}
        for tx in data['transactions']:
            clock+=1;events.append(dict(t_ns=clock,direction='tx',hex=f"@{tx['request_id']} {tx['command']}\n".encode().hex()))
            if tx['kind']=='timed':
                c=cohorts[tx['request_id']];rows=[c['begin'],*c['samples'],c['end'],*c['post_status'].values()]
            else:rows=list(tx['bundle'].values())
            for row in rows:
                clock+=1;events.append(dict(t_ns=clock,direction='rx',hex=(json.dumps(row)+'\n').encode().hex()))
        uart.write_text(''.join(json.dumps(e)+'\n' for e in events),encoding='ascii')
        data['raw_uart_sha256']=report.digest(uart);dump(capture/'results.json',data)
        native=dict(profile=profile,capture_results_sha256=report.digest(capture/'results.json'),capture_uart_sha256=report.digest(uart))
        parsed=report.rig.raw_uart(uart,profile)
        analysis=report.strict.audit(data,fixtures.PACKAGE,parsed,index)
        analysis.update(package=fixtures.PACKAGE,installation=installation,native_oracles=record,
                        results_sha256=report.digest(capture/'results.json'),uart_sha256=report.digest(uart))
        analysis_path=root/'SYNTHETIC-analysis.json';dump(analysis_path,analysis)
        with ExitStack() as stack:
            stack.enter_context(patch.object(report.rig,'load_package',return_value=fixtures.PACKAGE))
            stack.enter_context(patch.object(report.rig.core,'verify_install',return_value=installation))
            stack.enter_context(patch.object(report.rig,'native_manifest',return_value=(native,index,record)))
            yield dict(root=root,capture=capture,analysis=analysis_path,package=Path(fixtures.PACKAGE['path']),
                       data=data,analysis_data=analysis,native=native,installation=installation,record=record)


def verified(f):return report.verify(f['capture'],f['analysis'],f['package'])


class Reports(unittest.TestCase):
    def test_strict_replay_and_complete_outputs_both_profiles(self):
        for profile in ('fixed','trace'):
            with synthetic(profile) as f:
                bundle=verified(f);out=f['root']/'SYNTHETIC-report'
                manifest=report.generate(bundle,out)
                self.assertEqual(manifest['outcome'],'VERIFIED_OFFLINE_REPORT')
                with (out/'groups.csv').open(newline='') as stream:groups=list(csv.DictReader(stream))
                with (out/'repeats.csv').open(newline='') as stream:rows=list(csv.DictReader(stream))
                with (out/'repeat-comparisons.csv').open(newline='') as stream:pairs=list(csv.DictReader(stream))
                self.assertEqual((len(groups),len(rows),len(pairs)),(12,24,12))
                self.assertTrue(all(g['samples']=='192' for g in groups))
                self.assertEqual(len({g['trial_variant'] for g in groups}),3)
                self.assertEqual(sum(g['arm']=='reference' for g in groups),6)
                for name,digest in manifest['output_sha256'].items():self.assertEqual(report.digest(out/name),digest)
                from PIL import Image
                for name in ('cadence.png','phase-medians.png'):
                    with Image.open(out/name) as image:self.assertGreaterEqual(image.width,2000)
                text=(out/'REPORT.md').read_text(encoding='utf-8')
                self.assertIn('2/6 candidate groups have slower pooled P50',text)
                self.assertIn('optical refresh',text)
                self.assertEqual((out/'trace-counters.csv').exists(),profile=='trace')
                if profile=='trace':self.assertIn('different camera states',text)
                with self.assertRaises(FileExistsError):report.generate(bundle,out)

    def test_invalid_analysis_and_bound_bytes_rejected(self):
        for mutation in ('outcome','results','uart','package','summary','native-binding','installation'):
            with synthetic('fixed') as f:
                a=f['analysis_data']
                if mutation=='outcome':a['outcome']='RUNNING'
                elif mutation=='results':
                    with (f['capture']/'results.json').open('a') as stream:stream.write('\n')
                elif mutation=='uart':
                    with (f['capture']/'uart.jsonl').open('a') as stream:stream.write('\n')
                elif mutation=='package':a['package']={**a['package'],'image_sha256':'0'*64}
                elif mutation=='summary':a['groups'][0]['average_fps']+=1
                elif mutation=='native-binding':a['native_oracles']={**a['native_oracles'],'sha256':'0'*64}
                elif mutation=='installation':a['installation']={**a['installation'],'sha256':'0'*64}
                dump(f['analysis'],a)
                with self.assertRaises(ValueError,msg=mutation):verified(f)

    def test_trace_oracle_bound_to_actual_closed_capture(self):
        with synthetic('trace') as f:
            f['native']['capture_results_sha256']='0'*64
            with self.assertRaisesRegex(ValueError,'trace oracle'):verified(f)

    def test_repeat_signs_and_resource_scope(self):
        with synthetic('fixed') as f:
            rows=report.repeats(verified(f));pairs=report.repeat_pairs(rows)
            self.assertEqual(sum(p['p50_reduction_percent']<0 for p in pairs),4)
            self.assertTrue(all(r['external_commands']==0 and r['post_worker_stack_hwm_bytes']>0 for r in rows))
            self.assertTrue(all(r['final_App_steps']==126*r['bench_steps'] for r in rows))

    def test_input_mutation_during_report_refuses_complete_manifest(self):
        with synthetic('fixed') as f:
            bundle=verified(f);out=f['root']/'SYNTHETIC-incomplete'
            with (f['capture']/'results.json').open('a') as stream:stream.write('\n')
            with patch.object(report,'plots'):
                with self.assertRaisesRegex(ValueError,'input changed'):report.generate(bundle,out)
            self.assertFalse((out/'report-manifest.json').exists())


if __name__=='__main__':
    print('SYNTHETIC TEMPORARY TESTS ONLY: old samples adapted; package/install/native validators replaced, raw/cohort replay real; no UART.',flush=True)
    unittest.main(verbosity=2)
