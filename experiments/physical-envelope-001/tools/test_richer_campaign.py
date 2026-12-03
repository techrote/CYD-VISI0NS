"""Offline capture corruption checks; never opens a serial port."""
import unittest
import hashlib
from pathlib import Path
import tempfile
from richer_campaign import validate_smooth, scene_ids, assignments, RICH_RANGES, RichCapture


def fixture(tick=0):
    values = [31000, 33333, 33334, 42000, 31000, 35000, 36000, 45000, 31000, 31000]
    lines = [f'BEGIN,SMOOTH,scene=test,id=3,kind=service,n=10,tick={tick},kernel=2,transfer=stream,rows=16,pipe=1']
    lines += [f'SMOOTH_SAMPLE,index={i},tick={(tick+8+i)&0xffffffff},render_us={v-7},interval_us={v}'
              for i, v in enumerate(values)]
    lines += [f'SMOOTH_RESULT,scene=test,kind=service,frames=10,start_tick={(tick+8)&0xffffffff},end_tick={(tick+17)&0xffffffff},'
              f'p50_us=33333,p95_us=45000,p99_us=45000,max_us=45000,render_p95_us=44993,'
              f'total_us={sum(values)},over30=5,over24=2,max_consecutive_over30=3,drain_us=100,'
              'frame_hash=12345678,heap_before=200000,heap_after=200000,heap_largest=100000,heap_integrity=1,target_fps=30',
              'END,SMOOTH']
    return lines


class EvidenceTests(unittest.TestCase):
    def validate(self, lines, tick=0):
        return validate_smooth(lines, 10, tick, 'service', 3)

    def reject(self, lines):
        with self.assertRaises((ValueError, KeyError)):
            self.validate(lines)

    def test_valid_and_wrap(self):
        summary, samples, context = self.validate(fixture())
        self.assertEqual(summary['p50_us'], 33333)
        self.assertEqual(summary['over30'], 5)
        self.assertFalse(summary['target_p95_pass'])
        self.assertEqual(len(samples), 10)
        self.validate(fixture(0xffffffff), 0xffffffff)

    def test_truncated_marker_and_missing_frame(self):
        self.reject(fixture()[:-1])
        lines = fixture()
        del lines[3]
        self.reject(lines)

    def test_duplicate_and_tick_discontinuity(self):
        lines = fixture()
        lines[3] = lines[2]
        self.reject(lines)
        lines = fixture()
        lines[3] = lines[3].replace('tick=10', 'tick=11')
        self.reject(lines)

    def test_false_reported_statistics(self):
        replacements = [('p50_us=33333', 'p50_us=33334'), ('p95_us=45000', 'p95_us=42000'),
                        ('p99_us=45000', 'p99_us=42000'), ('max_us=45000', 'max_us=42000'),
                        ('render_p95_us=44993', 'render_p95_us=44992'), ('over30=5', 'over30=4'),
                        ('over24=2', 'over24=1'), ('max_consecutive_over30=3', 'max_consecutive_over30=2'),
                        ('total_us=347667', 'total_us=350000')]
        for old, new in replacements:
            lines = fixture()
            if old.startswith('total_us='):
                old = next(cell for cell in lines[-2].split(',') if cell.startswith('total_us='))
            lines[-2] = lines[-2].replace(old, new)
            with self.subTest(field=old):
                self.reject(lines)

    def test_context_corruption(self):
        for old, new in [('id=3', 'id=4'), ('n=10', 'n=11'), ('kind=service', 'kind=kernel')]:
            lines = fixture()
            lines[0] = lines[0].replace(old, new)
            self.reject(lines)

    def test_heap_duplicate_summary_duplicate_field(self):
        lines = fixture()
        lines[-2] = lines[-2].replace('heap_integrity=1', 'heap_integrity=0')
        self.reject(lines)
        lines = fixture()
        lines.insert(-1, lines[-2])
        self.reject(lines)
        lines = fixture()
        lines[-2] += ',p50_us=33333'
        self.reject(lines)

    def test_error_and_impossible_duration(self):
        lines = fixture()
        lines.insert(1, 'ERROR,SMOOTH,render_failure')
        self.reject(lines)
        lines = fixture()
        lines[1] = lines[1].replace('render_us=30993', 'render_us=31001')
        self.reject(lines)

    def test_per_target_classification(self):
        lines = fixture()
        lines[-2] = lines[-2].replace('target_fps=30', 'target_fps=16')
        lines[0] = lines[0].replace('id=3', 'id=60')
        result, _, _ = validate_smooth(lines, 10, 0, 'service', 60)
        self.assertTrue(result['target_p99_pass'])
        self.assertEqual(result['over_target'], 0)

    def test_scene_and_parameter_ranges(self):
        self.assertEqual(scene_ids('all'), list(range(114)))
        self.assertEqual(scene_ids('new'), list(range(36)))
        self.assertEqual(scene_ids('claude'), list(range(36, 114)))
        self.assertEqual(scene_ids('derivatives'), list(range(108, 114)))
        self.assertEqual(scene_ids('pfx'), ['pfx'])
        self.assertEqual(scene_ids('0,113'), [0, 113])
        for bad in ('114', '-1', '0,0'):
            with self.assertRaises(ValueError):
                scene_ids(bad)
        with self.assertRaises(ValueError):
            assignments(['quality=2'], RICH_RANGES)
        with self.assertRaises(ValueError):
            assignments(['hue=1', 'hue=2'], RICH_RANGES)

    def test_identity_guard_precedes_controls(self):
        with tempfile.TemporaryDirectory() as temporary:
            image = Path(temporary) / 'app.bin'
            image.write_bytes(b'identity fixture')
            for mac, image_hash, accepted in [
                    ('b8:bb:11:82:b2:24', hashlib.md5(image.read_bytes()).hexdigest(), True),
                    ('00:00:00:00:00:00', hashlib.md5(image.read_bytes()).hexdigest(), False),
                    ('b8:bb:11:82:b2:24', '0' * 32, False)]:
                capture = RichCapture(image, 'O3', Path(temporary) / 'capture')
                commands = []
                capture.send = commands.append
                records = {
                    'IDENTITY,': 'IDENTITY,model=ESP32-D0WD-V3,cpu_mhz=240,flash_bytes=4194304,write_hz=40000000,opt=O3',
                    'PROVENANCE,': f'PROVENANCE,sketch_md5={image_hash}',
                    'RICHER_ID,': f'RICHER_ID,mission=RICHER-EFFECTS-001,mac={mac},scenes=114',
                }
                capture.until_pending = lambda prefix, timeout: records[prefix]
                if accepted:
                    capture.check_id()
                else:
                    with self.assertRaises(ValueError):
                        capture.check_id()
                self.assertEqual(commands, ['ID'])
                self.assertFalse(capture.safe_to_control)


if __name__ == '__main__':
    unittest.main()
