"""Offline report integrity regressions using the retained physical smokecheck."""
import copy
import json
from pathlib import Path
import shutil
import tempfile
import unittest

from richer_report import ROOT, aggregate, verify_capture

SOURCE = ROOT / 'evidence' / 'richer-effects-001' / 'physical-smokecheck-001'


@unittest.skipUnless(SOURCE.is_dir(), 'retained physical smokecheck is required')
class ReportTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.capture = Path(self.temp.name) / 'capture'
        shutil.copytree(SOURCE, self.capture)
        receipt = json.loads((self.capture / 'receipt.json').read_text(encoding='utf-8'))
        image = Path(self.temp.name) / 'app.bin'
        shutil.copyfile(Path(receipt['firmware_path']), image)
        receipt['firmware_path'] = str(image)
        (self.capture / 'receipt.json').write_text(json.dumps(receipt), encoding='utf-8')

    def tearDown(self):
        self.temp.cleanup()

    def test_valid_smokecheck(self):
        report = verify_capture(self.capture)
        self.assertEqual(report['measurements'], 5)
        self.assertEqual(report['raw_samples'], 150)

    def test_raw_corruption(self):
        path = self.capture / 'serial-rx.bin'
        path.write_bytes(path.read_bytes() + b'corruption\n')
        with self.assertRaisesRegex(ValueError, 'SHA-256'):
            verify_capture(self.capture)

    def test_event_corruption(self):
        path = self.capture / 'events.jsonl'
        text = path.read_text(encoding='utf-8').replace('model=ESP32-D0WD-V3', 'model=ESP32-WRONG', 1)
        path.write_text(text, encoding='utf-8')
        with self.assertRaisesRegex(ValueError, 'event RX'):
            verify_capture(self.capture)

    def test_sample_csv_corruption(self):
        path = self.capture / 'samples.csv'
        lines = path.read_text(encoding='utf-8').splitlines()
        cells = lines[1].split(',')
        cells[-1] = str(int(cells[-1]) + 1)
        lines[1] = ','.join(cells)
        path.write_text('\n'.join(lines) + '\n', encoding='utf-8')
        with self.assertRaisesRegex(ValueError, 'sample CSV'):
            verify_capture(self.capture)

    def test_different_configs_are_separate(self):
        verified = verify_capture(self.capture)
        first = verified['runs'][0]
        modified = copy.deepcopy(first)
        modified['configuration']['firmware_sha256'] = '0' * 64
        combined = aggregate([{'runs': [first, modified]}])
        self.assertEqual(len(combined), 2)
        modified = copy.deepcopy(first)
        modified['configuration']['runtime_renderer_controls']['polar'] = 'sram'
        self.assertEqual(len(aggregate([{'runs': [first, modified]}])), 2)
        modified = copy.deepcopy(first)
        modified['configuration']['kind'] = 'kernel'
        self.assertEqual(len(aggregate([{'runs': [first, modified]}])), 2)


if __name__ == '__main__':
    unittest.main()
