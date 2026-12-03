#!/usr/bin/env python3
"""Write existing-Python-oracle full-frame and row-ROI fixtures."""

from __future__ import annotations

import csv
import hashlib
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
OPTICS = HERE.parents[1]
sys.path.insert(0, str(OPTICS))
import host_oracle as oracle

FIXTURES = HERE / "build" / "host" / "fixtures"
EFFECTS = (
    ("liquid-crystal", 0),
    ("thin-film-moire", 1),
)
FIELDS = ("case", "effect", "first_row", "row_count", "amount", "hue",
          "speed", "frame", "bytes", "sha256")


def add_case(rows: list[dict[str, object]], name: str, effect: str,
             first: int, count: int, amount: int, hue: int, speed: int,
             frame: int) -> None:
    words = oracle.render_rows(effect, first, count, amount, hue, speed, frame)
    raw = oracle.little_endian(words)
    path = FIXTURES / f"{name}.rgb565le"
    path.write_bytes(raw)
    rows.append({
        "case": name, "effect": effect, "first_row": first, "row_count": count,
        "amount": amount, "hue": hue, "speed": speed, "frame": frame,
        "bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest(),
    })


def main() -> int:
    if len(sys.argv) != 1:
        raise SystemExit("usage: python generate_fixtures.py")
    # The exact rounded-division identity is used only for HSV numerators
    # value*fraction+127, whose bounded range is 127..65,152.
    for n in range(0, 65153):
        reciprocal = (n + 1 + (n >> 8)) >> 8
        if reciprocal != n // 255:
            raise AssertionError(f"div255 identity mismatch at n={n}")

    if FIXTURES.exists():
        for child in FIXTURES.iterdir():
            if child.is_file():
                child.unlink()
    else:
        FIXTURES.mkdir(parents=True)

    controls = []
    amounts = (0, 1, 127, 254, 255)
    hues = (0, 1, 128, 254, 255)
    frames = (0, 1, 96, 224, 0xffffffff)
    speeds = (0, 1, 4, 8, 9, 255)
    for speed_index, speed in enumerate(speeds):
        for i in range(5):
            controls.append((amounts[i], hues[(i + speed_index) % 5],
                             speed, frames[(i + 2 * speed_index) % 5]))

    oracle_contract_checks = oracle.verify_oracle()
    rows: list[dict[str, object]] = []
    for effect, effect_id in EFFECTS:
        for index, (amount, hue, speed, frame) in enumerate(controls):
            add_case(rows, f"full-e{effect_id}-c{index:03d}", effect, 0, 240,
                     amount, hue, speed, frame)

        # Check that the controlled time phase repeats exactly for multiple rates.
        wrap_cases = ((1, 0, 1024), (4, 96, 352), (8, 31, 159))
        for index, (speed, start, end) in enumerate(wrap_cases):
            for suffix, frame in (("a", start), ("b", end)):
                add_case(rows, f"wrap-e{effect_id}-s{speed}-{index}-{suffix}",
                         effect, 0, 240, 220, 255, speed, frame)

        # Contract pairs use identical controls so the C++ variants are also
        # checked against the oracle on freeze, clamp, phase wrap and endpoints.
        for index, frame in enumerate((0, 1, 0xffffffff)):
            add_case(rows, f"freeze-e{effect_id}-{index}", effect, 0, 240,
                     210, 91, 0, frame)
        for index, speed in enumerate((8, 9, 255)):
            add_case(rows, f"clamp-e{effect_id}-{index}", effect, 0, 240,
                     210, 91, speed, 173)
        add_case(rows, f"dark-base-e{effect_id}", effect, 0, 240,
                 0, 91, 4, 96)
        for hue in (0, 255):
            add_case(rows, f"hue-endpoint-e{effect_id}-{hue}", effect, 0, 240,
                     220, hue, 4, 96)

        # Every single native row plus ranges that straddle row/tile boundaries.
        for y in range(oracle.HEIGHT):
            add_case(rows, f"roi-e{effect_id}-row{y:03d}", effect, y, 1,
                     127, 255, 8, 61)
        row_windows = ((0, 7), (1, 13), (8, 16), (71, 17),
                       (120, 119), (239, 1), (0, 240))
        for index, (first, count) in enumerate(row_windows):
            add_case(rows, f"roi-e{effect_id}-window{index:02d}", effect,
                     first, count, 255, 0, 4, 352)

    path = FIXTURES / "cases.csv"
    with path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=FIELDS)
        writer.writeheader()
        writer.writerows(rows)
    manifest = {
        "status": "PYTHON_ORACLE_FIXTURES_READY",
        "fixture_generator_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "oracle": str((OPTICS / "host_oracle.py").relative_to(OPTICS)),
        "oracle_sha256": hashlib.sha256((OPTICS / "host_oracle.py").read_bytes()).hexdigest(),
        "division_identity": "Exhaustive n=0..65152: floor(n/255) == (n + 1 + (n >> 8)) >> 8.",
        "coverage": {
            "full_frames_per_effect": len(controls) + 6,
            "control_speeds": list(speeds),
            "control_amounts": list(amounts),
            "control_hue_endpoints": [0, 255],
            "single_row_rois_per_effect": oracle.HEIGHT,
            "additional_row_windows_per_effect": 7,
            "same_control_freeze_frames": [0, 1, 4294967295],
            "same_control_clamp_speeds": [8, 9, 255],
            "amount_zero_case": "dark-base",
            "hue_endpoints": [0, 255],
        },
        "oracle_contract_checks": oracle_contract_checks,
        "fixture_count": len(rows),
        "pixels": sum(int(row["row_count"]) * oracle.WIDTH for row in rows),
        "fixtures_csv_sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        "fixture_files_sha256": {
            f"{row['case']}.rgb565le": row["sha256"] for row in rows
        },
    }
    (FIXTURES / "fixture-manifest.json").write_text(
        json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({key: manifest[key] for key in
                      ("status", "fixture_count", "pixels", "coverage")}, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
