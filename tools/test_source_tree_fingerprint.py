"""Host checks for the OTA source-tree fingerprint allowlist."""

from pathlib import Path
import subprocess
import tempfile
import unittest

from source_tree_fingerprint import source_tree_dirty, source_tree_sha256


class SourceTreeFingerprintTests(unittest.TestCase):
    def test_generated_candidate_output_does_not_change_fingerprint(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "src").mkdir()
            (root / "tools").mkdir()
            (root / "experiments/voxel-worlds-003/serial-ota-prototype").mkdir(parents=True)
            (root / "src/fx.cpp").write_bytes(b"fx-v1")
            (root / "tools/pio_version.py").write_bytes(b"build-hook")
            (root / "platformio.ini").write_bytes(b"env=cyd")
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            subprocess.run(["git", "-C", str(root), "add", "src", "tools", "platformio.ini"], check=True)
            subprocess.run(["git", "-C", str(root), "-c", "user.name=Test", "-c",
                            "user.email=test@example.invalid", "commit", "-qm", "snapshot"], check=True)

            before = source_tree_sha256(root)
            self.assertFalse(source_tree_dirty(root))
            candidate = root / "experiments/voxel-worlds-003/serial-ota-prototype/candidate-system-image-002"
            candidate.mkdir()
            (candidate / "firmware.bin").write_bytes(b"generated firmware image")
            (candidate / "manifest.json").write_text("{}", encoding="utf-8")
            (root / ".pio").mkdir()
            (root / ".pio/generated.bin").write_bytes(b"build output")
            self.assertEqual(source_tree_sha256(root), before)
            self.assertFalse(source_tree_dirty(root))

            (root / "src/fx.cpp").write_bytes(b"fx-v2")
            self.assertNotEqual(source_tree_sha256(root), before)
            self.assertTrue(source_tree_dirty(root))


if __name__ == "__main__":
    unittest.main()
