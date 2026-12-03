"""Validate exact, skipped and corrupt evidence paths without any serial tool."""
import json
import copy
from pathlib import Path
import tempfile
import unittest
from richer_physical_atlas import CLASSIFICATION, DEFAULTS, build, decode, fnv, sha


def write_json(path, value):
    path.write_text(json.dumps(value), encoding="utf-8")


class AtlasChecks(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.base = Path(self.temp.name)
        self.host, self.capture, self.output = [self.base / name for name in ("host", "capture", "output")]
        self.host.mkdir(); (self.capture / "snapshots").mkdir(parents=True)
        self.raw = b"\x1f\xf8" * (320 * 240)
        (self.host / "frame.rgb565le").write_bytes(self.raw)
        decode(self.raw).save(self.host / "frame.png")
        reference = dict(id="0", name="silk-lagoon", frame="17", width="320", height="240",
                         rgb565le="frame.rgb565le", png="frame.png",
                         rgb565le_sha256=sha(self.raw), png_sha256=sha((self.host / "frame.png").read_bytes()))
        write_json(self.host / "frames-manifest.json", dict(frames=[reference]))
        image = self.base / "firmware.bin"; image.write_bytes(b"retained app image")
        self.receipt = dict(port="COM28", status="complete", firmware_path=str(image),
                            firmware_sha256=sha(image.read_bytes()), plan=dict(settings=DEFAULTS))
        self.meta = dict(context=dict(scene="silk-lagoon", source="lcd-gram", format="rgb565",
                                     width="320", height="240", frame="17"),
                         classification=CLASSIFICATION, firmware_sha256=self.receipt["firmware_sha256"],
                         rgb565le="scene.rgb565le", png="scene.png", rgb565le_sha256=sha(self.raw),
                         png_sha256=reference["png_sha256"], fnv32=fnv(self.raw))
        snap = self.capture / "snapshots"
        (snap / "scene.rgb565le").write_bytes(self.raw)
        (snap / "scene.png").write_bytes((self.host / "frame.png").read_bytes())
        write_json(snap / "scene.json", self.meta)
        self.publish_serial(self.raw)

    def publish_serial(self, raw):
        context = ','.join(f'{key}={value}' for key, value in self.meta['context'].items())
        lines = ['BEGIN,SNAP,' + context]
        for y in range(240):
            row = raw[y*640:(y+1)*640]
            lines.append(f'LCDROW,{y},' + ''.join(f'{int.from_bytes(row[x:x+2], "little"):04x}'
                                                for x in range(0, 640, 2)))
        lines += [f'SNAP_RESULT,PASS,rows=240,pixels=76800,fnv32={fnv(raw)}', 'END,SNAP']
        serial = ('\n'.join(lines) + '\n').encode('ascii')
        (self.capture / 'serial-rx.bin').write_bytes(serial)
        self.receipt.update(serial_rx_sha256=sha(serial), snapshots=[copy.deepcopy(self.meta)])
        write_json(self.capture / 'receipt.json', self.receipt)

    def tearDown(self):
        self.temp.cleanup()

    def run_atlas(self):
        return build(self.capture, self.host, self.output, [0])

    def test_exact(self):
        result = self.run_atlas()
        self.assertEqual(result["result"], "PASS")
        self.assertEqual(result["counts"], {"PASS": 1})
        self.assertEqual(result["records"][0]["different_pixels"], 0)

    def test_nondefault_skips_reference_comparison(self):
        self.receipt["plan"]["settings"] = dict(DEFAULTS, hue=12)
        write_json(self.capture / "receipt.json", self.receipt)
        result = self.run_atlas()
        self.assertEqual(result["counts"], {"SKIPPED": 1})
        self.assertNotIn("different_pixels", result["records"][0])

    def test_changed_frame_skips_reference_comparison(self):
        self.meta["context"]["frame"] = "18"
        write_json(self.capture / "snapshots/scene.json", self.meta)
        self.publish_serial(self.raw)
        self.assertEqual(self.run_atlas()["counts"], {"SKIPPED": 1})

    def test_actual_pixel_mismatch_is_reported(self):
        changed = b"\x00\x00" + self.raw[2:]
        snap = self.capture / "snapshots"
        (snap / "scene.rgb565le").write_bytes(changed)
        decode(changed).save(snap / "scene.png")
        self.meta.update(rgb565le_sha256=sha(changed), png_sha256=sha((snap / "scene.png").read_bytes()), fnv32=fnv(changed))
        write_json(snap / "scene.json", self.meta)
        self.publish_serial(changed)
        result = self.run_atlas()
        self.assertEqual(result["result"], "FAIL")
        self.assertEqual(result["records"][0]["different_pixels"], 1)

    def test_corrupt_png_fails_integrity(self):
        (self.capture / "snapshots/scene.png").write_bytes(b"corrupted")
        result = self.run_atlas()
        self.assertEqual(result["result"], "FAIL")
        self.assertIn("PNG SHA-256", result["errors"][0]["error"])

    def test_wrong_firmware_fails_before_atlas(self):
        Path(self.receipt["firmware_path"]).write_bytes(b"different app")
        with self.assertRaisesRegex(ValueError, "source firmware"):
            self.run_atlas()

    def test_live_capture_is_partial(self):
        self.receipt["status"] = "incomplete"
        write_json(self.capture / "receipt.json", self.receipt)
        result = self.run_atlas()
        self.assertEqual(result["result"], "PARTIAL")
        self.assertFalse(result["serial_capture_sha256_verified"])

    def test_independent_image_without_snap_protocol_is_rejected(self):
        (self.capture / 'serial-rx.bin').write_bytes(b'complete serial\n')
        self.receipt['serial_rx_sha256'] = sha(b'complete serial\n')
        write_json(self.capture / 'receipt.json', self.receipt)
        with self.assertRaisesRegex(ValueError, 'SNAP/receipt'):
            self.run_atlas()

    def test_forged_receipt_image_cannot_replace_raw_snap(self):
        changed = b'\x00\x00' + self.raw[2:]
        snap = self.capture / 'snapshots'
        (snap / 'scene.rgb565le').write_bytes(changed)
        decode(changed).save(snap / 'scene.png')
        self.meta.update(rgb565le_sha256=sha(changed), png_sha256=sha((snap / 'scene.png').read_bytes()), fnv32=fnv(changed))
        write_json(snap / 'scene.json', self.meta)
        self.receipt['snapshots'] = [copy.deepcopy(self.meta)]
        write_json(self.capture / 'receipt.json', self.receipt)
        result = self.run_atlas()
        self.assertEqual(result['result'], 'FAIL')
        self.assertEqual(result['records'], [])

    def test_partial_tail_is_not_verified(self):
        self.receipt['status'] = 'incomplete'
        write_json(self.capture / 'receipt.json', self.receipt)
        raw = (self.capture / 'serial-rx.bin').read_bytes()
        (self.capture / 'serial-rx.bin').write_bytes(raw + b'BEGIN,SNAP,scene=inflight\nLCDROW,0,incomplete')
        result = self.run_atlas()
        self.assertEqual(result['result'], 'PARTIAL')
        self.assertEqual(result['counts'], {'PASS': 1})
        self.assertTrue(result['records'][0]['raw_snap_payload_verified'])

    def test_completed_capture_cannot_have_incomplete_tail(self):
        path = self.capture / 'serial-rx.bin'
        raw = path.read_bytes() + b'BEGIN,SNAP,scene=inflight\n'
        path.write_bytes(raw)
        self.receipt['serial_rx_sha256'] = sha(raw)
        write_json(self.capture / 'receipt.json', self.receipt)
        with self.assertRaisesRegex(ValueError, 'incomplete SNAP'):
            self.run_atlas()

    def test_partial_artifact_without_receipt_membership_is_pending(self):
        self.receipt.update(status='incomplete', snapshots=[])
        write_json(self.capture / 'receipt.json', self.receipt)
        result = self.run_atlas()
        self.assertEqual(result['result'], 'PARTIAL')
        self.assertEqual(result['records'], [])
        self.assertEqual(len(result['pending_provenance']), 1)


if __name__ == "__main__":
    unittest.main()
