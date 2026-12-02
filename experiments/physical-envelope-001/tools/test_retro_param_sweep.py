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
        sweep_values, write_report, read_live_status, write_live_update_report, run_live_updates,
    )
except ModuleNotFoundError:
    from tools.retro_param_sweep import (
        Capture, PARAMETER_RANGES, PARAMETER_ORDER, build_configs, parse_assignment,
        parse_benchmark, parse_record, parse_samples, check_preview_seconds, param_tuple, param_tuple_hash,
        sweep_values, write_report, read_live_status, write_live_update_report, run_live_updates,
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


class FakeLiveSerial(FakeSerial):
    def __init__(self, image_md5):
        super().__init__(
            'IDENTITY,model=ESP32-D0WD-V3,revision=3,cores=2,cpu_mhz=240,flash_bytes=4194304,opt=O3',
            f'PROVENANCE,source_digest={"a" * 64},sketch_md5={image_md5}',
            '',
        )
        self.params = {'phase': 0, 'speed': 8, 'hue': 128, 'scale_q8': 512,
                       'layers': 2, 'blend': 1, 'detail': 1}
        self.active = True
        self.tick = 100

    def status_line(self):
        return ('PFX_STATUS,active=' + str(int(self.active)) + f',tick={self.tick},' +
                ','.join(f'{name}={self.params[name]}' for name in PARAMETER_ORDER) +
                f',tuple={param_tuple_hash(self.params)}')

    def write(self, raw):
        command = raw.decode('ascii').strip()
        self.commands.append(command)
        if command == 'ID':
            self.pending.extend((self.identity.encode() + b'\n', self.provenance.encode() + b'\n'))
        elif command == 'PFX STATUS':
            if self.active:
                self.tick += 1
            self.pending.extend((self.status_line().encode() + b'\n', b'END,PFX\n'))
        elif command in ('XFER', 'ROWS', 'PIPE'):
            name = command
            fields = 'transfer=stream,rows=16,pipe=1,pipe_effective=1'
            self.pending.extend((f'OK,{name},{fields}\n'.encode(), f'END,{name}\n'.encode()))
        elif command.startswith('PFX SET '):
            _, _, name, raw_value = command.split()
            value = int(raw_value)
            self.params[name] = value
            fields = ','.join(f'{key}={self.params[key]}' for key in PARAMETER_ORDER)
            self.pending.extend((f'OK,PFX_SET,name={name},value={value},{fields},tuple={param_tuple_hash(self.params)}\n'.encode(),
                                 b'END,PFX\n'))
        elif command == 'PFX START':
            self.active = True
            self.tick = 0
            self.pending.extend((f'OK,PFX_START,active=1,tick=0,tuple={param_tuple_hash(self.params)}\n'.encode(),
                                 b'END,PFX\n'))
        elif command == 'PFX STOP':
            self.active = False
            self.pending.extend((f'OK,PFX_STOP,active=0,tick={self.tick},tuple={param_tuple_hash(self.params)}\n'.encode(),
                                 b'END,PFX\n'))
        elif command == 'STOP':
            self.active = False
            self.pending.append(b'OK,STOP,idle\n')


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

    def test_live_update_preflight_does_not_stop_existing_renderer(self):
        values = {'phase': 0, 'speed': 2, 'hue': 32, 'scale_q8': 256,
                  'layers': 3, 'blend': 1, 'detail': 2}
        tuple_hash = param_tuple_hash(values)
        status = ('PFX_STATUS,active=1,tick=2048,' +
                  ','.join(f'{name}={value}' for name, value in values.items()) +
                  f',tuple={tuple_hash}')
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = root / 'firmware.bin'
            image.write_bytes(b'packaged-image')
            import hashlib
            image_md5 = hashlib.md5(image.read_bytes()).hexdigest()
            port = FakeSerial(
                'IDENTITY,model=ESP32-D0WD-V3,cpu_mhz=240,flash_bytes=4194304,opt=O3',
                f'PROVENANCE,source_digest={"a" * 64},sketch_md5={image_md5}', status,
            )
            with patch('serial.Serial', return_value=port):
                capture = Capture(image, 'O3', root / 'live')
                capture.start(preserve_live=True)
                fields, line = read_live_status(capture)
                self.assertEqual(fields['active'], '1')
                self.assertEqual(fields['tick'], 2048)
                self.assertEqual(fields['values'], values)
                self.assertIn(tuple_hash, line)
                self.assertEqual(port.commands, ['ID', 'PFX STATUS', 'PFX STATUS'])
                capture.close(leave_live=True)

    def test_unverified_target_is_not_sent_shutdown_commands(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = root / 'firmware.bin'
            image.write_bytes(b'packaged-image')
            import hashlib
            image_md5 = hashlib.md5(image.read_bytes()).hexdigest()
            port = FakeSerial(
                'IDENTITY,model=ESP32-S3,cpu_mhz=240,flash_bytes=4194304,opt=O3',
                f'PROVENANCE,source_digest={"a" * 64},sketch_md5={image_md5}', '',
            )
            with patch('serial.Serial', return_value=port):
                capture = Capture(image, 'O3', root / 'wrong')
                with self.assertRaisesRegex(RuntimeError, 'unexpected target identity'):
                    capture.start()
                capture.close(leave_live=False)
                self.assertEqual(port.commands, ['ID'])

    def test_live_update_report_preserves_final_gram_capture(self):
        snapshot = {'fnv32': 'f860b1b5', 'png': 'final.png',
                    'context': {'tuple': 'c97589a5'}}
        receipt = {
            'firmware_sha256': 'a' * 64,
            'provenance': 'source_digest=' + 'b' * 64,
            'transport_readback': {'transfer': 'stream', 'rows': 16, 'pipe': 1},
            'initial_pfx_status': 'PFX_STATUS,active=1,tuple=c97589a5',
            'live_updates': [{
                'name': 'hue', 'value': 128,
                'before': {'tuple': 'c97589a5'},
                'after': {'active': '1', 'tick': 9, 'tuple': 'c97589a5'},
                'settle_tick_delta': 8,
            }],
            'final_snapshot': snapshot,
            'serial_rx_sha256': 'c' * 64,
            'serial_rx_bytes': 123,
        }
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            write_live_update_report(output, receipt)
            data = json.loads((output / 'live-updates.json').read_text(encoding='utf-8'))
            readme = (output / 'README.md').read_text(encoding='utf-8')
            self.assertEqual(data['final_snapshot']['fnv32'], 'f860b1b5')
            self.assertIn('hue=128', readme)
            self.assertIn('f860b1b5', readme)
            self.assertIn('snapshots/final.png', readme)

    def test_live_update_campaign_applies_changes_without_stop(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = root / 'firmware.bin'
            image.write_bytes(b'packaged-image')
            import hashlib
            port = FakeLiveSerial(hashlib.md5(image.read_bytes()).hexdigest())
            args = type('Args', (), {
                'firmware': image, 'profile': 'O3', 'output': root / 'live',
                'sweep': [], 'set': ['hue=0', 'speed=4'], 'snapshot_before': False,
                'snapshot': False, 'snapshot_final': False, 'preview_seconds': 0.0,
                'snapshot_tick': 17, 'leave_live': True,
            })()
            with patch('serial.Serial', return_value=port):
                run_live_updates(args)
            receipt = json.loads((root / 'live' / 'receipt.json').read_text(encoding='utf-8'))
            self.assertEqual(receipt['status'], 'complete')
            self.assertEqual(receipt['completed_updates'], 2)
            self.assertEqual(receipt['end_state'], 'live_pfx')
            self.assertTrue(all(update['after']['active'] == '1' for update in receipt['live_updates']))
            self.assertTrue(all(update['set_round_trip_ms'] >= 0 for update in receipt['live_updates']))
            self.assertNotIn('STOP', port.commands)
            self.assertNotIn('PFX STOP', port.commands)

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
