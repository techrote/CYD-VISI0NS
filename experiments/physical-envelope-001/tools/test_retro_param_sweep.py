"""Offline checks for retro_param_sweep; none open a serial port."""
import csv
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

try:
    from retro_param_sweep import (
        Capture, PARAMETER_RANGES, PARAMETER_ORDER, build_configs, parse_assignment,
        parse_benchmark, parse_record, parse_samples, check_preview_seconds, param_tuple, param_tuple_hash,
        sweep_values, write_report,
    )
except ModuleNotFoundError:
    from tools.retro_param_sweep import (
        Capture, PARAMETER_RANGES, PARAMETER_ORDER, build_configs, parse_assignment,
        parse_benchmark, parse_record, parse_samples, check_preview_seconds, param_tuple, param_tuple_hash,
        sweep_values, write_report,
    )


class FakeSerial:
    def __init__(self, identity, provenance, status):
        self.dtr = None
        self.rts = None
        self.port = None
        self.is_open = False
        self.identity = identity
        self.provenance = provenance
        self.status = status
        self.commands = []
        self.pending = []

    def open(self):
        self.is_open = True

    def reset_input_buffer(self):
        pass

    def write(self, raw):
        command = raw.decode('ascii').strip()
        self.commands.append(command)
        if command == 'ID':
            self.pending.extend((self.identity.encode() + b'\n', self.provenance.encode() + b'\n'))
        elif command == 'STOP':
            self.pending.append(b'OK,STOP,idle\n')
        elif command == 'PFX STATUS':
            self.pending.extend((self.status.encode() + b'\n', b'END,PFX\n'))

    def flush(self):
        pass

    def readline(self):
        return self.pending.pop(0) if self.pending else b''

    def close(self):
        self.is_open = False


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

    def test_preview_limit_allows_long_physical_soak(self):
        self.assertEqual(check_preview_seconds(600), 600.0)
        self.assertEqual(check_preview_seconds(3600), 3600.0)
        with self.assertRaises(ValueError):
            check_preview_seconds(3600.1)
        with self.assertRaises(ValueError):
            check_preview_seconds(float('nan'))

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

    def test_before_and_after_snapshots_use_distinct_stages_and_paths(self):
        values = {name: PARAMETER_RANGES[name][0] for name in PARAMETER_ORDER}
        tuple_hash = param_tuple_hash(values)
        context = {
            'scene': 'pfx', 'frame': '17', 'width': '320', 'height': '240',
            'format': 'rgb565', 'source': 'lcd-gram',
            **{name: str(value) for name, value in values.items()}, 'tuple': tuple_hash,
        }
        fnv = 2166136261
        for _ in range(320 * 240 * 2):
            fnv = (fnv * 16777619) & 0xffffffff
        block = [
            'BEGIN,SNAP,' + ','.join(f'{key}={value}' for key, value in context.items()),
            *(f'LCDROW,{row},' + '0000' * 320 for row in range(240)),
            f'SNAP_RESULT,PASS,rows=240,pixels=76800,fnv32={fnv:08x}',
            'END,SNAP',
        ]
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = root / 'firmware.bin'
            image.write_bytes(b'packaged-image')
            capture = Capture(image, 'O3', root / 'capture')
            capture.output.mkdir()
            capture.receipt.update(firmware_sha256='a' * 64,
                                   identity='ESP32-D0WD-V3',
                                   provenance='source_digest=' + 'b' * 64)
            with patch.object(capture, 'transact', return_value=block):
                before = capture.snapshot(0, values, 17, stage='before')
                after = capture.snapshot(0, values, 17, stage='after')
            self.assertEqual(before['stage'], 'before')
            self.assertEqual(after['stage'], 'after')
            self.assertTrue(before['png'].endswith('-before.png'))
            self.assertFalse(after['png'].endswith('-before.png'))
            self.assertTrue((capture.output / 'snapshots' / before['png']).is_file())
            self.assertTrue((capture.output / 'snapshots' / after['png']).is_file())

    def test_target_identity_is_checked_before_stop(self):
        values = {'phase': 0, 'speed': 2, 'hue': 0, 'scale_q8': 256,
                  'layers': 3, 'blend': 1, 'detail': 2}
        tuple_hash = param_tuple_hash(values)
        status = 'PFX_STATUS,active=1,' + ','.join(f'{name}={value}' for name, value in values.items()) + f',tuple={tuple_hash}'
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = root / 'firmware.bin'
            image.write_bytes(b'packaged-image')
            output = root / 'capture'
            import hashlib
            image_md5 = hashlib.md5(image.read_bytes()).hexdigest()
            port = FakeSerial(
                'IDENTITY,model=ESP32-D0WD-V3,cpu_mhz=240,flash_bytes=4194304,opt=O3',
                f'PROVENANCE,source_digest={"a" * 64},sketch_md5={image_md5}',
                status,
            )
            with patch('serial.Serial', return_value=port):
                capture = Capture(image, 'O3', output)
                capture.start()
                self.assertEqual(port.commands, ['ID', 'STOP', 'PFX STATUS'])
                capture.close(leave_live=True)

    def test_wrong_target_receives_only_read_only_identity_query(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = root / 'firmware.bin'
            image.write_bytes(b'packaged-image')
            output = root / 'capture'
            import hashlib
            image_md5 = hashlib.md5(image.read_bytes()).hexdigest()
            port = FakeSerial(
                'IDENTITY,model=ESP32-S3,cpu_mhz=240,flash_bytes=4194304,opt=O3',
                f'PROVENANCE,source_digest={"a" * 64},sketch_md5={image_md5}',
                '',
            )
            with patch('serial.Serial', return_value=port):
                capture = Capture(image, 'O3', output)
                with self.assertRaisesRegex(RuntimeError, 'unexpected target identity'):
                    capture.start()
                self.assertEqual(port.commands, ['ID'])
                capture.close(leave_live=True)


if __name__ == '__main__':
    unittest.main()
