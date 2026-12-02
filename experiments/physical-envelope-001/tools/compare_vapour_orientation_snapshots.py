"""Compare portrait and flipped portrait vapour LCD GRAM snapshots."""
import argparse
import hashlib
import json
from pathlib import Path


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("portrait", type=Path)
    parser.add_argument("flipped", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    report = {"classification": "LCD GRAM RGB565 logical-image comparison; not optical scanout measurement",
              "scenes": {}}
    for scene in ("smoke-fullscreen", "steam-fullscreen"):
        left_meta = json.loads((args.portrait / f"{scene}.json").read_text(encoding="utf-8"))
        right_meta = json.loads((args.flipped / f"{scene}.json").read_text(encoding="utf-8"))
        left = (args.portrait / f"{scene}.rgb565le").read_bytes()
        right = (args.flipped / f"{scene}.rgb565le").read_bytes()
        lc, rc = left_meta["context"], right_meta["context"]
        if (lc.get("scene") != scene or rc.get("scene") != scene
                or lc.get("frame") != rc.get("frame")
                or lc.get("width") != "240" or lc.get("height") != "320"
                or rc.get("width") != "240" or rc.get("height") != "320"
                or lc.get("orientation") != "portrait" or lc.get("rotation") != "0"
                or rc.get("orientation") != "portrait-flipped" or rc.get("rotation") != "2"
                or left_meta["firmware_sha256"] != right_meta["firmware_sha256"]
                or len(left) != 240 * 320 * 2 or len(right) != len(left)):
            raise ValueError(f"Incompatible portrait/flipped snapshot pair: {scene}")
        different = sum(left[i:i + 2] != right[i:i + 2] for i in range(0, len(left), 2))
        report["scenes"][scene] = {
            "firmware_sha256": left_meta["firmware_sha256"],
            "frame": int(lc["frame"]), "width": 240, "height": 320,
            "portrait_sha256": hashlib.sha256(left).hexdigest(),
            "portrait_flipped_sha256": hashlib.sha256(right).hexdigest(),
            "different_pixels": different,
        }
    output = args.output if args.output.is_absolute() else Path.cwd() / args.output
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(output)


if __name__ == "__main__":
    main()
