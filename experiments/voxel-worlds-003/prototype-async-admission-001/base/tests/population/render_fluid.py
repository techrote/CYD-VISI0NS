#!/usr/bin/env python3
"""Reproduce the fluid comparison from actual C++ renderer output."""
from __future__ import annotations
import argparse
import hashlib
import html
import json
import subprocess
import tempfile
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

NAMES = ('Thermal plumes', 'Counter-rotors', 'Shear tapestry')
MODELS = ('first-order', 'bounded-maccormack')
TIMES = (0, 60, 180, 600, 1200)


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verify_movie(path: Path, expected: list[str]) -> dict:
    cursor = 0
    duration = 0
    with Image.open(path) as movie:
        for index in range(movie.n_frames):
            movie.seek(index)
            pixels = movie.convert('RGB')
            assert pixels.size == (320, 240)
            elapsed = int(movie.info['duration'])
            assert elapsed > 0 and elapsed % 50 == 0
            digest = hashlib.sha256(pixels.tobytes()).hexdigest()
            repeats = elapsed // 50
            assert expected[cursor:cursor + repeats] == [digest] * repeats
            cursor += repeats
            duration += elapsed
        decoded_frames = movie.n_frames
    assert cursor == len(expected) and duration == len(expected) * 50
    return {'decoded_frames': decoded_frames, 'decoded_duration_ms': duration,
            'decoded_rgb': 'EXACT_MATCH_ALL_SOURCE_FRAMES'}


def run_cohort(exe: Path, out: Path, model: str) -> tuple[list, list]:
    captures = []
    with tempfile.TemporaryDirectory(prefix='_fluid_raw_', dir=out) as temporary:
        raw = Path(temporary)
        command = [str(exe), '--gallery', str(raw)]
        if model == 'first-order':
            command += ['--first-order']
        run = subprocess.run(command, check=True, capture_output=True, text=True, encoding='utf-8', timeout=600)
        records = [json.loads(line) for line in run.stdout.splitlines() if line.strip()]
        assert records[0]['dye_model'] == model
        assert {(r['preset'], r['step']) for r in records if r.get('check') == 'scene'} == {
            (preset, step) for preset in range(3) for step in TIMES}
        (out / f'{model}.jsonl').write_text(run.stdout, encoding='utf-8')
        for path in sorted(raw.glob('*.ppm')):
            if '-motion-' in path.name:
                continue
            with Image.open(path) as source:
                pixels = source.convert('RGB')
                assert pixels.size == (320, 240)
                target = out / f'{model}-{path.stem}.png'
                pixels.save(target, compress_level=9)
                captures.append({'file': target.name, 'sha256': sha(target),
                                 'rgb_sha256': hashlib.sha256(pixels.tobytes()).hexdigest()})
        for preset in range(3):
            frames = []
            for frame in range(40):
                with Image.open(raw / f'fluid-{preset}-motion-{frame}.ppm') as source:
                    frames.append(source.convert('RGB'))
            target = out / f'{model}-fluid-{preset}.webp'
            frames[0].save(target, save_all=True, append_images=frames[1:], lossless=True,
                           duration=50, loop=0, method=6)
            hashes = [hashlib.sha256(f.tobytes()).hexdigest() for f in frames]
            decoded = verify_movie(target, hashes)
            captures.append({'file': target.name, 'sha256': sha(target), 'lossless': True,
                             'updates': list(range(183, 301, 3)), 'palette': 5,
                             'model_update_hz': 60, 'sample_duration_ms': 50,
                             'frame_rgb_sha256': hashes, **decoded})
    return records, captures


def compose(out: Path) -> None:
    try:
        font = ImageFont.truetype('DejaVuSans.ttf', 15)
        title = ImageFont.truetype('DejaVuSans.ttf', 20)
    except OSError:
        font = ImageFont.load_default()
        title = font
    sheet = Image.new('RGB', (1000, 856), '#0b121c')
    draw = ImageDraw.Draw(sheet)
    draw.text((12, 8), 'FLUID / pressure, transport and recovered detail', font=title, fill='#d5e9e6')
    columns = (('first-order', 600), ('bounded-maccormack', 600), ('bounded-maccormack', 1200))
    for preset, name in enumerate(NAMES):
        for column, (model, step) in enumerate(columns):
            x, y = 10 + column * 330, 55 + preset * 266
            label = f'{name} / {"first" if model == "first-order" else "corrected"} / {step}'
            draw.text((x, y - 20), label, font=font, fill='#b5cdd4')
            with Image.open(out / f'{model}-fluid-{preset}-{step}.png') as image:
                sheet.paste(image, (x, y))
    sheet.save(out / 'contact-sheet.png')


def page(out: Path) -> None:
    sections = []
    for preset, name in enumerate(NAMES):
        figures, movies = [], []
        for model in MODELS:
            figures.append(f'<figure><img class="still" data-model="{model}" data-preset="{preset}" '
                           f'src="{model}-fluid-{preset}-600.png" alt="{html.escape(name + ": " + model)}">'
                           f'<figcaption>{model}</figcaption></figure>')
            movies.append(f'<figure><img loading="lazy" src="{model}-fluid-{preset}.webp" '
                          f'alt="{html.escape(name + " motion: " + model)}"><figcaption>{model} / updates 183–300</figcaption></figure>')
        sections.append(f'<section><h2>{html.escape(name)}</h2><div class="pair">' + ''.join(figures) +
                        '</div><details><summary>Compare motion</summary><div class="pair">' + ''.join(movies) + '</div></details></section>')
    options = ''.join(f'<option value="{step}"' + (' selected' if step == 600 else '') + f'>{step} updates</option>' for step in TIMES)
    content = '''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>CYD-VISI0NS fluid experiment</title><style>
body{margin:0;background:#0b121c;color:#d5e9e6;font:16px/1.6 system-ui}main{max-width:1050px;margin:auto;padding:28px}
h1{font-size:clamp(28px,4vw,48px);margin:0}p{max-width:950px;color:#b0c6d0}a{color:#93dccb}.pair{display:flex;flex-wrap:wrap;gap:22px}
figure{width:320px;max-width:100%;margin:0}img{width:100%;height:auto;image-rendering:pixelated}figcaption{color:#afc4cf}
section{border-top:1px solid #29414f;margin-top:26px}details{margin-top:18px}select{font:inherit;color:inherit;background:#172b36;padding:5px}
</style><main><h1>FLUID / pressure and transported dye</h1>
<p>Actual 320 × 240 output from a 64 × 48 periodic staggered fluid grid. Six FP32 planes and two byte planes
use 79,872 bytes. Velocities advect themselves and undergo twenty weighted-Jacobi pressure iterations per update.
Initial fields are analytically seeded with no hidden simulation warm-up.</p>
<p>Corrected dye clamps to the original departure neighbourhood and reuses an existing float work plane.
Both models quantise dye to eight bits. The fixed twenty-step smooth-transport test has RMS error 18.44 byte levels
for first order and 11.13 for correction. This is a cohort result, not a general convergence guarantee.</p>
<p>Thermal plumes couple dye to buoyancy. The other presets have exactly matched velocity hashes between models
at all ten snapshots, isolating transported dye quality. Numerical diffusion and finite projection residual remain.</p>
<p>Native qualification does not establish physical LCD quality or classic ESP32 speed. Physical evaluation: NOT-RUN.</p>
<p>Motion samples every three updates at a nominal sixty model updates per second. Each captured frame lasts 50 ms;
all decoded animation pixels and durations are verified against their source frames.</p>
<p><a href="manifest.json">Configuration, metrics and hashes</a> · <a href="contact-sheet.png">Contact sheet</a> ·
<a href="first-order.jsonl">First-order log</a> · <a href="bounded-maccormack.jsonl">Corrected log</a></p>
<p><label>Snapshot: <select id="time">'''
    content += options + '</select></label></p>' + ''.join(sections)
    content += '''</main><script>document.getElementById('time').addEventListener('change',function(){
const time=this.value;document.querySelectorAll('.still').forEach(function(image){
image.src=image.dataset.model+'-fluid-'+image.dataset.preset+'-'+time+'.png';});});</script></html>'''
    (out / 'index.html').write_text(content, encoding='utf-8')


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    exe, out = args.exe.resolve(), args.out.resolve()
    if not exe.is_file():
        raise SystemExit(f'Missing fluid qualification executable: {exe}')
    out.mkdir(parents=True, exist_ok=True)
    cohorts, captures = {}, []
    for model in MODELS:
        records, images = run_cohort(exe, out, model)
        cohorts[model] = records
        captures.extend(images)
    rows = {model: {(r['preset'], r['step']): r for r in records if r.get('check') == 'scene'}
            for model, records in cohorts.items()}
    assert all(rows[MODELS[0]][(preset, step)]['velocity_hash'] == rows[MODELS[1]][(preset, step)]['velocity_hash']
               for preset in (1, 2) for step in TIMES), 'Uncoupled models changed velocity evolution'
    manifest = {'schema': 'visions.fluid.experiment.v1', 'physical_qualification': 'NOT-RUN',
                'executable_sha256': sha(exe), 'arena_bytes': 79872, 'grid': [64, 48],
                'cohorts': cohorts, 'captures': captures,
                'uncoupled_preset_velocity_hashes': 'EXACT_MATCH_ALL_10_SNAPSHOTS',
                'scope': ['Native evidence; no physical timing or display capture.',
                          'Byte truncation, numerical diffusion and residual divergence remain.',
                          'Thermal plumes couple dye to buoyancy; its velocity changes between models.',
                          'The other presets preserve matched velocities between dye models.']}
    (out / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    compose(out)
    page(out)
    print(json.dumps({'gallery': str(out), 'cohorts': len(cohorts), 'captures': len(captures),
                      'velocity_hashes': 'EXACT_MATCH', 'physical': 'NOT-RUN'}))


if __name__ == '__main__':
    main()
