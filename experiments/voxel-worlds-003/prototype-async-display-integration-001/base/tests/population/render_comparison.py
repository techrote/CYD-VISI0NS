#!/usr/bin/env python3
"""Run retained numerical cohorts and package exact morphology images for review."""
from __future__ import annotations
import argparse
import hashlib
import html
import json
import subprocess
import sys
import tempfile
from pathlib import Path
from PIL import Image

MODES = ('q12', 'q15', 'q15-rounded')
FRAMES = (0, 60, 180, 600, 1200)
MODELS = (('q12', 'Q12, truncating'), ('q15', 'Q15, truncating'),
          ('q15-rounded', 'Q15, nearest'), ('rolling-float', 'FP32, rolling rows'),
          ('double', 'Double reference'))
NAMES = ('Coral labyrinth', 'Mitosis', 'Fingerprint')


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--timeout', type=int, default=600)
    args = parser.parse_args()
    exe, out = args.exe.resolve(), args.out.resolve()
    if not exe.is_file():
        raise SystemExit(f'Missing morphology executable: {exe}')
    out.mkdir(parents=True, exist_ok=True)
    logs, receipts, captures = [], [], {}
    with tempfile.TemporaryDirectory(prefix='_morphology_raw_', dir=out) as temporary:
        raw = Path(temporary)
        for mode in MODES:
            command = [str(exe), '--out', str(raw), '--kernel', mode]
            result = subprocess.run(command, check=True, capture_output=True, text=True,
                                    encoding='utf-8', timeout=args.timeout)
            rows = [json.loads(line) for line in result.stdout.splitlines() if line.strip()]
            configuration = next(row for row in rows if 'grid' in row)
            assert configuration['grid'] == [112, 84]
            assert next(row['kernel'] for row in rows if 'kernel' in row) == mode
            observations = [row for row in rows if row.get('model') == mode]
            assert {(row['preset'], row['frame']) for row in observations} == {
                (preset, frame) for preset in range(3) for frame in FRAMES}
            path = out / f'{mode}.jsonl'
            path.write_text(result.stdout, encoding='utf-8')
            logs.append(path)
            receipts.append({'kernel': mode, 'log': path.name, 'sha256': digest(path),
                             'configuration': configuration, 'records': rows})
        for path in sorted(raw.glob('*.ppm')):
            with Image.open(path) as source:
                pixels = source.convert('RGB')
                assert pixels.size == (320, 240)
                target = out / (path.stem + '.png')
                pixels.save(target, compress_level=9)
                captures[target.name] = {'file': target.name, 'width': 320, 'height': 240,
                                        'sha256': digest(target),
                                        'rgb_sha256': hashlib.sha256(pixels.tobytes()).hexdigest()}
        # This helper composes renderer output only; no frame is illustrated or
        # substituted. The temporary PPM directory is the only removed data.
        subprocess.run([sys.executable, str(Path(__file__).with_name('morphology_report.py')),
                        '--images', str(raw), '--logs', *map(str, logs), '--out', str(out)],
                       check=True, capture_output=True, text=True, encoding='utf-8')
    report = json.loads((out / 'morphology-comparison.json').read_text())
    manifest = {'schema': 'visions.morphology.gallery.v1', 'physical_qualification': 'NOT-RUN',
                'executable_sha256': digest(exe), 'cohorts': receipts,
                'images': list(captures.values()), 'contact_sheet': 'morphology-1200.png',
                'scope': report['scope']}
    (out / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    metrics = {(row['model'], row['preset'], row['frame']): row
               for cohort in receipts for row in cohort['records'] if 'frame' in row}
    summary_rows = []
    for preset, name in enumerate(NAMES):
        values = [metrics[(model, preset, 1200)]['rms_uv']
                  for model in ('q12', 'q15', 'q15-rounded', 'float32_rolling')]
        summary_rows.append('<tr><th>' + html.escape(name) + '</th>' +
                            ''.join(f'<td>{value:.6g}</td>' for value in values) + '</tr>')
    panels = []
    for preset, name in enumerate(NAMES):
        cards = ''.join(f'<figure><img loading="lazy" data-preset="{preset}" data-model="{model}" '
                        f'src="morphology-{preset}-1200-{model}.png" alt="{html.escape(name + ": " + label)}">'
                        f'<figcaption>{html.escape(label)}</figcaption></figure>' for model, label in MODELS)
        panels.append(f'<section><h2>{html.escape(name)}</h2><div class="variants">{cards}</div></section>')
    options = ''.join(f'<option value="{frame}"' + (' selected' if frame == 1200 else '') +
                      f'>{frame:,} application updates</option>' for frame in FRAMES)
    page = '''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>CYD-VISI0NS morphology comparison</title><style>
body{margin:0;background:#0a101a;color:#e1f0ed;font:16px/1.6 system-ui}main{max-width:1720px;margin:auto;padding:28px}
h1{font-size:clamp(28px,4vw,54px);margin:0;color:#b9ead1}h2{color:#b9ead1}p{max-width:1050px;color:#afc3cc}
a{color:#a0e1dc}section{padding:20px 0;border-top:1px solid #29434f}.variants{display:flex;flex-wrap:wrap;gap:16px}
figure{width:320px;max-width:100%;margin:0}img{width:100%;height:auto;image-rendering:pixelated}figcaption{color:#a9c1c8}
select{font:inherit;background:#172735;color:#dcece6;border:1px solid #557b7e;padding:7px}table{border-collapse:collapse}
th,td{padding:9px 14px;text-align:left;border-bottom:1px solid #29434f}td{font-variant-numeric:tabular-nums}.table{overflow:auto}
</style><main><h1>Morphology / precision and motion</h1>
<p>Actual portable C++ output at the same 112 × 84 simulation resolution, seed and coefficients.
Each application update advances four chemical microsteps after 180 initial microsteps.
The last snapshot therefore represents 4,980 microsteps. Display images are reconstructed at 320 × 240.</p>
<p>Q12 and truncating Q15 remain numerical alternatives. Rounded Q15 is the selected live engine;
its state and pixels are checked against the actual Scene implementation. Rolling FP32 is a retained
Scene alternative with the same 84,672-byte arena; its state and pixels are also checked. The literal
FP32 and double models provide independent reference trajectories. Component measures use periodic
four-neighbour adjacency at V &gt; 0.1.</p>
<p>These are native numerical and visual experiments. Physical LCD quality, classic ESP32 speed and
owner acceptance remain NOT-RUN. Logged host durations are diagnostic and are not a controlled target speed comparison.</p>
<p><a href="manifest.json">Complete manifest and image hashes</a> · <a href="morphology-comparison.json">Numerical report</a> ·
<a href="morphology-1200.png">Contact sheet</a> · <a href="q12.jsonl">Q12 receipt</a> ·
<a href="q15.jsonl">Q15 receipt</a> · <a href="q15-rounded.jsonl">Rounded Q15 receipt</a></p>
<h2>RMS concentration difference from double at 1,200 updates</h2><div class="table"><table>
<thead><tr><th>Preset</th><th>Q12</th><th>Q15</th><th>Q15 nearest</th><th>FP32 rolling</th></tr></thead><tbody>'''
    page += ''.join(summary_rows) + '</tbody></table></div><p><label>Inspect time: <select id="frame">' + options + '</select></label></p>'
    page += ''.join(panels) + '''</main><script>
document.getElementById('frame').addEventListener('change', function () {
  const frame = this.value;
  document.querySelectorAll('img[data-model]').forEach(function (image) {
    image.src = 'morphology-' + image.dataset.preset + '-' + frame + '-' + image.dataset.model + '.png';
  });
});
</script></html>'''
    (out / 'index.html').write_text(page, encoding='utf-8')
    print(json.dumps({'gallery': str(out), 'cohorts': len(receipts), 'images': len(captures),
                      'physical_qualification': 'NOT-RUN'}))


if __name__ == '__main__':
    main()
