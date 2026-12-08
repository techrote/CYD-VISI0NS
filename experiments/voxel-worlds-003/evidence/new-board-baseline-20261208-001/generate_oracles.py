"""Generate exact 126-step RGB565 endpoint oracles using the retained native exe."""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import struct
import subprocess

from PIL import Image

import capture as rig


def rgb565(image: Image.Image) -> bytes:
    red = {n * 255 // 31: n for n in range(32)}
    green = {n * 255 // 63: n for n in range(64)}
    return b"".join(struct.pack("<H", (red[r] << 11) | (green[g] << 5) | red[b])
                    for r, g, b in image.convert("RGB").getdata())


def current_firmware_fingerprint() -> tuple[str, bool]:
    source = rig.ROOT / "tools/source_tree_fingerprint.py"
    import importlib.util
    spec = importlib.util.spec_from_file_location("new_board_source_fingerprint", source)
    rig.demand(spec is not None and spec.loader is not None, "firmware source fingerprint helper unavailable")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.source_tree_sha256(rig.ROOT), module.source_tree_dirty(rig.ROOT)


def generate(exe: Path, output: Path) -> dict:
    package = rig.load_package()
    installation = rig.load_install_receipt(package=package)
    exe = exe.resolve()
    rig.demand(exe == rig.NATIVE_EXE.resolve(), "only the retained source-244 native executable is admitted")
    rig.demand(rig.sha256(exe) == rig.NATIVE_EXE_SHA256, "retained native executable SHA differs")
    tree, dirty = current_firmware_fingerprint()
    rig.demand(tree == rig.SOURCE_TREE and dirty is False,
               "current firmware input fingerprint is not the clean source-244 package tree")
    output = output.resolve()
    rig.demand(output.is_relative_to(rig.HERE), "oracle output must remain under new-board evidence")
    rig.demand(output == (rig.HERE / "native-oracles-002").resolve(),
               "oracle generator writes only the reserved new-board oracle directory")
    output.mkdir(parents=True, exist_ok=False)

    records = []
    command_rows = []
    native_dirty = None
    native_identity = None
    for case in rig.CASES:
        stem = f"{case['scene']}-p{case['preset']}-pal{case['palette']}-s{case['seed']}-f126"
        modes = []
        for compute in (0, 1):
            ppm = output / f"{stem}-c{compute}.ppm"
            command = [str(exe), "render", "--scene", case["scene"], "--preset", str(case["preset"]),
                       "--palette", str(case["palette"]), "--seed", str(case["seed"]), "--frames", "126",
                       "--x", "0.5", "--y", "0.5", "--compute", str(compute), "--out", str(ppm)]
            stdout = subprocess.check_output(command, cwd=rig.ROOT, text=True)
            metadata = json.loads(stdout)
            rig.demand(isinstance(metadata, dict) and metadata.get("schema") == 1 and
                       metadata.get("evidence") == "native-host", "native evaluator evidence marker differs")
            for field, expected in (("scene", case["scene"]), ("preset", case["preset"]),
                                    ("palette", case["palette"]), ("seed", case["seed"]),
                                    ("steps", 126), ("model", "default"), ("compute", bool(compute)),
                                    ("arena_bytes", case["arena_bytes"])):
                rig._exact(metadata, field, expected, "native evaluator metadata")
            rig.demand(metadata.get("source") == rig.SOURCE_COMMIT[:12] and
                       type(metadata.get("source_dirty")) is bool and
                       metadata.get("build_identity") ==
                       f"VISIONS_BUILD:{rig.SOURCE_COMMIT[:12]}:{'dirty' if metadata['source_dirty'] else 'clean'}:{rig.SOURCE_TREE}",
                       "native evaluator source/tree marker differs from package")
            if native_dirty is None:
                native_dirty = metadata["source_dirty"]
                native_identity = metadata["build_identity"]
            else:
                rig.demand(metadata["source_dirty"] is native_dirty and
                           metadata["build_identity"] == native_identity,
                           "native executable identity changed between oracle calls")
            for field in ("frame_hash", "state_hash"):
                rig.demand(isinstance(metadata.get(field), str) and rig.HEX16.fullmatch(metadata[field]),
                           "native endpoint hash malformed: " + field)
            with Image.open(ppm) as image:
                pixels = rgb565(image)
                rig.demand(image.size == (320, 240) and len(pixels) == 153600,
                           "native oracle is not a native-size RGB565 frame")
                rig.demand(rig.fnv64(pixels) == metadata["frame_hash"],
                           "native PPM reconstruction differs from its software frame hash")
                if compute:
                    png_name = stem + ".png"
                    image.save(output / png_name)
                    raw_name = stem + ".rgb565le"
                    (output / raw_name).write_bytes(pixels)
            ppm.unlink()
            modes.append(metadata)
            command_rows.append(dict(command=command, stdout=metadata))
        rig.demand(all(modes[0].get(field) == modes[1].get(field)
                       for field in ("seed", "steps", "frame_hash", "state_hash")),
                   "native compute 0/1 endpoint oracles differ")
        row = dict(scene=case["scene"], preset=case["preset"], palette=case["palette"],
                   seed=case["seed"], steps=126, arena_bytes=case["arena_bytes"],
                   frame_hash=modes[1]["frame_hash"], state_hash=modes[1]["state_hash"],
                   params=[0.5, 0.5], horizon_row=-1, hud=False, compute_modes_match=[0, 1],
                   png=stem + ".png", rgb565le=stem + ".rgb565le",
                   png_sha256=rig.sha256(output / (stem + ".png")),
                   rgb565le_sha256=rig.sha256(output / (stem + ".rgb565le")))
        records.append(row)

    rig.demand(current_firmware_fingerprint() == (tree, dirty),
               "firmware source inputs changed while generating native oracles")
    command_log = output / "native-commands.jsonl"
    command_log.write_text("".join(json.dumps(row, separators=(",", ":")) + "\n"
                                 for row in command_rows), encoding="utf-8", newline="\n")
    manifest = dict(
        schema=1,
        scope="NATIVE HOST SOFTWARE ORACLES; no physical FPS/LCD/optical result",
        profile="fixed-N1", samples=96, warmup_frames=30, endpoint_app_steps=126,
        target_mac=rig.MAC,
        package_source_commit=package["source_commit"],
        package_source_tree_sha256=tree,
        package_image_sha256=package["image_sha256"],
        package_manifest_sha256=package["manifest_sha256"],
        firmware_source_fingerprint=tree,
        firmware_inputs_dirty=dirty,
        native_executable=str(exe),
        native_executable_sha256=rig.sha256(exe),
        native_source_dirty=native_dirty,
        native_build_identity=native_identity,
        native_commands_sha256=rig.sha256(command_log),
        installation_receipt=installation,
        generated_utc=datetime.now(timezone.utc).isoformat(),
        records=records,
    )
    with (output / "manifest.json").open("x", encoding="utf-8", newline="\n") as stream:
        json.dump(manifest, stream, indent=2)
        stream.write("\n")
    validated, index, record = rig.load_native_manifest(output / "manifest.json", package)
    rig.demand(validated["native_build_identity"] == native_identity and len(index) == 3,
               "generated oracle manifest failed its admission round trip")
    print(f"PASS: generated {len(records)} exact 126-step endpoint oracles; no hardware accessed")
    return manifest


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, default=rig.NATIVE_EXE)
    parser.add_argument("--output", type=Path, default=rig.HERE / "native-oracles-002")
    args = parser.parse_args()
    generate(args.exe, args.output)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
