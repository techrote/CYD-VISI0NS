"""Temporary synthetic follow-up report tests; only native validator replaced."""
from contextlib import contextmanager
from copy import deepcopy
import csv
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import report
import test_rig as fixture


def dump(path,value):path.write_text(json.dumps(value,indent=2)+'\n',encoding='utf-8')


@contextmanager
def synthetic():
    with tempfile.TemporaryDirectory(prefix='SYNTHETIC-followup-report-') as directory:
        root=Path(directory);capture=root/'SYNTHETIC-capture';capture.mkdir()
        data,index=fixture.fixture();package=fixture.PACKAGE
        install=report.rig.core.verify_install(fixture.BASE/'install-candidate-001/receipt.json',package)
        oracle=root/'SYNTHETIC-native.json';dump(oracle,{'scope':'SYNTHETIC NATIVE VALIDATOR REPLACEMENT'})
        record=dict(path=str(oracle),sha256=report.digest(oracle))
        data.update(rig_installation=install,native_oracles=record);uart=capture/'uart.jsonl'
        events=[];clock=0;cohorts={c['begin']['request_id']:c for c in data['cohorts']}
        for tx in data['transactions']:
            clock+=1;events.append(dict(t_ns=clock,direction='tx',hex=f"@{tx['request_id']} {tx['command']}\n".encode().hex()))
            if tx['kind']=='timed':
                c=cohorts[tx['request_id']];rows=[c['begin'],*c['samples'],c['end'],*c['post_status'].values()]
            else:rows=list(tx['bundle'].values())
            for row in rows:
                clock+=1;events.append(dict(t_ns=clock,direction='rx',hex=(json.dumps(row)+'\n').encode().hex()))
        uart.write_text(''.join(json.dumps(e)+'\n' for e in events),encoding='ascii')
        data['raw_uart_sha256']=report.digest(uart);dump(capture/'results.json',data)
        analysis=report.strict.audit(data,package,report.rig.raw_uart(uart,'fixed'),index)
        analysis.update(package=package,installation=install,native_oracles=record,
                        results_sha256=report.digest(capture/'results.json'),uart_sha256=report.digest(uart))
        path=root/'SYNTHETIC-analysis.json';dump(path,analysis)
        contexts=[report.context_report(fixture.BASE/name,package) for name in ('fixed-report-001','trace-report-001')]
        with patch.object(report.rig,'native_manifest',return_value=({'profile':'fixed'},index,record)):
            yield dict(root=root,capture=capture,analysis=path,analysis_data=analysis,package=Path(package['path']),contexts=contexts)


def verify(f):return report.verify(f['capture'],f['analysis'],f['package'])


class Reports(unittest.TestCase):
    def test_complete_two_study_report(self):
        with synthetic() as f:
            bundle=verify(f);out=f['root']/'SYNTHETIC-report';m=report.generate(bundle,out,f['contexts'])
            def rows(name):
                with (out/name).open(newline='') as stream:return list(csv.DictReader(stream))
            self.assertEqual((len(rows('groups.csv')),len(rows('repeats.csv')),len(rows('repeat-comparisons.csv'))),(24,48,24))
            self.assertTrue(all(r['samples']=='192' for r in rows('groups.csv')))
            self.assertEqual({(r['study'],r['preset'],r['bench_steps']) for r in rows('comparisons.csv')},
                             {(s,str(p),str(n)) for s in report.rig.STUDIES for p in report.rig.PRESETS for n in report.rig.BENCH_STEPS})
            for r in rows('comparisons.csv'):
                self.assertEqual((r['reference_compute'],r['candidate_compute']),('0','0') if r['study']=='cache-to-math' else ('0','1'))
            self.assertTrue(all(report.digest(out/name)==h for name,h in m['output_sha256'].items()))
            text=(out/'REPORT.md').read_text(encoding='utf-8')
            for phrase in ('48 exact cohort-final','different actual work/endpoints','not multiplied','phase','optical'):self.assertIn(phrase,text)
            from PIL import Image
            for name in ('cadence.png','phase-medians-N1.png'):
                with Image.open(out/name) as image:self.assertGreaterEqual(image.width,2000)
            with self.assertRaises(FileExistsError):report.generate(bundle,out,f['contexts'])

    def test_binding_and_actual_compute_summary_mutations_reject(self):
        for mutation in ('results','uart','outcome','preset','compute'):
            with synthetic() as f:
                a=f['analysis_data']
                if mutation in ('results','uart'):
                    name='results.json' if mutation=='results' else 'uart.jsonl'
                    with (f['capture']/name).open('a') as stream:stream.write('\n')
                elif mutation=='outcome':a['outcome']='RUNNING'
                elif mutation=='preset':a['groups'][0]['preset']=9
                else:a['comparisons'][-1]['candidate_compute']=0
                dump(f['analysis'],a)
                with self.assertRaises(ValueError,msg=mutation):verify(f)

    def test_initial_report_changed_output_rejects(self):
        with synthetic() as f:
            original=f['contexts'][0];directory=f['root']/'SYNTHETIC-context';directory.mkdir()
            path=directory/'REPORT.md';path.write_text('SYNTHETIC')
            source=json.loads((Path(original['directory'])/'report-manifest.json').read_text())
            source['output_sha256']={'REPORT.md':report.digest(path)}
            dump(directory/'report-manifest.json',source)
            report.context_report(directory,fixture.PACKAGE)
            path.write_text('changed')
            with self.assertRaisesRegex(ValueError,'proof changed'):report.context_report(directory,fixture.PACKAGE)

    def test_changed_input_prevents_complete_manifest(self):
        with synthetic() as f:
            bundle=verify(f);out=f['root']/'SYNTHETIC-incomplete'
            with (f['capture']/'results.json').open('a') as stream:stream.write('\n')
            with patch.object(report,'plots'):
                with self.assertRaisesRegex(ValueError,'changed during'):report.generate(bundle,out,f['contexts'])
            self.assertFalse((out/'report-manifest.json').exists())


if __name__=='__main__':
    print('SYNTHETIC TEMPORARY ONLY; adapted timings/endpoint hashes, native validator replaced; real raw/cohort/package/install/context verification; no UART.',flush=True)
    unittest.main(verbosity=2)
