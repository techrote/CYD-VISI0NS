#!/usr/bin/env python3
"""Source-matched native 320x240 previews and full-frame host measurements."""
import argparse
import csv
import hashlib
import json
import subprocess
import tempfile
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

FAMILIES = {"voxelworld": (2, 1, 0), "tidelock": (2, 6, 4),
            "renaissance": (2, 6, 7), "expedition": (4, 0, 5),
            "atlas-celestial": (2, 1, 3), "atlas-biomes": (3, 7, 2), "atlas-voyager": (7, 4, 2),
            "strata-depths": (2, 1, 7), "strata-skyworks": (2, 7, 4), "strata-frontier": (3, 2, 1),
            "volume-relics": (2, 3, 5), "volume-life": (7, 2, 3), "volume-horizons": (4, 1, 1),
            "kinetic-cosmos": (2, 3, 5), "kinetic-life": (3, 7, 2), "kinetic-machina": (4, 3, 1),
            "aether-storm": (2, 6, 1), "aether-ecology": (7, 4, 2), "aether-cosmos": (1, 5, 1),
            "hydro-mirror": (2, 1, 6), "hydro-shoals": (2, 7, 5), "hydro-rivers": (2, 1, 4),
            "nimbus-skies": (2, 1, 6), "nimbus-climes": (2, 5, 7), "nimbus-expeditions": (2, 5, 1),
            "radiance-polar": (7, 3, 2), "radiance-nebula": (1, 5, 2), "radiance-expeditions": (7, 5, 1),
            "prism-gates": (2, 3, 5), "prism-life": (7, 4, 3), "prism-expeditions": (2, 5, 1),
            "prism-topology": (2, 3, 5), "prism-architecture": (1, 7, 3), "prism-harmonics": (2, 5, 7), "prism-voyages": (5, 3, 1),
            "prism-manifolds": (2, 3, 5), "prism-monuments": (1, 6, 4), "prism-resonance": (7, 2, 5), "prism-gravity": (2, 3, 1),
            "prism-polyhedra": (2, 3, 5), "prism-arcades": (1, 6, 4), "prism-fields": (7, 2, 5), "prism-infinity": (2, 3, 1),
            "prism-curvature": (2, 3, 5), "prism-megastructures": (1, 7, 2), "prism-weaves": (3, 5, 7), "prism-deepflight": (1, 5, 2),
            "prism-vector-assault": (2, 7, 1), "prism-tunnel-wars": (5, 7, 3), "prism-battlezone-horizons": (7, 1, 3), "prism-arcade-flux": (2, 5, 1),
            "prism-space-battle": (2, 1, 5), "prism-vector-racing": (7, 3, 2), "prism-vector-mazes": (7, 1, 5), "prism-planetary": (2, 3, 1),
            "vault-depths": (2, 1, 7), "vault-relics": (4, 2, 3), "vault-expeditions": (1, 2, 5), "vault-bastions": (2, 7, 3), "vault-machina": (1, 4, 3), "vault-living": (7, 2, 5), "vault-deepways": (1, 2, 5), "vault-skylines": (2, 7, 3), "vault-geology": (5, 2, 7), "vault-infrastructure": (1, 4, 3), "vault-xeno": (7, 2, 5), "vault-kinetic-machina": (1, 4, 3), "vault-transforming": (2, 7, 5), "vault-biomechanics": (7, 3, 5), "vault-dynamic-expeditions": (1, 4, 2), "vault-rapid-machina": (1, 4, 3), "vault-lean-monuments": (2, 7, 5), "vault-pulse-biomes": (7, 3, 5), "vault-velocity-descents": (1, 4, 2)}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--families", nargs="+", choices=tuple(FAMILIES), help="Limit this run to explicitly selected families")
    parser.add_argument("--contact-sheet", action="store_true", help="Create a labelled sheet of actual native PNGs")
    args = parser.parse_args()
    families = {name: FAMILIES[name] for name in dict.fromkeys(args.families or FAMILIES)}
    exe, out = args.exe.resolve(), args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    def invoke(*argv):
        result = subprocess.run([str(exe), *map(str, argv)], check=True, text=True, capture_output=True)
        return json.loads(result.stdout)
    catalog = invoke("list")
    if catalog["source_dirty"]:
        raise RuntimeError("clean source required")
    source = catalog["source"]
    def exact(receipt):
        if receipt["source"] != source or receipt["source_dirty"]:
            raise RuntimeError("source mismatch")
    manifest = {"source": source, "evidence": "native-host-only",
                "lcd_transfer": "NOT RUN", "scenes": []}
    for scene in catalog["scenes"]:
        ident = scene["id"]
        if ident not in families:
            continue
        for preset, palette in enumerate(families[ident]):
            stem = f"{ident}-{preset}"
            common = ["--scene", ident, "--preset", preset, "--palette", palette,
                      "--seed", scene["seed"], "--x", 0.5, "--y", 0.5]
            receipts, hashes = [], []
            with tempfile.TemporaryDirectory(prefix=stem) as td:
                tmp = Path(td)
                for compute in (0, 1):
                    ppm = tmp / f"{compute}.ppm"
                    receipt = invoke("render", *common, "--compute", compute, "--frames", 240, "--out", ppm)
                    exact(receipt)
                    if receipt["arena_bytes"] != (98400 if ident.startswith("prism-") else 99328 if ident.startswith("radiance-") else 100864 if ident.startswith("nimbus-") else 93184 if ident.startswith("hydro-") else 98560 if ident.startswith("aether-") else 101376):
                        raise RuntimeError("arena mismatch")
                    with Image.open(ppm) as im:
                        if im.size != (320, 240):
                            raise RuntimeError("unexpected native dimensions")
                        rgb = im.convert("RGB")
                        hashes.append(hashlib.sha256(rgb.tobytes()).hexdigest())
                        if compute == 1:
                            rgb.save(out / f"{stem}.png")
                    receipts.append(receipt)
                if hashes[0] != hashes[1] or any(receipts[0][k] != receipts[1][k] for k in ("state_hash", "frame_hash")):
                    raise RuntimeError(f"serial/parallel render mismatch: {stem}")
                cohorts = []
                for compute in (0, 1):
                    path = out / f"{stem}-compute{compute}.csv"
                    receipt = invoke("benchmark", *common, "--compute", compute, "--samples", 96,
                                     "--warmup", 30, "--out", path)
                    exact(receipt)
                    with path.open(newline="") as handle:
                        rows = list(csv.DictReader(handle))
                    if len(rows) != 96 or any(r["source"] != source for r in rows):
                        raise RuntimeError("incomplete benchmark")
                    cohorts.append({"receipt": receipt, "hashes": [r["frame_hash"] for r in rows]})
                if cohorts[0]["hashes"] != cohorts[1]["hashes"]:
                    raise RuntimeError(f"matched benchmark frame mismatch: {stem}")
                clip = None
                if ident in ("renaissance", "expedition") or ident.startswith(("atlas-", "strata-", "volume-", "kinetic-", "aether-", "hydro-", "nimbus-", "radiance-", "prism-", "vault-")):
                    is_descent = (ident, preset) in (("renaissance", 1), ("expedition", 0), ("atlas-voyager", 0), ("atlas-voyager", 2), ("strata-frontier", 2), ("volume-horizons", 2), ("kinetic-machina", 2), ("aether-cosmos", 2), ("hydro-rivers", 0), ("hydro-rivers", 1), ("hydro-rivers", 2), ("nimbus-expeditions", 0), ("nimbus-expeditions", 1), ("nimbus-expeditions", 2), ("radiance-expeditions", 0), ("radiance-expeditions", 1), ("radiance-expeditions", 2), ("prism-expeditions", 2), ("prism-voyages", 2), ("prism-gravity", 2), ("prism-infinity", 2), ("prism-deepflight", 2), ("prism-tunnel-wars", 0), ("prism-tunnel-wars", 1), ("prism-arcade-flux", 0), ("prism-arcade-flux", 2), ("prism-vector-racing", 0), ("prism-vector-racing", 2), ("prism-planetary", 0), ("prism-planetary", 2), ("vault-expeditions", 0), ("vault-expeditions", 1), ("vault-expeditions", 2), ("vault-deepways", 0), ("vault-deepways", 1), ("vault-deepways", 2), ("vault-skylines", 2), ("vault-infrastructure", 1), ("vault-xeno", 2), ("vault-dynamic-expeditions", 0), ("vault-dynamic-expeditions", 1), ("vault-dynamic-expeditions", 2), ("vault-velocity-descents", 0), ("vault-velocity-descents", 1), ("vault-velocity-descents", 2))
                    count, stride = (120, 16) if is_descent else (48, 6)
                    folder = tmp / "frames"
                    seq = invoke("sequence", *common, "--compute", 1, "--frames", count,
                                 "--warmup", 0, "--stride", stride, "--out", folder)
                    exact(seq)
                    paths = sorted(folder.glob("*.ppm"))
                    if len(paths) != count:
                        raise RuntimeError("incomplete sequence")
                    frames = []
                    for path in paths:
                        with Image.open(path) as im:
                            if im.size != (320, 240):
                                raise RuntimeError("sequence dimension mismatch")
                            frames.append(im.convert("RGB"))
                    clip = f"{stem}.webp"
                    durations = [((i+1)*stride*1000)//60-(i*stride*1000)//60 for i in range(count)]
                    frames[0].save(out / clip, save_all=True, append_images=frames[1:],
                                   duration=durations, loop=0, lossless=True)
                manifest["scenes"].append({"id": ident, "preset": preset, "name": scene["presets"][preset],
                    "native_png": f"{stem}.png", "animation": clip, "rgb_sha256": hashes[0],
                    "render_receipts": receipts, "benchmark_receipts": [c["receipt"] for c in cohorts]})
                print(f"PASS {stem}: native exact serial/parallel, 96 matched frames", flush=True)
    if len(manifest["scenes"]) != 3 * len(families):
        raise RuntimeError("missing native voxel presets")
    if args.contact_sheet:
        scenes = manifest["scenes"]
        cols, cell_w, cell_h = 3, 336, 276
        sheet = Image.new("RGB", (cols * cell_w, ((len(scenes) + cols - 1) // cols) * cell_h), "#101521")
        draw = ImageDraw.Draw(sheet)
        font = ImageFont.load_default()
        for index, row in enumerate(scenes):
            x, y = (index % cols) * cell_w + 8, (index // cols) * cell_h + 8
            with Image.open(out / row["native_png"]) as frame:
                sheet.paste(frame.convert("RGB"), (x, y))
            draw.text((x, y + 247), row["name"], fill="#e8eef7", font=font)
        sheet.save(out / "native-contact-sheet.png")
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
if __name__ == "__main__":
    main()
