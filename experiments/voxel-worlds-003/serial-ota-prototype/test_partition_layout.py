"""Checks the proposed OTA slots preserve all non-app ranges on 4 MiB flash."""

from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[3]
CURRENT = ROOT / "partitions.csv"
CANDIDATE = Path(__file__).with_name("partitions-dual-ota.csv")


def read_partitions(path: Path) -> dict[str, dict]:
    result = {}
    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        fields = [field.strip() for field in line.split(",")]
        name, kind, subtype, offset, size = fields[:5]
        result[name] = {
            "type": kind,
            "subtype": subtype,
            "offset": int(offset, 0),
            "size": int(size, 0),
        }
    return result


class PartitionLayoutTests(unittest.TestCase):
    def test_dual_ota_table_is_nonoverlapping_and_preserves_data_ranges(self):
        current = read_partitions(CURRENT)
        candidate = read_partitions(CANDIDATE)
        ordered = sorted(candidate.items(), key=lambda entry: entry[1]["offset"])
        previous_end = 0
        for _, part in ordered:
            self.assertGreaterEqual(part["offset"], previous_end)
            previous_end = part["offset"] + part["size"]
            self.assertLessEqual(previous_end, 0x400000)

        for name in ("nvs", "otadata", "spiffs"):
            self.assertEqual(candidate[name], current[name])
        self.assertEqual(candidate["app0"]["offset"], 0x10000)
        self.assertEqual(candidate["app0"]["size"], 0x180000)
        self.assertEqual(candidate["app1"]["offset"], 0x190000)
        self.assertEqual(candidate["app1"]["size"], 0x180000)
        self.assertEqual(candidate["app1"]["offset"],
                         candidate["app0"]["offset"] + candidate["app0"]["size"])


if __name__ == "__main__":
    unittest.main()
