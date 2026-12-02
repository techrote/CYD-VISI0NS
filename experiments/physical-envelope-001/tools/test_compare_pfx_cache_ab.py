import contextlib
import hashlib
import io
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import compare_pfx_cache_ab as ab


IDENTITY = ('IDENTITY,model=ESP32-D0WD-V3,revision=3,cores=2,cpu_mhz=240,'
            'flash_bytes=4194304,flash_hz=40000000,opt=O3')
PARAMS = {'phase': 0, 'speed': 8, 'hue': 128, 'scale_q8': 512,
          'layers': 1, 'blend': 1, 'detail': 1}
TRANSPORT = {'transfer': 'stream', 'rows': 16, 'pipe': 1}


def write_run(directory, firmware_sha, interval_us=50000, transport=TRANSPORT,
              params=PARAMS, identity=IDENTITY):
    directory.mkdir()
    (directory / 'snapshots').mkdir()
    source = (ab.EXPECTED_BASELINE_SOURCE if firmware_sha == ab.EXPECTED_BASELINE
              else ab.EXPECTED_CANDIDATE_SOURCE)
    provenance = f'PROVENANCE,source_digest={source},sketch_md5=deadbeef'
    raw = b'UART capture fixture\x00\x01'
    raw_sha = hashlib.sha256(raw).hexdigest()
    (directory / 'serial-rx.bin').write_bytes(raw)
    result = {
        **params, 'frames': 120, 'interval_p95_us': interval_us,
        'render_p95_us': interval_us - 2000, 'frame_hash': '1234abcd',
        'heap_free': 230000, 'heap_largest': 110000,
        'heap_min_free': 160000, 'heap_integrity': 1,
    }
    rgb = b'RGB565 fixture\x00\x01'
    png = b'PNG fixture\x89\x00'
    rgb_name = 'fixture.rgb565le'
    png_name = 'fixture.png'
    (directory / 'snapshots' / rgb_name).write_bytes(rgb)
    (directory / 'snapshots' / png_name).write_bytes(png)
    snapshot = {
        'scene': 'pfx', 'params': params, 'frame': 17, 'stage': 'before',
        'fnv32': 'aabbccdd', 'rgb565le_sha256': hashlib.sha256(rgb).hexdigest(),
        'png_sha256': hashlib.sha256(png).hexdigest(), 'rgb565le': rgb_name,
        'png': png_name, 'firmware_sha256': firmware_sha, 'identity': identity,
        'provenance': provenance,
    }
    (directory / 'snapshots' / 'fixture.json').write_text(
        json.dumps(snapshot), encoding='utf-8')
    receipt = {
        'status': 'complete', 'firmware_sha256': firmware_sha,
        'identity': identity, 'provenance': provenance,
        'serial_rx_sha256': raw_sha, 'serial_rx_bytes': len(raw),
        'completed_snapshots': 1,
    }
    (directory / 'receipt.json').write_text(json.dumps(receipt), encoding='utf-8')
    (directory / 'summary.json').write_text(json.dumps({
        'identity': identity,
        'firmware_sha256': firmware_sha,
        'source_provenance': provenance,
        'transport': transport,
        'results': [result],
        'snapshot_count': 1,
        'serial_rx_sha256': raw_sha,
        'serial_rx_bytes': len(raw),
        'snapshots': [snapshot],
    }), encoding='utf-8')


class PfxCacheAbTests(unittest.TestCase):
    def test_identity_includes_optimization_label_and_clock(self):
        self.assertEqual(ab.parse_identity(IDENTITY), ab.parse_identity(IDENTITY))
        self.assertNotEqual(ab.parse_identity(IDENTITY),
                            ab.parse_identity(IDENTITY.replace('opt=O3', 'opt=O2')))
        self.assertNotEqual(ab.parse_identity(IDENTITY),
                            ab.parse_identity(IDENTITY.replace('cpu_mhz=240', 'cpu_mhz=160')))

    def test_summary_aggregates_timing_heap_and_hash(self):
        row = {'interval_p95_us': 50000, 'render_p95_us': 48000,
               'frame_hash': '1234abcd', 'heap_free': 230000,
               'heap_largest': 110000, 'heap_min_free': 160000,
               'heap_integrity': 1}
        result = ab.summarize([row, {**row, 'interval_p95_us': 49000}])
        self.assertEqual(result['interval_p95_max_us'], 50000)
        self.assertEqual(result['interval_p95_min_us'], 49000)
        self.assertTrue(result['heap_integrity_all'])
        self.assertEqual(result['frame_hashes'], ['1234abcd'])

    def test_cli_writes_matched_report_and_rejects_transport_mismatch(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            baseline, candidate = root / 'baseline', root / 'candidate'
            write_run(baseline, ab.EXPECTED_BASELINE, 50000)
            write_run(candidate, ab.EXPECTED_CANDIDATE, 48000)
            output = root / 'report'
            args = ['compare_pfx_cache_ab.py', '--baseline', str(baseline),
                    '--candidate', str(candidate), '--output', str(output)]
            with patch('sys.argv', args), contextlib.redirect_stdout(io.StringIO()):
                ab.main()
            report = json.loads((output / 'summary.json').read_text(encoding='utf-8'))
            self.assertTrue(report['all_frame_hashes_match'])
            self.assertTrue(report['all_heap_checks_pass'])
            self.assertEqual(report['results'][0]['interval_p95_delta_us'], -2000)
            self.assertTrue(report['results'][0]['snapshots']['17']['match'])
            report_text = (output / 'README.md').read_text(encoding='utf-8')
            self.assertIn('Free heap B→C', report_text)
            self.assertIn('## Interpretation', report_text)

            wrong_transport = root / 'wrong-transport'
            write_run(wrong_transport, ab.EXPECTED_CANDIDATE,
                      transport={'transfer': 'stream', 'rows': 8, 'pipe': 1})
            args = ['compare_pfx_cache_ab.py', '--baseline', str(baseline),
                    '--candidate', str(wrong_transport), '--output', str(root / 'reject')]
            with patch('sys.argv', args), self.assertRaisesRegex(SystemExit, 'transport settings differ'):
                ab.main()

    def test_rejects_cross_assigned_transport_even_when_transport_sets_match(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            params_a = PARAMS
            params_b = {**PARAMS, 'layers': 2, 'detail': 2}
            base_a, base_b = root / 'base-a', root / 'base-b'
            cand_a, cand_b = root / 'candidate-a', root / 'candidate-b'
            stream16 = {'transfer': 'stream', 'rows': 16, 'pipe': 1}
            stream8 = {'transfer': 'stream', 'rows': 8, 'pipe': 0}
            write_run(base_a, ab.EXPECTED_BASELINE, transport=stream16, params=params_a)
            write_run(base_b, ab.EXPECTED_BASELINE, transport=stream8, params=params_b)
            write_run(cand_a, ab.EXPECTED_CANDIDATE, transport=stream8, params=params_a)
            write_run(cand_b, ab.EXPECTED_CANDIDATE, transport=stream16, params=params_b)
            args = ['compare_pfx_cache_ab.py', '--baseline', str(base_a),
                    '--baseline', str(base_b), '--candidate', str(cand_a),
                    '--candidate', str(cand_b), '--output', str(root / 'reject')]
            with patch('sys.argv', args), self.assertRaisesRegex(SystemExit, 'parameter tuples differ'):
                ab.main()

    def test_rejects_cross_profile_identity(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            baseline, candidate = root / 'baseline', root / 'candidate'
            write_run(baseline, ab.EXPECTED_BASELINE)
            write_run(candidate, ab.EXPECTED_CANDIDATE,
                      identity=IDENTITY.replace('opt=O3', 'opt=O2'))
            args = ['compare_pfx_cache_ab.py', '--baseline', str(baseline),
                    '--candidate', str(candidate), '--output', str(root / 'reject'),
                    '--allow-unexpected-digests']
            with patch('sys.argv', args), self.assertRaisesRegex(SystemExit, 'board identities differ'):
                ab.main()

    def test_rejects_corrupt_raw_and_snapshot_payloads(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            baseline, candidate = root / 'baseline', root / 'candidate'
            write_run(baseline, ab.EXPECTED_BASELINE)
            write_run(candidate, ab.EXPECTED_CANDIDATE)
            (candidate / 'serial-rx.bin').write_bytes(b'corrupted')
            args = ['compare_pfx_cache_ab.py', '--baseline', str(baseline),
                    '--candidate', str(candidate), '--output', str(root / 'reject')]
            with patch('sys.argv', args), self.assertRaisesRegex(SystemExit, 'raw UART SHA-256'):
                ab.main()

            (candidate / 'serial-rx.bin').write_bytes(b'UART capture fixture\x00\x01')
            (candidate / 'snapshots' / 'fixture.rgb565le').write_bytes(b'corrupted')
            with patch('sys.argv', args), self.assertRaisesRegex(SystemExit, 'rgb565le snapshot SHA-256'):
                ab.main()


if __name__ == '__main__':
    unittest.main()
