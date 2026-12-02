"""Offline checks for retro_param_sweep; none open a serial port."""
import csv
import json
from pathlib import Path
import tempfile
import unittest

try:
    from retro_param_sweep import (
        PARAMETER_RANGES, PARAMETER_ORDER, build_configs, parse_assignment,
        parse_benchmark, parse_record, parse_samples, param_tuple, param_tuple_hash,
        sweep_values, write_report,
    )
except ModuleNotFoundError:
    from tools.retro_param_sweep import (
        PARAMETER_RANGES, PARAMETER_ORDER, build_configs, parse_assignment,
        parse_benchmark, parse_record, parse_samples, param_tuple, param_tuple_hash,
        sweep_values, write_report,
    )


class ParameterSweepTests(unittest.TestCase):
    def test_parameter_assignment_bounds(self):
        self.assertEqual(parse_assignment('scale_q8=256'), ('scale_q8', 256))
        with self.assertRaises(ValueError):
            parse_assignment('scale_q8=63')
        with self.assertRaises(ValueError):
            parse_assignment('unknown=1')

    def test_inclusive_positive_and_negative_sweeps(self):
        self.assertEqual(sweep_values('hue=0:8:4'), ('hue', [0, 4, 8]))
        self.assertEqual(sweep_values('phase=9:3:-3'), ('phase', [9, 6, 3]))
        with self.assertRaises(ValueError):
            sweep_values('hue=0:8:-1')

    def test_cartesian_configurations_are_bounded(self):
        baseline = {name: low for name, (low, _) in PARAMETER_RANGES.items()}
        configs = build_configs(baseline, ['speed=2'], ['hue=0:2:1', 'layers=1:2:1'], 6)
        self.assertEqual(len(configs), 6)
        self.assertEqual(configs[0]['speed'], 2)
        self.assertEqual(configs[-1]['hue'], 2)
        self.assertEqual(configs[-1]['layers'], 2)
        with self.assertRaises(ValueError):
            build_configs(baseline, ['speed=2'], ['speed=0:2:1'], 10)
        with self.assertRaises(ValueError):
            build_configs(baseline, [], ['hue=0:10:1'], 10)

    def test_result_record_and_canonical_tuple(self):
        fields = parse_record('PFX_STATUS,active=1,phase=4,speed=2', 'PFX_STATUS')
        self.assertEqual(fields, {'active': '1', 'phase': '4', 'speed': '2'})
        values = {name: PARAMETER_RANGES[name][0] for name in PARAMETER_ORDER}
        self.assertEqual(param_tuple(values), 'phase=0;speed=0;hue=0;scale_q8=64;layers=1;blend=0;detail=1')
        self.assertEqual(param_tuple_hash(values), 'b73d08ed')

    def test_raw_benchmark_sample_records(self):
        tuple_hash = 'b73d08ed'
        records = [
            f'PFX_SAMPLE,index=1,render_us=91,interval_us=97,tuple={tuple_hash}',
            f'PFX_SAMPLE,index=0,render_us=88,interval_us=94,tuple={tuple_hash}',
            'END,PFX',
        ]
        self.assertEqual(parse_samples(records, 2), [
            {'index': 0, 'render_us': 88, 'interval_us': 94, 'tuple': tuple_hash},
            {'index': 1, 'render_us': 91, 'interval_us': 97, 'tuple': tuple_hash},
        ])
        with self.assertRaises(ValueError):
            parse_samples(records[:1], 2)

    def test_benchmark_summary_preserves_hash_and_heap(self):
        values = {name: PARAMETER_RANGES[name][0] for name in PARAMETER_ORDER}
        tuple_hash = param_tuple_hash(values)
        fields = ','.join(f'{name}={values[name]}' for name in PARAMETER_ORDER)
        records = [
            f'PFX_SAMPLE,index=0,render_us=90,interval_us=100,tuple={tuple_hash}',
            f'PFX_SAMPLE,index=1,render_us=91,interval_us=101,tuple={tuple_hash}',
            f'PFX_SAMPLE,index=2,render_us=92,interval_us=102,tuple={tuple_hash}',
            f'PFX_BENCH,frames=3,render_p50_us=91,render_p95_us=92,interval_p50_us=101,interval_p95_us=102,fps_p95_x100=980,frame_tick=5,frame_hash=deadbeef,{fields},tuple={tuple_hash},heap_free=210000,heap_largest=180000,heap_min_free=190000,heap_integrity=1',
            'END,PFX',
        ]
        bench, line, samples = parse_benchmark(records, 3)
        self.assertEqual(bench['frame_hash'], 'deadbeef')
        self.assertEqual(bench['heap_free'], 210000)
        self.assertEqual(bench['heap_integrity'], 1)
        self.assertEqual(bench['tuple'], tuple_hash)
        self.assertIn('frame_hash=deadbeef', line)
        self.assertEqual(len(samples), 3)
        bad_records = list(records)
        bad_records[0] = bad_records[0].replace(tuple_hash, 'deadbeef')
        with self.assertRaises(ValueError):
            parse_benchmark(bad_records, 3)

    def test_report_writes_raw_samples_and_provenance(self):
        values = {name: PARAMETER_RANGES[name][0] for name in PARAMETER_ORDER}
        result = {
            'config_id': 0, 'repeat': 0, **values, 'frames': 3,
            'render_p50_us': 90, 'render_p95_us': 95,
            'interval_p50_us': 100, 'interval_p95_us': 105,
            'fps_p95_x100': 952, 'frame_tick': 5, 'frame_hash': 'deadbeef',
            'heap_free': 210000, 'heap_largest': 180000, 'heap_min_free': 190000,
            'heap_integrity': 1, 'target_pass_p95': True,
            'tuple': param_tuple_hash(values),
        }
        sample = {'config_id': 0, 'repeat': 0, 'sample_index': 0, **values,
                  'render_us': 90, 'interval_us': 100, 'tuple': param_tuple_hash(values)}
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            receipt = {'firmware_sha256': 'a' * 64, 'provenance': 'source_digest=' + 'b' * 64,
                       'identity': 'ESP32-D0WD-V3', 'transport': {'transfer': 'stream', 'rows': 16, 'pipe': 1},
                       'serial_rx_sha256': 'c' * 64}
            write_report(output, receipt, [result], [sample], [], 32)
            with (output / 'samples.csv').open(newline='', encoding='utf-8') as stream:
                self.assertEqual(len(list(csv.DictReader(stream))), 1)
            summary = json.loads((output / 'summary.json').read_text(encoding='utf-8'))
            self.assertEqual(summary['raw_sample_count'], 1)
            self.assertEqual(summary['serial_rx_sha256'], 'c' * 64)


if __name__ == '__main__':
    unittest.main()
