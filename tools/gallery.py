#!/usr/bin/env python3
"""Render real engine pixels into a review gallery; no synthetic scene imagery."""
from __future__ import annotations
import argparse
import hashlib
import html
import json
import shutil
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

PALETTES = {"ashfire": 1, "flowfield": 2, "attractor": 3, "organism": 7,
            "morphogen": 4, "excitable": 5, "voxel": 2, "glyphfall": 7,
            "spectral": 5, "fractal": 0, "kaleido": 3, "reticulum": 2, "fluid": 5}

def palette_for(scene: str, preset: int = 0) -> int:
    if scene == "voxelworld":
        return (2, 1, 0)[preset % 3]
    if scene == "renaissance":
        return (2, 6, 7)[preset % 3]
    if scene == "expedition":
        return (4, 0, 5)[preset % 3]
    if scene == "atlas-celestial":
        return (2, 1, 3)[preset % 3]
    if scene == "atlas-biomes":
        return (3, 7, 2)[preset % 3]
    if scene == "atlas-voyager":
        return (7, 4, 2)[preset % 3]
    if scene == "strata-depths":
        return (2, 1, 7)[preset % 3]
    if scene == "strata-skyworks":
        return (2, 7, 4)[preset % 3]
    if scene == "strata-frontier":
        return (3, 2, 1)[preset % 3]
    if scene == "volume-relics":
        return (2, 3, 5)[preset % 3]
    if scene == "volume-life":
        return (7, 2, 3)[preset % 3]
    if scene == "volume-horizons":
        return (4, 1, 1)[preset % 3]
    if scene == "kinetic-cosmos":
        return (2, 3, 5)[preset % 3]
    if scene == "kinetic-life":
        return (3, 7, 2)[preset % 3]
    if scene == "kinetic-machina":
        return (4, 3, 1)[preset % 3]
    if scene == "aether-storm":
        return (2, 6, 1)[preset % 3]
    if scene == "aether-ecology":
        return (7, 4, 2)[preset % 3]
    if scene == "aether-cosmos":
        return (1, 5, 1)[preset % 3]
    if scene == "hydro-mirror":
        return (2, 1, 6)[preset % 3]
    if scene == "hydro-shoals":
        return (2, 7, 5)[preset % 3]
    if scene == "hydro-rivers":
        return (2, 1, 4)[preset % 3]
    if scene == "nimbus-skies":
        return (2, 1, 6)[preset % 3]
    if scene == "nimbus-climes":
        return (2, 5, 7)[preset % 3]
    if scene == "nimbus-expeditions":
        return (2, 5, 1)[preset % 3]
    if scene == "radiance-polar":
        return (7, 3, 2)[preset % 3]
    if scene == "radiance-nebula":
        return (1, 5, 2)[preset % 3]
    if scene == "radiance-expeditions":
        return (7, 5, 1)[preset % 3]
    if scene == "prism-gates":
        return (2, 3, 5)[preset % 3]
    if scene == "prism-life":
        return (7, 4, 3)[preset % 3]
    if scene == "prism-expeditions":
        return (2, 5, 1)[preset % 3]
    if scene == "prism-topology":
        return (2, 3, 5)[preset % 3]
    if scene == "prism-architecture":
        return (1, 7, 3)[preset % 3]
    if scene == "prism-harmonics":
        return (2, 5, 7)[preset % 3]
    if scene == "prism-voyages":
        return (5, 3, 1)[preset % 3]
    if scene == "prism-manifolds":
        return (2, 3, 5)[preset % 3]
    if scene == "prism-monuments":
        return (1, 6, 4)[preset % 3]
    if scene == "prism-resonance":
        return (7, 2, 5)[preset % 3]
    if scene == "prism-gravity":
        return (2, 3, 1)[preset % 3]
    if scene == "prism-polyhedra":
        return (2, 3, 5)[preset % 3]
    if scene == "prism-arcades":
        return (1, 6, 4)[preset % 3]
    if scene == "prism-fields":
        return (7, 2, 5)[preset % 3]
    if scene == "prism-infinity":
        return (2, 3, 1)[preset % 3]
    if scene == "prism-curvature":
        return (2, 3, 5)[preset % 3]
    if scene == "prism-megastructures":
        return (1, 7, 2)[preset % 3]
    if scene == "prism-weaves":
        return (3, 5, 7)[preset % 3]
    if scene == "prism-deepflight":
        return (1, 5, 2)[preset % 3]
    if scene == "prism-vector-assault":
        return (2, 7, 1)[preset % 3]
    if scene == "prism-tunnel-wars":
        return (5, 7, 3)[preset % 3]
    if scene == "prism-battlezone-horizons":
        return (7, 1, 3)[preset % 3]
    if scene == "prism-arcade-flux":
        return (2, 5, 1)[preset % 3]
    if scene == "prism-space-battle":
        return (2, 1, 5)[preset % 3]
    if scene == "prism-vector-racing":
        return (7, 3, 2)[preset % 3]
    if scene == "prism-vector-mazes":
        return (7, 1, 5)[preset % 3]
    if scene == "prism-planetary":
        return (2, 3, 1)[preset % 3]
    if scene == "vault-depths":
        return (2, 1, 7)[preset % 3]
    if scene == "vault-relics":
        return (4, 2, 3)[preset % 3]
    if scene == "vault-expeditions":
        return (1, 2, 5)[preset % 3]
    if scene == "vault-bastions":
        return (2, 7, 3)[preset % 3]
    if scene == "vault-machina":
        return (1, 4, 3)[preset % 3]
    if scene == "vault-living":
        return (7, 2, 5)[preset % 3]
    if scene == "vault-deepways":
        return (1, 2, 5)[preset % 3]
    if scene == "vault-skylines":
        return (2, 7, 3)[preset % 3]
    if scene == "vault-geology":
        return (5, 2, 7)[preset % 3]
    if scene == "vault-infrastructure":
        return (1, 4, 3)[preset % 3]
    if scene == "vault-xeno":
        return (7, 2, 5)[preset % 3]
    if scene == "vault-kinetic-machina":
        return (1, 4, 3)[preset % 3]
    if scene == "vault-transforming":
        return (2, 7, 5)[preset % 3]
    if scene == "vault-biomechanics":
        return (7, 3, 5)[preset % 3]
    if scene == "vault-dynamic-expeditions":
        return (1, 4, 2)[preset % 3]
    if scene == "vault-velocity-machina":
        return (1, 4, 3)[preset % 3]
    if scene == "vault-adaptive-structures":
        return (2, 7, 5)[preset % 3]
    if scene == "vault-rapid-biosystems":
        return (7, 3, 5)[preset % 3]
    if scene == "vault-fast-descents":
        return (1, 4, 2)[preset % 3]
    return PALETTES.get(scene, 0)

def invoke(exe: Path, *args: object) -> dict:
    p = subprocess.run([str(exe), *map(str, args)], check=True, capture_output=True, text=True)
    return json.loads(p.stdout)

def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--steps", type=int, default=240)
    parser.add_argument("--no-animation", action="store_true")
    args = parser.parse_args()
    exe, out = args.exe.resolve(), args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    executable_sha256 = hashlib.sha256(exe.read_bytes()).hexdigest()
    catalog = invoke(exe, "list")
    scenes = catalog["scenes"]
    def render(task: tuple[dict, int]) -> dict:
        scene, preset = task
        name = f'{scene["id"]}-{preset}'
        ppm = out / f"{name}.ppm"
        steps = max(args.steps, 600) if scene["id"] in ("morphogen", "organism") else args.steps
        receipt = invoke(exe, "render", "--scene", scene["id"], "--preset", preset,
                         "--palette", palette_for(scene["id"], preset), "--frames", steps,
                         "--seed", scene["seed"], "--out", ppm)
        if receipt["source"]!=catalog["source"] or receipt["source_dirty"] is not catalog["source_dirty"]:
            raise ValueError("Renderer identity changed during gallery generation")
        image = Image.open(ppm).convert("RGB")
        png = out / f"{name}.png"
        # Keep byte-stable existing PNGs when only the Pillow encoder version
        # changed. Pixel content remains the authority for reuse.
        preserve = False
        if png.exists():
            with Image.open(png) as existing:
                preserve = existing.size == image.size and existing.convert("RGB").tobytes() == image.tobytes()
        if not preserve:
            image.save(png)
        ppm.unlink()
        receipt.update(file=png.name, png_sha256=hashlib.sha256(png.read_bytes()).hexdigest())
        return receipt
    with ThreadPoolExecutor(max_workers=4) as pool:
        receipts = list(pool.map(render, [(s, p) for s in scenes for p in range(3)]))
    animations = []
    if not args.no_animation:
        for scene in scenes:
            # A failed previous generation must not supply stale extra frames.
            folder = Path(tempfile.mkdtemp(prefix="_frames_"+scene["id"]+"_",dir=out))
            steps = max(args.steps, 600) if scene["id"] in ("morphogen", "organism") else args.steps
            if scene["id"] == "organism": steps = 0  # Show growth before the finite population cap.
            # Its four-state automaton can alias almost completely at stride4.
            stride = 5 if scene["id"] == "excitable" else 4
            invoke(exe, "sequence", "--scene", scene["id"], "--palette", palette_for(scene["id"]),
                   "--seed", scene["seed"], "--frames", 36, "--stride", stride, "--warmup", steps, "--out", folder)
            frames = [Image.open(f).convert("RGB") for f in sorted(folder.glob("*.ppm"))]
            if len(frames)!=36: raise ValueError("Incomplete or unexpected animation sample count")
            # Animated WebP preserves the renderer's RGB565-expanded colours.
            # A GIF would impose an additional 256-colour palette per frame.
            # Distribute integer milliseconds for the selected 60Hz model-step
            # stride without cumulative drift or duplicate-frame loss.
            encoded, durations = [], []
            for index, frame in enumerate(frames):
                duration = ((index+1)*stride*1000)//60-(index*stride*1000)//60
                if encoded and frame.tobytes() == encoded[-1].tobytes():
                    durations[-1] += duration
                else:
                    encoded.append(frame)
                    durations.append(duration)
            path = out / f'{scene["id"]}.webp'
            encoded[0].save(path, save_all=True, append_images=encoded[1:],
                            duration=durations, loop=0, lossless=True, quality=100, method=4)
            with Image.open(path) as decoded:
                if decoded.n_frames != len(encoded):
                    raise ValueError(f"Animation frame count changed: {scene['id']}")
                for index, expected in enumerate(encoded):
                    decoded.seek(index)
                    pixels = decoded.convert("RGB")
                    if pixels.tobytes() != expected.tobytes():
                        raise ValueError(f"Animation RGB changed: {scene['id']} frame {index}")
                    if decoded.n_frames > 1 and decoded.info.get("duration") != durations[index]:
                        raise ValueError(f"Animation timing changed: {scene['id']} frame {index}")
            animations.append({"scene": scene["id"], "file": path.name,
                               "frames_generated": len(frames), "frames_encoded": len(encoded),
                               "simulation_stride": stride, "warmup_steps": steps,
                               "loop_duration_ms": sum(durations), "durations_ms": durations,
                               "lossless_rgb_verified": True,
                               "frame_rgb_sha256": [hashlib.sha256(f.tobytes()).hexdigest() for f in frames],
                               "sha256": hashlib.sha256(path.read_bytes()).hexdigest()})
            shutil.rmtree(folder)
    # Pixel-exact screenshots, enlarged only in the contact sheet for readability.
    columns, tile_w, tile_h, margin = 4, 320, 288, 20
    rows = (len(scenes) + columns - 1) // columns
    sheet = Image.new("RGB", (margin + columns*(tile_w+margin), 112 + rows*(tile_h+margin)), "#080d17")
    draw = ImageDraw.Draw(sheet)
    try:
        font = ImageFont.truetype("DejaVuSans.ttf", 16)
        small = ImageFont.truetype("DejaVuSans.ttf", 12)
        title = ImageFont.truetype("DejaVuSans.ttf", 34)
    except OSError:
        font = small = title = ImageFont.load_default()
    draw.text((margin, 20), "CYD-VISI0NS", fill="#a5f2d5", font=title)
    draw.text((margin, 66), "CLASSIC ESP32  /  320 x 240  /  NATIVE RGB565 PREVIEWS  /  PHYSICAL EVALUATION PENDING", fill="#92a9bb", font=small)
    for index, scene in enumerate(scenes):
        x = margin + (index % columns)*(tile_w+margin)
        y = 102 + (index // columns)*(tile_h+margin)
        sheet.paste(Image.open(out / f'{scene["id"]}-0.png'), (x, y))
        draw.text((x, y+247), scene["name"], fill="#e5f2f5", font=font)
        draw.text((x, y+269), scene["family"], fill="#88a0b4", font=small)
    sheet.save(out / "contact-sheet.png")
    if hashlib.sha256(exe.read_bytes()).hexdigest()!=executable_sha256:
        raise ValueError("Renderer executable changed during gallery generation")
    manifest = {"schema": 1, "evidence": "native-host-rendering", "source": catalog["source"],
                "renderer_executable_sha256": executable_sha256,
                "source_dirty": catalog["source_dirty"], "build_identity": catalog["build_identity"],
                "physical_qualification": "NOT-RUN", "scenes": scenes, "frames": receipts, "animations": animations}
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    cards = []
    animation_by_id = {animation["scene"]:animation for animation in animations}
    for s in scenes:
        ident = html.escape(s["id"])
        variants = "".join(f'<figure><img loading="lazy" src="{ident}-{p}.png" alt="{html.escape(s["presets"][p])}"><figcaption>{html.escape(s["presets"][p])}</figcaption></figure>' for p in range(3))
        animation = animation_by_id.get(s["id"])
        motion_label = (f'{animation["loop_duration_ms"]/1000:g}-second sampled loop · '
                        f'{animation["simulation_stride"]} model steps/sample · '
                        f'{animation["warmup_steps"]} warmup steps') if animation else ''
        moving = (f'<figure><img loading="lazy" class="motion" src="{ident}-0.png" data-motion="{ident}.webp" '
                  f'data-still="{ident}-0.png" alt="{ident} motion preview"><figcaption>'
                  f'{html.escape(s["presets"][0])} · {motion_label}</figcaption></figure>') if animation else ""
        palette_label = ("/".join(str(palette_for(s["id"], preset)) for preset in range(3))
                         if s["id"] in ("voxelworld", "renaissance", "expedition", "atlas-celestial", "atlas-biomes", "atlas-voyager", "strata-depths", "strata-skyworks", "strata-frontier", "volume-relics", "volume-life", "volume-horizons", "kinetic-cosmos", "kinetic-life", "kinetic-machina", "aether-storm", "aether-ecology", "aether-cosmos", "hydro-mirror", "hydro-shoals", "hydro-rivers", "nimbus-skies", "nimbus-climes", "nimbus-expeditions", "radiance-polar", "radiance-nebula", "radiance-expeditions", "prism-gates", "prism-life", "prism-expeditions", "prism-topology", "prism-architecture", "prism-harmonics", "prism-voyages", "prism-manifolds", "prism-monuments", "prism-resonance", "prism-gravity", "prism-polyhedra", "prism-arcades", "prism-fields", "prism-infinity", "prism-curvature", "prism-megastructures", "prism-weaves", "prism-deepflight", "prism-vector-assault", "prism-tunnel-wars", "prism-battlezone-horizons", "prism-arcade-flux", "prism-space-battle", "prism-vector-racing", "prism-vector-mazes", "prism-planetary", "vault-depths", "vault-relics", "vault-expeditions", "vault-bastions", "vault-machina", "vault-living", "vault-deepways", "vault-skylines", "vault-geology", "vault-infrastructure", "vault-xeno", "vault-kinetic-machina", "vault-transforming", "vault-biomechanics", "vault-dynamic-expeditions", "vault-velocity-machina", "vault-adaptive-structures", "vault-rapid-biosystems", "vault-fast-descents") else str(palette_for(s["id"])))
        cards.append(f'<section id="{ident}"><h2>{html.escape(s["name"])}</h2><p>{html.escape(s["family"])} · {s["arena_budget"]:,} byte arena budget · seed {s["seed"]} · palette(s) {palette_label}</p><p>{html.escape(s.get("description", ""))}</p><div class="variants">{variants}{moving}</div><p>Controls: {html.escape(s["param_x"])} / {html.escape(s["param_y"])}</p></section>')
    navigation = ''.join(f'<a href="#{html.escape(s["id"])}">{html.escape(s["name"])}</a>' for s in scenes)
    identity = f'Source {html.escape(catalog["source"])} · ' + ('working tree' if catalog['source_dirty'] else 'committed build')
    motion_control = '<button id="motion" type="button" aria-pressed="false">Show motion previews</button>' if animations else ''
    document = '''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>CYD-VISI0NS gallery</title><style>
body{margin:0;background:#080d17;color:#e5f2f5;font:16px system-ui;line-height:1.6}
main{max-width:1420px;margin:auto;padding:24px 32px}h1{font-size:clamp(36px,6vw,72px);letter-spacing:-.04em;color:#a5f2d5;margin:0}
h2{margin:0}p{color:#9cb1c4}.intro{max-width:970px}section{padding:26px 0;border-top:1px solid #203044}
.variants{display:flex;gap:16px;flex-wrap:wrap}figure{margin:0;width:320px;max-width:100%}
img{width:320px;max-width:100%;height:auto;image-rendering:pixelated;border-radius:4px}
figcaption{font-size:13px;color:#b8c9d6}a{color:#a5f2d5}.motion{outline:1px solid #477b70}
nav{display:flex;flex-wrap:wrap;gap:8px;margin:24px 0}nav a,button{border:1px solid #365763;background:#101f2d;border-radius:5px;padding:5px 10px;text-decoration:none}
nav a{font-size:13px}button{color:#a5f2d5;font:inherit;cursor:pointer}.identity{font-size:13px;color:#8ca6b9}
details{max-width:970px;color:#9cb1c4;font-size:14px}summary{color:#a5f2d5;cursor:pointer}details p{margin:8px 0}
@media(max-width:600px){main{padding:20px}nav{flex-wrap:nowrap;overflow-x:auto;margin:16px 0;padding-bottom:6px}nav a{flex:none}section{padding:20px 0}}
</style><main><h1>CYD-VISI0NS</h1><p class="intro">Distinct small worlds for a 320 × 240 screen.
Deterministic captures from the portable C++ renderer.</p><details><summary>About these previews</summary><p>
Each lossless animation records its model-step stride and warmup, then loops back to its recorded beginning.
The interactive native viewer continues evolving without that reset. Classic ESP32 performance and physical display
quality await owner evaluation.</p></details>'''
    document += f'<p class="identity">{identity} · physical qualification NOT-RUN</p><p><a href="contact-sheet.png">Contact sheet</a> · <a href="manifest.json">Exact seeds, hashes and resource receipts</a></p>'
    document += motion_control + '<nav aria-label="Specimens">' + navigation + '</nav>' + ''.join(cards)
    document += '''</main><script>
const button = document.getElementById('motion');
if (button) {
  let enabled = !window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  function applyMotion() {
    document.querySelectorAll('img[data-motion]').forEach(image => {
      image.src = enabled ? image.dataset.motion : image.dataset.still;
    });
    button.textContent = enabled ? 'Show reference stills' : 'Show motion previews';
    button.setAttribute('aria-pressed', String(enabled));
  }
  button.addEventListener('click', () => { enabled = !enabled; applyMotion(); });
  applyMotion();
}
</script></html>'''
    (out / "index.html").write_text(document, encoding="utf-8")
    print(json.dumps({"gallery": str(out), "scenes": len(scenes), "presets": len(receipts), "animations": len(animations)}))

if __name__ == "__main__":
    main()
