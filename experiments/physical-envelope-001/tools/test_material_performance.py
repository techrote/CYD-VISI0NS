"""Synthetic contract tests, not hardware performance evidence."""
import hashlib
import json
from pathlib import Path
import tempfile
import unittest

import capture
import material_report


IDENTITY = ('IDENTITY,model=ESP32-D0WD-V3,revision=3,cores=2,cpu_mhz=240,'
            'flash_bytes=4194304,psram_api_bytes=0,display=ILI9341,rotation=landscape-5,'
            'write_hz=40000000,opt=O3')
PROVENANCE = 'PROVENANCE,source_digest=synthetic_test_only'


def timing_lines(selection=('mercury', 'lava', 'led', 'ice'), rows=8, quality='full', base=40000):
    lines = ['BEGIN,MATERIALFRAMES',
             f'MATERIAL_FRAMES_CONTEXT,schema=2,width=320,height=240,rows={rows},mode=2,effects={len(selection)},'
             'samples=40,repetitions=3,warmups=3,timing=prepare|raster|submit_wait|total|completion_interval,'
             'interval_includes_yield=1,output=native_rgb565,pipeline=pingpong,worker=0,'
             f'dma_detail=api_presubmit_reuse_drain,buffer_rows=16,buffers=2,dma_buffer_bytes=20480,quality={quality}',
             'MATERIAL_FRAMES_SELECTION,effects=' + ':'.join(selection)]
    for effect in selection:
        for rep in range(3):
            for tag, value in [('MFT', 500), ('MFP', 10), ('MFR', 300), ('MFW', 190),
                               ('MFQ', 100), ('MFV', 80), ('MFU', 0), ('MFD', 10)]:
                lines.append(f'{tag},{effect},0,0,{rep},40,' + ','.join([str(value)] * 40))
            lines.append(f'MFI,{effect},0,0,{rep},40,' + ','.join(str(base + rep * 40 + i) for i in range(40)))
            tiles = 240 // rows
            lines.append(f'MATERIAL_DMA_COUNTS,{effect},rep={rep},submit_calls={tiles*40},'
                         f'pre_submit_wait_calls={(tiles-1)*40},reuse_wait_calls=0,final_drain_calls=40,wait_calls={tiles*40}')
            lines.append(f'MATERIAL_FRAME_HASH,{effect},rep={rep},tick={56+rep*43},fnv32=12345678')
    lines.extend(['MATERIAL_HEAP,integrity=1,free=148472,largest=110580,min_free=148472,'
                  'free_before=148472,largest_before=110580,loop_stack_min_free_bytes=3000,timing_array_bytes=1440',
                  'END,MATERIALFRAMES'])
    return lines


def save_capture(folder, lines=None, command='MATERIALFRAMES ice mercury lava led', image='a', nonce=0):
    folder.mkdir()
    raw = ('SYNTHETIC_UNIT_TEST_ONLY,run=' + str(nonce) + '\n' + IDENTITY + '\n' + PROVENANCE + '\n'
           + '\n'.join(lines or timing_lines()) + '\n').encode()
    (folder / 'serial-rx.bin').write_bytes(raw)
    receipt = {'status': 'complete', 'completed': [command], 'commands': [command], 'port': 'COM28',
               'serial_rx_sha256': hashlib.sha256(raw).hexdigest(), 'firmware_sha256': image * 64,
               'identity': IDENTITY, 'provenance': PROVENANCE}
    (folder / 'receipt.json').write_text(json.dumps(receipt))
    return folder


class SelectedMaterialContract(unittest.TestCase):
    def test_default_and_selected_grid_at_supported_rows(self):
        for rows in (4, 8, 16):
            capture.validate_material_records('MATERIALFRAMES ICE mercury lava led', timing_lines(rows=rows))
            capture.validate_material_records('MATERIALFRAMES', timing_lines(selection=capture.MATERIAL_NAMES, rows=rows))

    def test_selection_and_quality_are_bound_to_command(self):
        for command in ('MATERIALFRAMES', 'MATERIALFRAMES ice', 'MATERIALFRAMES ice ice',
                        'MATERIALFRAMES unknown', 'MATERIALFRAMES BLOCK2 ice mercury lava led'):
            with self.subTest(command=command), self.assertRaises(RuntimeError):
                capture.validate_material_records(command, timing_lines())
        selection = ('mercury', 'lava', 'ice')
        lines = timing_lines(selection, quality='block2')
        capture.validate_material_records('MATERIALFRAMES BLOCK2 ice mercury lava', lines)
        for command in ('MATERIALFRAMES ice mercury lava', 'MATERIALFRAMES BLOCK2', 'MATERIALFRAMES BLOCK2 led'):
            with self.assertRaises(RuntimeError):
                capture.validate_material_records(command, lines)

    def test_corrupt_detail_counts_and_stack_are_refused(self):
        replacements = [('quality=full', 'quality=block2'), ('rows=8', 'rows=32'),
                        ('dma_buffer_bytes=20480', 'dma_buffer_bytes=10240'),
                        ('reuse_wait_calls=0', 'reuse_wait_calls=1'), ('final_drain_calls=40', 'final_drain_calls=39'),
                        ('submit_calls=1200', 'submit_calls=1199'), ('tick=56', 'tick=55'),
                        ('loop_stack_min_free_bytes=3000', 'loop_stack_min_free_bytes=0')]
        for before, after in replacements:
            with self.subTest(before=before), self.assertRaises(RuntimeError):
                capture.validate_material_records('MATERIALFRAMES ice mercury lava led',
                                                  [line.replace(before, after, 1) for line in timing_lines()])
        for prefix, old, new in [('MFQ,', ',100', ',101'), ('MFR,', ',300', ',800'), ('MFT,', ',500', ',0')]:
            lines = timing_lines()
            index = next(i for i, line in enumerate(lines) if line.startswith(prefix))
            lines[index] = lines[index].replace(old, new, 1)
            with self.assertRaises(RuntimeError):
                capture.validate_material_records('MATERIALFRAMES ice mercury lava led', lines)

    def test_missing_duplicate_and_reordered_records(self):
        original = timing_lines()
        for lines in (original[:3] + original[4:], original[:3] + [original[3]] + original[3:],
                      [line.replace('effects=mercury:lava:led:ice', 'effects=ice:mercury:lava:led') for line in original]):
            with self.assertRaises(RuntimeError):
                capture.validate_material_records('MATERIALFRAMES ice mercury lava led', lines)


class MaterialReportCohorts(unittest.TestCase):
    def test_receipt_commands_identity_and_provenance_must_match_raw_evidence(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            changes = {
                'commands': ['MATERIALFRAMES ice'],
                'completed': ['MATERIALFRAMES ice'],
                'identity': IDENTITY.replace('cpu_mhz=240', 'cpu_mhz=160'),
                'provenance': PROVENANCE + '-changed',
            }
            for field, value in changes.items():
                path = save_capture(root / field)
                receipt_path = path / 'receipt.json'
                receipt = json.loads(receipt_path.read_text())
                receipt[field] = value
                receipt_path.write_text(json.dumps(receipt))
                with self.subTest(field=field), self.assertRaises(ValueError):
                    material_report.read_capture(path)

    def test_missing_or_mixed_raw_identity_is_refused_but_repeated_same_id_is_valid(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for mode in ('missing', 'mixed', 'repeated'):
                path = save_capture(root / mode)
                raw_path, receipt_path = path / 'serial-rx.bin', path / 'receipt.json'
                raw = raw_path.read_bytes()
                if mode == 'missing':
                    raw = raw.replace((IDENTITY + '\n').encode(), b'')
                else:
                    extra = IDENTITY if mode == 'repeated' else IDENTITY.replace('opt=O3', 'opt=O2')
                    raw += (extra + '\n').encode()
                raw_path.write_bytes(raw)
                receipt = json.loads(receipt_path.read_text())
                receipt['serial_rx_sha256'] = hashlib.sha256(raw).hexdigest()
                receipt_path.write_text(json.dumps(receipt))
                if mode == 'repeated':
                    material_report.read_capture(path)
                else:
                    with self.subTest(mode=mode), self.assertRaises(ValueError):
                        material_report.read_capture(path)

    def test_percentiles_gate_and_run_boundaries(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            paths = [save_capture(root / f'r{i}', timing_lines(base=41554+i), nonce=i) for i in range(3)]
            report = material_report.build_report(paths)
            cohort = report['cohorts'][0]
            self.assertEqual(cohort['distinct_captures'], 3)
            self.assertEqual(cohort['repeatability_status'], 'THREE_OR_MORE_CAPTURES')
            first = report['runs'][0]['effects'][0]
            self.assertEqual(first['interval']['median_us'], 41613)
            self.assertEqual(first['interval']['p95_us'], 41667)
            self.assertEqual(first['interval']['p99_us'], 41672)
            self.assertEqual(first['interval']['max_us'], 41673)
            self.assertTrue(first['sampled_p95_gate_pass'])
            self.assertFalse(report['runs'][1]['effects'][0]['sampled_p95_gate_pass'])
            effect = cohort['effects'][0]
            self.assertEqual(effect['interval']['samples'], 360)
            self.assertEqual(effect['interval']['run_median_spread_us'], 2)
            self.assertFalse(effect['all_recorded_runs_p95_gate_pass'])
            material_report.write_report(report, root / 'report')
            self.assertTrue((root / 'report' / 'timings.csv').exists())
            self.assertIn('not optical', (root / 'report' / 'README.md').read_text())

    def test_image_rows_and_quality_never_pool_or_compare(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            normal = save_capture(root / 'normal')
            other_image = save_capture(root / 'image', image='b', nonce=1)
            other_rows = save_capture(root / 'rows', timing_lines(rows=16), nonce=2)
            reduced = save_capture(root / 'reduced', timing_lines(('mercury', 'lava', 'ice'), quality='block2'),
                                   command='MATERIALFRAMES BLOCK2 ice mercury lava', nonce=3)
            report = material_report.build_report([normal, other_image, other_rows, reduced], [normal])
            self.assertEqual(len(report['cohorts']), 4)
            self.assertEqual(len(report['comparisons']), 8)
            self.assertTrue(all(case['rows'] == '8' for case in report['comparisons']))
            self.assertTrue(all(case['same_selection'] for case in report['comparisons']))

    def test_selection_mismatch_is_explicit(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            all_effects = save_capture(root / 'all', timing_lines(selection=capture.MATERIAL_NAMES), command='MATERIALFRAMES')
            selected = save_capture(root / 'selected', image='b', nonce=1)
            report = material_report.build_report([selected], [all_effects])
            self.assertEqual(len(report['comparisons']), 4)
            self.assertTrue(all(not case['same_selection'] for case in report['comparisons']))
            self.assertIn('thermal history', report['comparisons'][0]['caution'])

    def test_corruption_and_duplicate_capture_refusal(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            good = save_capture(root / 'good')
            with self.assertRaises(ValueError):
                material_report.build_report([good, good])
            (good / 'serial-rx.bin').write_bytes((good / 'serial-rx.bin').read_bytes() + b'changed')
            with self.assertRaises(ValueError):
                material_report.read_capture(good)

    def test_baseline_delta_and_clock_identity_gate(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            before = save_capture(root / 'before', timing_lines(base=42000))
            after = save_capture(root / 'after', timing_lines(base=40000), image='b', nonce=1)
            report = material_report.build_report([after], [before])
            self.assertEqual(report['comparisons'][0]['metrics']['interval']['p95_us']['delta_us'], -2000)
            receipt_path = after / 'receipt.json'
            receipt = json.loads(receipt_path.read_text())
            receipt['identity'] = receipt['identity'].replace('write_hz=40000000', 'write_hz=60000000')
            raw_path = after / 'serial-rx.bin'
            raw = raw_path.read_bytes().replace(b'write_hz=40000000', b'write_hz=60000000')
            raw_path.write_bytes(raw)
            receipt['serial_rx_sha256'] = hashlib.sha256(raw).hexdigest()
            receipt_path.write_text(json.dumps(receipt))
            unqualified, _ = material_report.read_capture(after)
            self.assertFalse(unqualified['effects'][0]['sampled_p95_gate_pass'])


class Block2SnapshotContract(unittest.TestCase):
    def test_explicit_snapshot_quality_and_canonical_separation(self):
        raw = bytes(153600)
        hash_value = 2166136261
        for byte in raw:
            hash_value = ((hash_value ^ byte) * 16777619) & 0xffffffff
        lines = ['BEGIN,SNAPBLOCK2,scene=ice,frame=17,width=320,height=240,format=rgb565,source=lcd-gram,quality=block2']
        lines += [f'LCDROW,{row},' + '0000' * 320 for row in range(240)]
        lines += [f'SNAPBLOCK2_RESULT,PASS,rows=240,pixels=76800,fnv32={hash_value:08x}', 'END,SNAPBLOCK2']
        fields, observed = capture.validate_snapshot_records('SNAPBLOCK2 ice 17', lines)
        self.assertEqual(observed, raw)
        self.assertEqual(fields['quality'], 'block2')
        with self.assertRaises(RuntimeError):
            capture.validate_snapshot_records('SNAP ice 17', lines)
        with self.assertRaises(RuntimeError):
            capture.validate_snapshot_records('SNAPBLOCK2 ice 17', [line.replace('quality=block2', 'quality=full') for line in lines])


if __name__ == '__main__':
    unittest.main()
