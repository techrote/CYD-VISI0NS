"""Compare paired one/two-stream portrait steam snapshots and the native oracle."""
import argparse
import hashlib
import json
from pathlib import Path


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def different_pixels(left: bytes, right: bytes) -> int:
    if len(left) != len(right) or len(left) % 2:
        raise ValueError("RGB565 snapshots have incompatible lengths")
    return sum(left[i:i + 2] != right[i:i + 2] for i in range(0, len(left), 2))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("snapshots", type=Path)
    parser.add_argument("--reference", type=Path,
                        default=Path("evidence/material-native-portrait-001/steam-t017.rgb565le"))
    args = parser.parse_args()
    root = args.snapshots
    reference_path = args.reference
    if not reference_path.is_absolute():
        reference_path = Path.cwd() / reference_path
    images = {}
    metadata = {}
    for name in ("steam", "steam-single"):
        raw_path = root / f"{name}.rgb565le"
        meta_path = root / f"{name}.json"
        images[name] = raw_path.read_bytes()
        metadata[name] = json.loads(meta_path.read_text(encoding="utf-8"))
        context = metadata[name]["context"]
        if (context.get("scene") != name or context.get("width") != "240"
                or context.get("height") != "320" or context.get("frame") != "17"
                or context.get("orientation") != "portrait" or context.get("rotation") != "0"
                or len(images[name]) != 240 * 320 * 2):
            raise ValueError(f"Unexpected snapshot context or dimensions for {name}")
    if metadata["steam"]["firmware_sha256"] != metadata["steam-single"]["firmware_sha256"]:
        raise ValueError("The paired screenshots came from different firmware images")
    reference = reference_path.read_bytes()
    if len(reference) != 240 * 320 * 2:
        raise ValueError("Native reference has unexpected dimensions")

    mismatch = different_pixels(images["steam"], reference)
    if mismatch:
        raise ValueError(f"Normal steam no longer matches native portrait oracle ({mismatch} pixels)")
    result = {
        "classification": "LCD GRAM RGB565 readback comparison; not a camera or optical scanout measurement",
        "firmware_sha256": metadata["steam"]["firmware_sha256"],
        "source_provenance": metadata["steam"]["provenance"],
        "frame": 17,
        "dimensions": [240, 320],
        "orientation": "portrait, rotation 0",
        "normal_steam_vs_native_reference": {
            "reference": str(reference_path.resolve()),
            "reference_sha256": sha(reference),
            "lcd_sha256": sha(images["steam"]),
            "different_pixels": mismatch,
        },
        "single_stream_vs_normal_two_streams": {
            "pixels_compared": 240 * 320,
            "different_pixels": different_pixels(images["steam-single"], images["steam"]),
            "two_stream_lcd_sha256": sha(images["steam"]),
            "one_stream_lcd_sha256": sha(images["steam-single"]),
        },
        "human_visual_note": "The second plume is removed; the remaining plume retains the detailed vapour texture.",
    }
    (root / "visual-comparison.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    (root / "visual-comparison.md").write_text(
        f"""# Steam stream-count LCD comparison

Frame 17, native portrait 240×320 RGB565, rotation 0. Both images are from the
same O3 firmware (`{result['firmware_sha256']}`). The two-stream frame matches
the existing native portrait reference exactly ({mismatch:,} differing pixels).

Removing the second steam stream changes
{result['single_stream_vs_normal_two_streams']['different_pixels']:,} of 76,800
RGB565 pixels. The screenshot shows the second plume removed while the remaining
plume retains its detailed vapour texture. These are controller GRAM readbacks,
not camera photographs or optical animation measurements.

Full image hashes and paths are in `visual-comparison.json`; source pixels and
serial records are retained beside this report.
""", encoding="utf-8")
    print(root / "visual-comparison.md")


if __name__ == "__main__":
    main()
