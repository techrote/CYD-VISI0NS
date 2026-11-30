"""Host-only malformed-evidence tests. Never imports pyserial or opens a port."""
from contextlib import redirect_stdout
from io import StringIO
import hashlib
import itertools
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

import capture
import composite_report


def fixture_block(command):
    lines = ['BEGIN,' + command]
    reps, sizes = ('0', '1', '2'), ('0', '1')
    if command == 'COMPCHECK':
        pixels = len(capture.SCENE_NAMES) * 5 * 320 * 240
        lines.append(f'COMPCHECK_RESULT,PASS,pixels={pixels},scope=full_logical_frames_before_dma')
    elif command == 'COMPSTRESS':
        lines[0] += ',seconds=1,rows=8,variant=packed_wire'
        lines.append('COMPSTRESS_END,elapsed_us=1000100,frames=30,stopped=0,heap_ok=1')
        lines.extend(f'COMPSTRESS_SCENE,{scene},frames={30 if i == 0 else 0}'
                     for i, scene in enumerate(capture.SCENE_NAMES))
    else:
        if command == 'COMPBLEND':
            keys = itertools.product(capture.BLEND_NAMES, sizes, ('0',), reps)
            tags, samples, hash_tag = ('CBR',), 256, 'COMP_BLEND_HASH'
        elif command == 'COMPKERNELS':
            keys = itertools.product(capture.SCENE_NAMES, sizes, ('0', '1'), reps)
            tags, samples, hash_tag = ('CKR',), 256, 'COMP_KERNEL_HASH'
        else:
            lines.append(f'COMP_CONTEXT,width=320,height=240,bytes=153600,rows=8,scenes={len(capture.SCENE_NAMES)},mode=5,worker_stack_bytes=3072,variants=scalar_native:packed_native:packed_wire,foreground_core=1,worker_policy=parked,samples=40,repetitions=3,warmups=3')
            keys = itertools.product(capture.SCENE_NAMES, ('0', '1', '2'), ('0', '1'), reps)
            tags, samples, hash_tag = ('CFR', 'CFC', 'CFW', 'CFI'), 40, 'COMP_FRAME_HASH'
        for key in keys:
            for tag in tags:
                lines.append(','.join((tag, *key, str(samples), *(['32000'] * samples))))
            hash_key = (key[0], key[1], key[3]) if command == 'COMPBLEND' else key
            lines.append(','.join((hash_tag, *hash_key, '12345678')))
    lines.append('END,' + command)
    return lines


class CompositeValidationTest(unittest.TestCase):
    def rejects(self, command, lines):
        with self.assertRaises((RuntimeError, ValueError, KeyError)):
            capture.validate_composite_records(command, lines)

    def test_valid_grids_and_short_stress(self):
        for command in capture.COMPOSITE_COMMANDS:
            with self.subTest(command=command):
                capture.validate_composite_records(command, fixture_block(command))

    def test_missing_phase_tag(self):
        self.rejects('COMPOSITE', [s for s in fixture_block('COMPOSITE') if not s.startswith('CFW,')])

    def test_duplicate_raw_replacing_missing_case(self):
        for command, tag in (('COMPBLEND', 'CBR'), ('COMPKERNELS', 'CKR'), ('COMPOSITE', 'CFR')):
            lines = fixture_block(command)
            indices = [i for i, line in enumerate(lines) if line.startswith(tag + ',')]
            lines[indices[1]] = lines[indices[0]]
            self.rejects(command, lines)

    def test_wrong_n_even_with_matching_payload(self):
        for command, tag in (('COMPBLEND', 'CBR'), ('COMPKERNELS', 'CKR'), ('COMPOSITE', 'CFC')):
            lines = fixture_block(command)
            index = next(i for i, s in enumerate(lines) if s.startswith(tag + ','))
            cells = lines[index].split(',')
            cells[5] = str(int(cells[5]) - 1)
            lines[index] = ','.join(cells[:-1])
            self.rejects(command, lines)

    def test_duplicate_missing_malformed_or_mismatched_hash(self):
        for mutation in ('duplicate', 'missing', 'malformed', 'mismatch'):
            lines = fixture_block('COMPBLEND')
            index = next(i for i, s in enumerate(lines) if s.startswith('COMP_BLEND_HASH,a1-packed,'))
            if mutation == 'duplicate': lines.insert(index, lines[index])
            elif mutation == 'missing': lines.pop(index)
            elif mutation == 'malformed': lines[index] = lines[index][:-8] + 'not-hex!'
            else: lines[index] = lines[index][:-8] + '87654321'
            self.rejects('COMPBLEND', lines)

    def test_stress_summary_and_totals(self):
        lines = fixture_block('COMPSTRESS')
        self.rejects('COMPSTRESS', [s for s in lines if not s.startswith('COMPSTRESS_END,')])
        self.rejects('COMPSTRESS', [s.replace('frames=30', 'frames=31') if s.startswith('COMPSTRESS_SCENE,') else s for s in lines])
        self.rejects('COMPSTRESS', [s.replace('heap_ok=1', 'heap_ok=0') for s in lines])
        self.rejects('COMPSTRESS', [s.replace('elapsed_us=1000100', 'elapsed_us=100') for s in lines])
        self.rejects('COMPSTRESS 2', lines)

    def test_boundary_and_cross_command_substitution(self):
        lines = fixture_block('COMPOSITE')
        raw = next(s for s in lines if s.startswith('CFW,'))
        lines.remove(raw)
        lines.insert(0, raw)
        self.rejects('COMPOSITE', lines)

    def test_reboot_check_and_stress_order(self):
        valid = ['REBOOT', 'COMPCHECK', 'COMPBLEND', 'COMPKERNELS', 'COMPOSITE']
        composite_report.validate_order(valid)
        for bad in (
            ['COMPCHECK', 'REBOOT', 'COMPBLEND', 'COMPKERNELS', 'COMPOSITE'],
            ['COMPBLEND', 'REBOOT', 'COMPCHECK', 'COMPKERNELS', 'COMPOSITE'],
            ['REBOOT', 'COMPBLEND', 'COMPCHECK', 'COMPKERNELS', 'COMPOSITE'],
            ['REBOOT', 'COMPCHECK', 'COMPBLEND', 'COMPSTRESS 1', 'COMPKERNELS', 'COMPOSITE'],
            ['REBOOT', 'COMPCHECK', 'COMPBLEND', 'MASKSTRESS 1', 'COMPKERNELS', 'COMPOSITE'],
            ['REBOOT', 'COMPCHECK', 'COMPBLEND', 'ROWS 16', 'COMPKERNELS', 'COMPOSITE'],
        ):
            with self.subTest(commands=bad), self.assertRaises(RuntimeError):
                composite_report.validate_order(bad)

    def make_capture(self, directory, note, worker=3072):
        directory.mkdir()
        commands = ['REBOOT', 'COMPCHECK', 'COMPBLEND', 'COMPKERNELS', 'COMPOSITE', 'COMPSTRESS 1', 'COMPCHECK']
        lines = ['READY', 'NOTE,synthetic=' + note]
        for command in commands[1:]:
            lines.extend(fixture_block(command.split()[0]))
        raw = ('\n'.join(lines) + '\n').replace('worker_stack_bytes=3072', f'worker_stack_bytes={worker}').encode()
        receipt = {'status': 'complete', 'commands': commands, 'completed': commands,
                   'serial_rx_sha256': hashlib.sha256(raw).hexdigest(), 'firmware_sha256': 'f' * 64,
                   'identity': 'synthetic-no-hardware', 'provenance': 'synthetic-source'}
        (directory / 'receipt.json').write_text(json.dumps(receipt))
        (directory / 'serial-rx.bin').write_bytes(raw)
        return directory

    def run_report(self, captures, output):
        argv = ['composite_report.py', '--output', str(output)]
        for directory in captures:
            argv.extend(['--capture', str(directory)])
        with patch.object(sys, 'argv', argv), redirect_stdout(StringIO()):
            composite_report.main()

    def test_report_exports_and_rejects_bad_membership(self):
        with tempfile.TemporaryDirectory(prefix='visions-composite-host-') as temporary:
            root = Path(temporary)
            first = self.make_capture(root / 'first', 'first')
            second = self.make_capture(root / 'second', 'second')
            _, _, _, groups = composite_report.load_capture(first)
            scopes = len(capture.BLEND_NAMES) * 2 + len(capture.SCENE_NAMES) * (4 + 3 * 2 * 4)
            self.assertEqual(len(groups), scopes)
            self.run_report([first, second], root / 'report')
            summary = (root / 'report' / 'summary.csv').read_text().splitlines()
            self.assertEqual(len(summary), scopes + 1)
            self.assertIn('final tile', (root / 'report' / 'report.md').read_text())
            with self.assertRaises(RuntimeError):
                self.run_report([first, first], root / 'duplicate')
            different = self.make_capture(root / 'different', 'different', worker=0)
            with self.assertRaises(RuntimeError):
                self.run_report([first, different], root / 'mixed')
            (second / 'serial-rx.bin').write_bytes(b'corrupt')
            with self.assertRaises(RuntimeError):
                composite_report.load_capture(second)

    def test_valid_pairs_with_different_cohort_outputs_rejected(self):
        with tempfile.TemporaryDirectory(prefix='visions-composite-hash-host-') as temporary:
            root = Path(temporary)
            first = self.make_capture(root / 'first', 'first')
            # Change BOTH scalar/packed partners in one blend case, both kernel
            # methods in one case, or every frame variant/schedule in one case.
            # Every cohort remains individually valid; only pooling must fail.
            for index, tag in enumerate(('COMP_BLEND_HASH', 'COMP_KERNEL_HASH', 'COMP_FRAME_HASH')):
                other = self.make_capture(root / f'other-{index}', f'other-{index}')
                raw_path = other / 'serial-rx.bin'
                lines = raw_path.read_text().splitlines()
                for line_index, line in enumerate(lines):
                    cells = line.split(',')
                    if cells[0] != tag:
                        continue
                    if tag == 'COMP_BLEND_HASH':
                        selected = cells[1] in capture.BLEND_NAMES[:2] and cells[2:4] == ['0', '0']
                    else:
                        selected = cells[1] == capture.SCENE_NAMES[0] and cells[-2] == '0'
                        if tag == 'COMP_KERNEL_HASH':
                            selected = selected and cells[2] == '0'
                    if selected:
                        cells[-1] = '87654321'
                        lines[line_index] = ','.join(cells)
                raw = ('\n'.join(lines) + '\n').encode()
                raw_path.write_bytes(raw)
                receipt_path = other / 'receipt.json'
                receipt = json.loads(receipt_path.read_text())
                receipt['serial_rx_sha256'] = hashlib.sha256(raw).hexdigest()
                receipt_path.write_text(json.dumps(receipt))
                # Ensures failure cannot be attributed to malformed pairs,
                # stale raw SHA, image/source/config mismatch or duplicate input.
                composite_report.load_capture(other)
                with self.assertRaisesRegex(RuntimeError, 'Deterministic compositing output'):
                    self.run_report([first, other], root / f'rejected-{index}')


if __name__ == '__main__':
    unittest.main()

