"""Offline admission mutations. No serial class or execution path is used."""
import ast
import contextlib
import io
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bootstrap as b


class AdmissionTests(unittest.TestCase):
    def test_exact_prepared_package_and_private_backup_pass(self):
        manifest, images = b.admit()
        self.assertEqual(manifest['target_mac'], 'b4:a6:4a:7a:fd:a8')
        self.assertEqual([offset for offset, _ in images], [0x1000, 0x8000, 0xe000, 0x10000])

    def test_wrong_board_rejected(self):
        with patch.object(b, 'MAC', '00:00:00:00:00:00'), self.assertRaises(ValueError):
            b.admit()

    def test_wrong_backup_hash_rejected(self):
        with patch.object(b, 'BACKUP_SHA', '0'*64), self.assertRaises(ValueError):
            b.admit()

    def test_wrong_factory_table_hash_rejected(self):
        with patch.object(b, 'TABLE_SHA', '0'*64), self.assertRaises(ValueError):
            b.admit()

    def test_wrong_source_commit_rejected(self):
        with patch.object(b.prepared, 'COMMIT', '0'*40), self.assertRaises(ValueError):
            b.admit()

    def test_wrong_source_tree_rejected(self):
        with patch.object(b.prepared, 'TREE', '0'*64), self.assertRaises(ValueError):
            b.admit()

    def test_wrong_immutable_image_hash_rejected(self):
        records=dict(b.prepared.EXPECTED)
        records['firmware/firmware.bin']='0'*64
        with patch.object(b.prepared, 'EXPECTED', records), self.assertRaises(ValueError):
            b.admit()

    def test_execute_without_owner_flag_rejected_before_rom(self):
        with patch.object(sys, 'argv', ['bootstrap.py','--execute']), contextlib.redirect_stderr(io.StringIO()):
            with self.assertRaises(SystemExit) as result:
                b.main()
        self.assertEqual(result.exception.code, 2)

    def test_auth_flag_without_execute_rejected_before_rom(self):
        with patch.object(sys, 'argv', ['bootstrap.py','--owner-authorized']), contextlib.redirect_stderr(io.StringIO()):
            with self.assertRaises(SystemExit) as result:
                b.main()
        self.assertEqual(result.exception.code, 2)

    def test_hardware_guards_survive_python_optimization(self):
        for name in ('bootstrap.py','prepare_bootstrap.py'):
            tree=ast.parse((Path(__file__).resolve().parent/name).read_text(encoding='utf-8'))
            self.assertFalse(any(isinstance(node,ast.Assert) for node in ast.walk(tree)))

    def test_explicit_mac_probe_requires_matching_mac(self):
        b.validate_rom_mac('read_mac', 'MAC: b4:a6:4a:7a:fd:a8')
        with self.assertRaises(ValueError):
            b.validate_rom_mac('read_mac', 'no identity')
        with self.assertRaises(ValueError):
            b.validate_rom_mac('read_mac', 'MAC: b8:bb:11:82:b2:24')

    def test_nonidentity_output_need_not_repeat_mac_but_cannot_mismatch(self):
        for command in ('flash_id','read_flash','write_flash','verify_flash'):
            b.validate_rom_mac(command, 'command completed')
            with self.assertRaises(ValueError):
                b.validate_rom_mac(command, 'MAC: b8:bb:11:82:b2:24')

    def test_modified_esptool_is_rejected(self):
        with patch.object(b, 'ESPTOOL_SHA', '0'*64), self.assertRaises(ValueError):
            b.admit()


if __name__ == '__main__':
    unittest.main()
