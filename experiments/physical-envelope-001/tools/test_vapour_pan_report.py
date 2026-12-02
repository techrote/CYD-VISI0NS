"""Offline validation tests for the fullscreen vapour pan A/B report."""
import hashlib
import json
from pathlib import Path
import tempfile
import unittest

from vapour_pan_report import build_report


class VapourPanReportTests(unittest.TestCase):
    def make_capture(self, root: Path, duplicate: bool = False) -> Path:
        capture = root / "capture"
        capture.mkdir()
        lines = [
            "BEGIN,VAPOURPAN",
            "VAPOURPAN_CONTEXT,width=240,height=320,rows=4,mode=0,samples=40,repetitions=3,warmups=3,timing=prepare|raster|submit_wait|full_frame|completion_interval,output=native_rgb565,layout=native_portrait,scenes=smoke|steam,variants=pan|fixed,order=alternating_per_repetition",
        ]
        for scene in ("smoke", "steam"):
            for variant in ("pan", "fixed"):
                for rep in range(3):
                    for sample in range(40):
                        prepare = 1000 if variant == "pan" else 0
                        total = 6200 if variant == "pan" else 5200
                        interval = 7200 if variant == "pan" else 6200
                        lines.append(
                            f"VAPOURPAN_SAMPLE,scene={scene},variant={variant},rep={rep},sample={sample},"
                            f"prepare_us={prepare},raster_us=5000,submit_wait_us=200,"
                            f"full_frame_us={total},completion_interval_us={interval}")
        if duplicate:
            lines.append(lines[-1])
        lines += ["VAPOURPAN_HEAP,integrity=1,free=142000,largest=110000,min_free=50000",
                  "END,VAPOURPAN"]
        raw = ("\n".join(lines) + "\n").encode("ascii")
        (capture / "serial-rx.bin").write_bytes(raw)
        receipt = {"status": "complete", "completed": ["VAPOURPAN"],
                   "firmware_sha256": "f" * 64,
                   "identity": "IDENTITY,model=ESP32-D0WD-V3",
                   "provenance": "PROVENANCE,source_digest=" + "a" * 64,
                   "serial_rx_sha256": hashlib.sha256(raw).hexdigest()}
        (capture / "receipt.json").write_text(json.dumps(receipt), encoding="utf-8")
        return capture

    def test_report_preserves_scene_variant_sample_matrix_and_delta(self):
        with tempfile.TemporaryDirectory() as temporary:
            capture = self.make_capture(Path(temporary))
            report = build_report(capture)
            self.assertEqual(report["results"]["steam"]["pan"]["prepare"]["median_us"], 1000)
            self.assertEqual(report["results"]["steam"]["fixed"]["prepare"]["median_us"], 0)
            self.assertEqual(
                report["fixed_delta_vs_pan"]["smoke"]["full_frame"]["fixed_field_percent_faster"],
                round(1000 * 100 / 6200, 3))

    def test_duplicate_sample_key_is_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            capture = self.make_capture(Path(temporary), duplicate=True)
            with self.assertRaisesRegex(ValueError, "duplicate"):
                build_report(capture)


if __name__ == "__main__":
    unittest.main()
