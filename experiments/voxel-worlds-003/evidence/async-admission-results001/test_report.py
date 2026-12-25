"""Temporary SYNTHETIC fixtures only. Imports fake Link; never opens serial."""
from copy import deepcopy
import json
from pathlib import Path
import tempfile
import unittest
import report

rig=report.rig
fixture=rig.base.load('admission_report_synthetic_fixture',report.RIG/'test_rig.py')
PACKAGE=fixture.PACKAGE
INSTALL={'scope':'SYNTHETIC installation fixture'}

def series(root,counts=(1,3,10),mode='pass'):
    captures=[];analyses=[];prior=None
    for count in counts:
        folder=root/f'SYNTHETIC-stage-{count}';folder.mkdir()
        fixture.controller(folder,mode=mode,count=count,prior=prior,start_paused=count>1)
        capture=folder/'capture';analysis=folder/'SYNTHETIC-analysis.json'
        rig.atomic_json(analysis,report.strict.analyze(capture,PACKAGE,INSTALL))
        captures.append(capture);analyses.append(analysis)
        if count!=counts[-1]:prior=report.controller.prior_pass(capture,PACKAGE,INSTALL,3 if count==1 else 10)
    return captures,analyses

class Tests(unittest.TestCase):
    def test_complete_series_exact_rows_report_and_hashes(self):
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-admission-report-') as folder:
            root=Path(folder);captures,analyses=series(root)
            stages,inputs=report.verify(captures,analyses,PACKAGE,INSTALL)
            result=report.write_report(stages,inputs,PACKAGE,INSTALL,root/'SYNTHETIC-report',label='SYNTHETIC OFFLINE ONLY')
            self.assertEqual(result,dict(positive_probes=14,total_probes=14,phase_rows=126,settled_rows=14))
            manifest=json.loads((root/'SYNTHETIC-report/manifest.json').read_text())
            self.assertEqual(manifest['label'],'SYNTHETIC OFFLINE ONLY')
            for file in manifest['input_files']+manifest['output_files']+manifest['helper_files']:
                self.assertEqual(report.observed(file['path']),file)
            text=(root/'SYNTHETIC-report/REPORT.md').read_text(encoding='utf-8')
            self.assertIn('not camera-time continuity',text);self.assertIn('does not qualify',text)
            self.assertEqual(text.count('### Stage '),14)
            self.assertGreater((root/'SYNTHETIC-report/phase-memory.png').stat().st_size,10000)

    def test_saved_analysis_mutation_rejected(self):
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-report-analysis-') as folder:
            captures,analyses=series(Path(folder),(1,));saved=json.loads(analyses[0].read_text())
            saved['positive_probes']=99;rig.atomic_json(analyses[0],saved)
            with self.assertRaisesRegex(ValueError,'strict analysis'):report.verify(captures,analyses,PACKAGE,INSTALL)

    def test_progression_binding_and_outcome_not_trusted(self):
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-report-prior-') as folder:
            captures,analyses=series(Path(folder),(1,3));data=json.loads((captures[1]/'results.json').read_text())
            data['prior_pass']['sha256']='0'*64;rig.atomic_json(captures[1]/'results.json',data)
            rig.atomic_json(analyses[1],report.strict.analyze(captures[1],PACKAGE,INSTALL))
            with self.assertRaisesRegex(ValueError,'prior progression'):report.verify(captures,analyses,PACKAGE,INSTALL)
            data['outcome']='RUNNING';rig.atomic_json(captures[1]/'results.json',data)
            with self.assertRaisesRegex(ValueError,'terminal'):report.verify(captures,analyses,PACKAGE,INSTALL)

    def test_raw_change_and_grouping_reject(self):
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-report-raw-') as folder:
            captures,analyses=series(Path(folder),(1,3))
            with self.assertRaisesRegex(ValueError,'progression'):report.verify(captures[::-1],analyses[::-1],PACKAGE,INSTALL)
            with (captures[0]/'uart.jsonl').open('a') as stream:stream.write('\n')
            with self.assertRaisesRegex(ValueError,'raw UART bytes'):report.verify(captures,analyses,PACKAGE,INSTALL)

    def test_negative_closure_reported_without_fake_phases(self):
        with tempfile.TemporaryDirectory(prefix='SYNTHETIC-report-negative-') as folder:
            root=Path(folder);captures,analyses=series(root,(1,),mode='back')
            stages,inputs=report.verify(captures,analyses,PACKAGE,INSTALL)
            result=report.write_report(stages,inputs,PACKAGE,INSTALL,root/'SYNTHETIC-negative-report',label='SYNTHETIC OFFLINE ONLY')
            self.assertEqual((result['positive_probes'],result['total_probes'],result['settled_rows']),(0,1,0))
            self.assertLess(result['phase_rows'],9)
            self.assertEqual(stages[0]['checked']['outcome'],'NEGATIVE_CLOSED')

if __name__=='__main__':
    print('SYNTHETIC OFFLINE ONLY: fake Link/resources; temporary files; no serial object.',flush=True)
    unittest.main(verbosity=2)
