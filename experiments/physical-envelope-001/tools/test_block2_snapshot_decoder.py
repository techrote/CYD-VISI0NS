"""Synthetic-only decoder tests: mathematical rows, no ports or hardware."""
import hashlib
import json
from pathlib import Path
import tempfile
import unittest

from PIL import Image
from decode_block2_snapshot import decode_capture, read_capture


class Block2SnapshotDecoderTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.identity = ("IDENTITY,model=ESP32-D0WD-V3,revision=3,cpu_mhz=240,"
                        "flash_bytes=4194304,psram_api_bytes=0,display=ILI9341,"
                        "write_hz=40000000,opt=O3")
        cls.provenance = "PROVENANCE,sketch_md5=" + "a" * 32 + ",source_digest=" + "b" * 64
        cls.context = ("BEGIN,SNAPBLOCK2,scene=ice,frame=17,width=320,height=240,"
                       "format=rgb565,source=lcd-gram,quality=block2")
        cls.rows = []
        data = bytearray()
        fnv = 2166136261
        for y in range(240):
            values = []
            for x in range(320):
                sx, sy = x // 2, y // 2
                pixel = ((sx * 3 & 31) << 11) | ((sy * 5 & 63) << 5) | ((sx + sy) & 31)
                values.append(f"{pixel:04x}")
                for byte in (pixel & 255, pixel >> 8):
                    data.append(byte)
                    fnv = ((fnv ^ byte) * 16777619) & 0xffffffff
            cls.rows.append(f"LCDROW,{y}," + "".join(values))
        cls.data, cls.fnv = bytes(data), f"{fnv:08x}"
        cls.result = f"SNAPBLOCK2_RESULT,PASS,rows=240,pixels=76800,fnv32={cls.fnv}"
        cls.lines = [cls.identity, cls.provenance, cls.context, *cls.rows, cls.result, "END,SNAPBLOCK2"]

    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="synthetic-block2-decoder-")
        self.addCleanup(temporary.cleanup)
        self.root, self.counter = Path(temporary.name), 0

    def capture(self, lines=None, changes=None):
        self.counter += 1
        capture = self.root / f"capture-{self.counter}"
        output = self.root / f"output-{self.counter}"
        capture.mkdir()
        raw = ("\n".join(self.lines if lines is None else lines) + "\n").encode("ascii")
        commands = ["ROWS 16", "ID", "SNAPBLOCK2 ice 17"]
        receipt = {
            "status": "complete", "commands": commands, "completed": list(commands),
            "firmware_sha256": hashlib.sha256(b"SYNTHETIC TEST FIRMWARE, NOT A DEVICE IMAGE").hexdigest(),
            "serial_rx_sha256": hashlib.sha256(raw).hexdigest(),
            "identity": self.identity, "provenance": self.provenance,
            "evidence_classification": "SYNTHETIC_TEST_FIXTURE_NO_HARDWARE",
            "test_note": "Mathematical rows; not material-renderer or physical output.",
        }
        receipt.update(changes or {})
        (capture / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
        (capture / "serial-rx.bin").write_bytes(raw)
        return capture, output, receipt

    def reject(self, lines=None, changes=None):
        capture, output, _ = self.capture(lines, changes)
        with self.assertRaises(ValueError):
            decode_capture(capture, output)
        self.assertFalse(output.exists())

    def test_complete_synthetic_capture_bytes_png_hashes_provenance(self):
        capture, output, receipt = self.capture()
        metadata = decode_capture(capture, output)
        binary = output / "ice-block2-t017.rgb565le"
        png = output / "ice-block2-t017.png"
        self.assertEqual(binary.read_bytes(), self.data)
        self.assertEqual(metadata["rgb565le_sha256"], hashlib.sha256(self.data).hexdigest())
        self.assertEqual(metadata["png_sha256"], hashlib.sha256(png.read_bytes()).hexdigest())
        self.assertEqual(metadata["receipt_sha256"], hashlib.sha256((capture / "receipt.json").read_bytes()).hexdigest())
        self.assertEqual(metadata["fnv32"], self.fnv)
        self.assertEqual(metadata["original_receipt"], receipt)
        self.assertEqual(metadata["evidence_classification"], "SYNTHETIC_TEST_FIXTURE_NO_HARDWARE")
        self.assertEqual(json.loads((output / "ice-block2-t017.json").read_text()), metadata)
        with Image.open(png) as image:
            self.assertEqual((image.mode, image.size), ("RGB", (320, 240)))
            offset = (238 * 320 + 318) * 2
            value = int.from_bytes(self.data[offset:offset + 2], "little")
            expected = (((value >> 11) & 31) * 255 // 31, ((value >> 5) & 63) * 255 // 63, (value & 31) * 255 // 31)
            self.assertEqual(image.getpixel((318, 238)), expected)

    def test_default_tick_and_uint32_boundary(self):
        for effect, tick, command in (("ice", 17, "SNAPBLOCK2 ice"),
                                      ("lava", 0xffffffff, "SNAPBLOCK2 lava 4294967295")):
            with self.subTest(command=command):
                lines = list(self.lines)
                lines[2] = self.context.replace("scene=ice,frame=17", f"scene={effect},frame={tick}")
                capture, output, _ = self.capture(lines, {"commands": [command], "completed": [command]})
                metadata = decode_capture(capture, output)
                self.assertEqual((metadata["effect"], metadata["tick"]), (effect, tick))

    def test_incomplete_receipt_completed_mismatch_and_hashes(self):
        for changes in ({"status": "incomplete"}, {"completed": []}, {"commands": []},
                        {"firmware_sha256": "missing"}, {"serial_rx_sha256": "0" * 64}):
            with self.subTest(changes=changes):
                self.reject(changes=changes)

    def test_command_mode_scene_tick_and_multiple_snapshots(self):
        for commands in (["SNAP ice 17"], ["SNAPBLOCK2 led 17"], ["SNAPBLOCK2 ICE 17"],
                         ["SNAPBLOCK2 ice -1"], ["SNAPBLOCK2 ice 4294967296"],
                         ["SNAPBLOCK2 ice 17 extra"], ["SNAPBLOCK2 ice 18"],
                         ["SNAPBLOCK2 ice 17", "SNAPBLOCK2 ice 17"],
                         ["SNAP ice 17", "SNAPBLOCK2 ice 17"]):
            with self.subTest(commands=commands):
                self.reject(changes={"commands": commands, "completed": commands})

    def test_identity_and_provenance_match_serial(self):
        for changes in ({"identity": "IDENTITY,model=different"},
                        {"provenance": "PROVENANCE,source_digest=" + "c" * 64},
                        {"identity": None}, {"provenance": ""}):
            with self.subTest(changes=changes):
                self.reject(changes=changes)
        self.reject(lines=self.lines[1:])
        self.reject(lines=[self.identity.replace("cpu_mhz=240", "cpu_mhz=160"), *self.lines])

    def test_context_quality_dimensions_source_and_duplicate_fields(self):
        replacements = (("quality=block2", "quality=full"), (",quality=block2", ""),
                        ("width=320", "width=160"), ("height=240", "height=120"),
                        ("format=rgb565", "format=rgb888"), ("source=lcd-gram", "source=host"),
                        ("scene=ice", "scene=mercury"), ("frame=17", "frame=00017"),
                        ("quality=block2", "quality=block2,quality=block2"))
        for old, new in replacements:
            with self.subTest(replacement=(old, new)):
                lines = list(self.lines)
                lines[2] = self.context.replace(old, new)
                self.reject(lines=lines)

    def test_missing_end_missing_duplicate_out_of_order_rows(self):
        self.reject(lines=self.lines[:-1])
        lines = list(self.lines)
        del lines[3 + 52]
        self.reject(lines=lines)
        lines = list(self.lines)
        lines.insert(4, lines[3])
        self.reject(lines=lines)
        lines = list(self.lines)
        lines[20], lines[21] = lines[21], lines[20]
        self.reject(lines=lines)

    def test_malformed_payload_and_row_number(self):
        for row in (self.rows[0][:-1], "LCDROW,0," + "z" * 1280,
                    self.rows[0].replace("LCDROW,0,", "LCDROW,240,"),
                    self.rows[0].replace("LCDROW,0,", "LCDROW,-1,")):
            with self.subTest(row=row[:30]):
                lines = list(self.lines)
                lines[3] = row
                self.reject(lines=lines)

    def test_result_failure_hash_coverage_and_duplicate(self):
        for result in (self.result.replace(",PASS,", ",FAIL,"),
                       self.result.replace(self.fnv, "00000000"),
                       self.result.replace("rows=240", "rows=239"),
                       self.result.replace("pixels=76800", "pixels=1"),
                       self.result + ",fnv32=" + self.fnv):
            with self.subTest(result=result):
                lines = list(self.lines)
                lines[-2] = result
                self.reject(lines=lines)
        lines = list(self.lines)
        lines.insert(-1, self.result)
        self.reject(lines=lines)
        lines = list(self.lines)
        lines.insert(-1, self.rows[0])
        self.reject(lines=lines)

    def test_nested_multiple_and_canonical_mode_blocks(self):
        lines = list(self.lines)
        lines.insert(4, self.context)
        self.reject(lines=lines)
        self.reject(lines=self.lines + self.lines[2:])
        lines = list(self.lines)
        lines[2] = self.context.replace("BEGIN,SNAPBLOCK2,", "BEGIN,SNAP,")
        self.reject(lines=lines)
        lines = list(self.lines)
        lines[-1] = "END,SNAP"
        self.reject(lines=lines)

    def test_reported_failure_refused(self):
        self.reject(lines=["ERROR,SNAPBLOCK2,synthetic_failure", *self.lines])

    def test_existing_output_is_not_overwritten(self):
        capture, output, _ = self.capture()
        output.mkdir()
        sentinel = output / "ice-block2-t017.png"
        sentinel.write_bytes(b"existing unrelated artifact")
        with self.assertRaises(FileExistsError):
            decode_capture(capture, output)
        self.assertEqual(sentinel.read_bytes(), b"existing unrelated artifact")
        self.assertFalse((output / "ice-block2-t017.rgb565le").exists())
        self.assertFalse((output / "ice-block2-t017.json").exists())

    def test_read_capture_has_no_output_side_effect(self):
        capture, output, _ = self.capture()
        details, data = read_capture(capture)
        self.assertEqual((details["effect"], data), ("ice", self.data))
        self.assertFalse(output.exists())


if __name__ == "__main__":
    unittest.main()
