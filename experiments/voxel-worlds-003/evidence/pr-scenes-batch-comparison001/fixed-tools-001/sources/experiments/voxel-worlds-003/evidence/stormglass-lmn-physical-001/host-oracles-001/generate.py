"""Exact native final-state references for the 30+96-frame physical campaign."""
from __future__ import annotations
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import sys
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[4]
PALETTES = {
    "stormglass-v2l": (2, 2, 1), "stormglass-v2m": (1, 1, 1),
    "stormglass-v2n": (2, 1, 7), "stormglass-v2l-reference": (2, 2, 1),
    "stormglass-v2l-visibility": (2, 2, 1),
    "stormglass-v2n-interleaved": (2, 1, 7), "stormglass-v2n-grouped4": (2, 1, 7),
}
FNV_OFFSET = 14695981039346656037
def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def fnv(data):
    value = FNV_OFFSET
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & ((1 << 64) - 1)
    return f"{value:016x}"
def rgb565(image):
    # Native PPM emits integer floor channel*255/max. Invert those exact maps;
    # reject any unsupported channel instead of approximating a rendered color.
    r5 = {n * 255 // 31: n for n in range(32)}
    g6 = {n * 255 // 63: n for n in range(64)}
    return b"".join(struct.pack("<H", (r5[r] << 11) | (g6[g] << 5) | r5[b])
                    for r, g, b in image.convert("RGB").getdata())
def load_fingerprint():
    spec = importlib.util.spec_from_file_location("firmware_fingerprint", ROOT / "tools/source_tree_fingerprint.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.source_tree_sha256(ROOT), module.source_tree_dirty(ROOT)
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--package", type=Path, required=True)
    args = parser.parse_args()
    exe = args.exe.resolve()
    package = json.loads((args.package / "manifest.json").read_text())
    tree, dirty = load_fingerprint()
    if tree != package["source_tree_sha256"] or dirty != package["source_dirty"]:
        raise ValueError("current firmware inputs differ from exact target package")
    records = []
    native_output = []
    for scene, palettes in PALETTES.items():
        for preset, palette in enumerate(palettes):
            stem = f"{scene}-p{preset}-f126"
            modes = []
            for compute in (0, 1):
                ppm = HERE / f"{stem}-c{compute}.ppm"
                argv = [str(exe), "render", "--scene", scene, "--preset", str(preset),
                        "--palette", str(palette), "--frames", "126", "--x", "0.5", "--y", "0.5",
                        "--compute", str(compute), "--out", str(ppm)]
                raw = subprocess.check_output(argv, cwd=ROOT, text=True)
                metadata = json.loads(raw)
                if metadata["scene"] != scene or metadata["steps"] != 126 or metadata["arena_bytes"] != 101376:
                    raise ValueError("native evaluator admission/step mismatch")
                if metadata["source"] != package["source_commit"][:12]:
                    raise ValueError("native evaluator source commit mismatch")
                with Image.open(ppm) as image:
                    if image.size != (320, 240): raise ValueError("not native resolution")
                    pixels = rgb565(image)
                    if len(pixels) != 153600 or fnv(pixels) != metadata["frame_hash"]:
                        raise ValueError("PPM channel inversion does not recover the exact hash")
                    if compute:
                        image.save(HERE / f"{stem}.png")
                        (HERE / f"{stem}.rgb565le").write_bytes(pixels)
                ppm.unlink()
                native_output.append({"command": argv, "stdout": metadata})
                modes.append(metadata)
            if any(modes[0][k] != modes[1][k] for k in ("frame_hash", "state_hash", "seed", "steps")):
                raise ValueError("native compute off/on differs")
            record = {k: modes[1][k] for k in ("scene", "preset", "palette", "seed", "steps", "arena_bytes", "frame_hash", "state_hash")}
            record.update({"params": [.5, .5], "horizon_row": -1, "hud": False,
                "compute_modes_match": [0, 1], "png": f"{stem}.png", "rgb565le": f"{stem}.rgb565le",
                "png_sha256": sha(HERE / f"{stem}.png"), "rgb565le_sha256": sha(HERE / f"{stem}.rgb565le")})
            records.append(record)
    index = {(r["scene"], r["preset"]): r for r in records}
    for primary, aliases in (("stormglass-v2l", ("stormglass-v2l-reference", "stormglass-v2l-visibility")),
                             ("stormglass-v2n", ("stormglass-v2n-interleaved", "stormglass-v2n-grouped4"))):
        for preset in range(3):
            for alias in aliases:
                if any(index[primary, preset][k] != index[alias, preset][k] for k in ("frame_hash", "state_hash", "rgb565le_sha256")):
                    raise ValueError("kernel/schedule alias does not match primary")
    sheet = Image.new("RGB", (960, 3 * 258), "#101316")
    draw = ImageDraw.Draw(sheet)
    for column, scene in enumerate(("stormglass-v2l", "stormglass-v2m", "stormglass-v2n")):
        for preset in range(3):
            row = index[scene, preset]
            draw.text((column * 320 + 4, preset * 258 + 3), f"{scene} preset{preset} /126 steps", fill="white")
            with Image.open(HERE / row["png"]) as image:
                sheet.paste(image, (column * 320, preset * 258 + 18))
    sheet.save(HERE / "primary-contact-sheet.png")
    manifest = {"scope": "NATIVE HOST SOFTWARE ORACLES; no LCD GRAM/optical/FPS result",
        "semantics": {"warmup_steps": 30, "measured_steps": 96, "total_App_steps": 126,
                      "last_FrameContext_frame": 125, "App_frame_after": 126, "horizon": "auto",
                      "hash": "FNV-1a64 over row-major little-endian RGB565; seed14695981039346656037; prime1099511628211"},
        "package_source_commit": package["source_commit"], "package_source_tree_sha256": tree,
        "firmware_inputs_dirty": dirty, "package_image_sha256": package["files"]["firmware/firmware.bin"]["sha256"],
        "native_executable": str(exe), "native_executable_sha256": sha(exe),
        "native_build": "MSVC19.38 Release C++17 /fp:precise; CMake VISIONS_STORMGLASS_LMN_EXPERIMENT=ON",
        "native_dirty_marker_note": "CMake marks entire git worktree dirty; unchanged firmware input fingerprint above binds code to target package.",
        "generator_sha256": sha(__file__), "records": records}
    (HERE / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf8")
    (HERE / "native-commands.jsonl").write_text("".join(json.dumps(row) + "\n" for row in native_output), encoding="utf8")
    print(f"PASS: {len(records)} scene/preset oracles,42 native compute comparisons; exact RGB565 reconstruction and all12 alias pairs match")
    for row in records:
        print(f"{row['scene']} p{row['preset']} frame={row['frame_hash']} state={row['state_hash']}")
if __name__ == "__main__": main()
