"""Pristine extraction checks, independent of build or physical qualification."""
import copy
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from package import file_record
from verify_delivery import check_inventory


class DeliveryInventory(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        (self.root / "firmware").mkdir()
        (self.root / "firmware/image.bin").write_bytes(b"non-flashable inventory fixture")
        (self.root / "README.md").write_text("Pristine extraction fixture\n")
        (self.root / "manifest.json").write_text("{}")
        self.manifest = {"files": {name: file_record(self.root / name)
                                  for name in ("README.md", "firmware/image.bin")}}

    def test_pristine(self):
        self.assertEqual(check_inventory(self.root, self.manifest), 2)

    def test_same_length_corruption(self):
        path = self.root / "firmware/image.bin"
        data = path.read_bytes()
        path.write_bytes(bytes([data[0] ^ 1]) + data[1:])
        with self.assertRaisesRegex(ValueError, "Package mismatch"):
            check_inventory(self.root, self.manifest)

    def test_missing_member(self):
        (self.root / "README.md").unlink()
        with self.assertRaisesRegex(ValueError, "missing=.*README"):
            check_inventory(self.root, self.manifest)

    def test_extra_member(self):
        (self.root / "unbound.exe").write_bytes(b"not a program")
        with self.assertRaisesRegex(ValueError, "extra=.*unbound"):
            check_inventory(self.root, self.manifest)

    def test_nonportable_or_external_paths(self):
        for name in ("../outside", "/absolute", "C:/firmware.bin", "firmware\\image.bin",
                     "firmware//image.bin", "./README.md", "firmware/image.bin/", "manifest.json"):
            with self.subTest(name=name):
                manifest = copy.deepcopy(self.manifest)
                manifest["files"][name] = manifest["files"]["README.md"]
                with self.assertRaisesRegex(ValueError, "Invalid delivery member"):
                    check_inventory(self.root, manifest)

    def test_windows_case_collision(self):
        self.manifest["files"]["readme.md"] = self.manifest["files"]["README.md"]
        with self.assertRaisesRegex(ValueError, "Case-colliding"):
            check_inventory(self.root, self.manifest)

    def test_noninteger_file_length(self):
        self.manifest["files"]["README.md"]["bytes"] = True
        with self.assertRaisesRegex(ValueError, "file length"):
            check_inventory(self.root, self.manifest)

    def test_symlink_member(self):
        path = self.root / "firmware/image.bin"
        path.unlink()
        try:
            path.symlink_to(self.root / "README.md")
        except (OSError, NotImplementedError):
            self.skipTest("This host cannot create a test symlink")
        self.manifest["files"]["firmware/image.bin"] = file_record(self.root / "README.md")
        with self.assertRaisesRegex(ValueError, "symbolic links"):
            check_inventory(self.root, self.manifest)


if __name__ == "__main__":
    unittest.main()
