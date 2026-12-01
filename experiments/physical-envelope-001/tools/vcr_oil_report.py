"""Bounded native oil auditions, numeric approximation and lossless motion.
Playback uses a nominal simulation clock; it does not claim target cadence.
"""
import argparse
import hashlib
import json
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

MODELS = ('reference', 'fast', 'rich')
PRESETS = ('Marbled film', 'Broad slick', 'Fine eddies')
SAMPLES = 48

def read_frame(path):
    raw = path.read_bytes()
    if len(raw) != 320*240*2:
        raise ValueError(f'Invalid RGB565 frame size: {path}')
    q = np.frombuffer(raw, dtype='<u2').reshape(240, 320)
    rgb = np.stack(((q >> 11)*255//31, ((q >> 5)&63)*255//63,
                    (q&31)*255//31), axis=-1).astype(np.uint8)
    return q, rgb, hashlib.sha256(raw).hexdigest()

class Statistics:
    """Streaming bounded histogram, including signed temporal-delta errors."""
    def __init__(self):
        self.hist = np.zeros(511, dtype=np.int64)
    def add(self, values):
        a = np.abs(values.astype(np.int32))
        self.hist += np.bincount(a.ravel(), minlength=511)
    def report(self):
        n = int(self.hist.sum())
        x = np.arange(511, dtype=np.float64)
        return dict(mean_abs=float((x*self.hist).sum()/n),
                    rmse=float(np.sqrt((x*x*self.hist).sum()/n)),
                    peak=int(np.flatnonzero(self.hist)[-1]),
                    p99=int(np.searchsorted(np.cumsum(self.hist), int(np.ceil(n*.99)))))

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--input-dir', type=Path, required=True)
    p.add_argument('--output-dir', type=Path, required=True)
    p.add_argument('--animate', action='store_true')
    a = p.parse_args()
    a.output_dir.mkdir(parents=True, exist_ok=True)
    receipt = dict(classification='Native appearance and numeric comparison; physical NOT-RUN',
                   frame_formula='17 + 3 * sample', sample_count=SAMPLES,
                   nominal_tick_hz=30, playback_frame_ms=300,
                   preview_sample_stride=3, preview_frame_count=16,
                   exact='Independent frozen-predecessor checker proves Reference == Exact',
                   rgb_error_units='Expanded 8-bit RGB channels from RGB565; no gamma weighting',
                   grid_bytes=dict(reference=19764, exact=19764, fast=5084, rich=19764),
                   presets=[], source_sha256={}, input_sha256={})
    root = Path(__file__).resolve().parents[1]
    for rel in ('src/oil_flow.cpp', 'src/oil_flow.h', 'src/visual_noise.cpp', 'src/visual_noise.h',
                'tools/vcr_oil_study.cpp', 'tools/reference/oil_flow_predecessor.cpp'):
        receipt['source_sha256'][rel] = hashlib.sha256((root/rel).read_bytes()).hexdigest()
    contact = Image.new('RGB', (960, 856), '#10151d')
    draw = ImageDraw.Draw(contact)
    draw.text((10, 8), 'CYD OIL | REFERENCE / EXACT PIXELS              FAST | 8px fields              RICH | film + relief', fill='#eef3fa')
    draw.text((10, 25), 'Native RGB565, tick 17. Appearance audition; target performance remains unmeasured.', fill='#aab9c9')
    for preset, preset_name in enumerate(PRESETS):
        spatial, temporal = Statistics(), Statistics()
        motion = {m: Statistics() for m in ('reference', 'rich')}
        unique = {m: np.zeros(65536, dtype=np.bool_) for m in ('reference', 'rich')}
        chroma = {m: 0 for m in ('reference', 'rich')}
        changed, previous, animation = 0, {}, []
        for sample in range(SAMPLES):
            frames, words = {}, {}
            for model in MODELS:
                filename = f'oil-{model}-p{preset}-f{sample:03d}.rgb565le'
                q, rgb, digest = read_frame(a.input_dir/filename)
                frames[model], words[model] = rgb.astype(np.int16), q
                receipt['input_sha256'][filename] = digest
            spatial.add(frames['fast']-frames['reference'])
            changed += int(np.count_nonzero(words['fast'] != words['reference']))
            if sample:
                temporal.add((frames['fast']-previous['fast']) -
                             (frames['reference']-previous['reference']))
            for model in ('reference', 'rich'):
                q, rgb = words[model], frames[model]
                unique[model][q] = True
                chroma[model] += int((rgb.max(axis=-1)-rgb.min(axis=-1)).sum())
                if sample:
                    motion[model].add(rgb-previous[model])
            if sample == 0 or (a.animate and sample % 3 == 0):
                panel = Image.new('RGB', (960, 264), '#10151d')
                caption = ImageDraw.Draw(panel)
                for col, model in enumerate(MODELS):
                    image = Image.fromarray(frames[model].astype(np.uint8))
                    panel.paste(image, (col*320, 0))
                    caption.text((col*320+7, 244),
                                 f'{preset_name} | {model.upper()} | tick {17+3*sample}', fill='#eef3fa')
                    if sample == 0:
                        y = 46+preset*270
                        contact.paste(image, (col*320, y))
                        draw.text((col*320+7, y+244), f'{preset_name} | {model.upper()}', fill='#eef3fa')
                if a.animate:
                    animation.append(panel)
            previous = frames
        summary = dict(preset=preset, name=preset_name,
                       fast_spatial=spatial.report(), fast_temporal_delta=temporal.report(),
                       fast_changed_pixels_fraction=changed/(SAMPLES*76800),
                       reference_unique_rgb565=int(unique['reference'].sum()),
                       rich_unique_rgb565=int(unique['rich'].sum()),
                       reference_mean_chroma=chroma['reference']/(SAMPLES*76800),
                       rich_mean_chroma=chroma['rich']/(SAMPLES*76800),
                       reference_motion=motion['reference'].report(),
                       rich_motion=motion['rich'].report())
        contact.save(a.output_dir/'oil-native-comparison.png')
        if a.animate:
            target = a.output_dir/f'oil-p{preset}-native-motion.webp'
            animation[0].save(target, save_all=True, append_images=animation[1:], duration=300,
                              loop=0, lossless=True, quality=100, method=2)
            summary['animation'] = target.name
            summary['animation_sha256'] = hashlib.sha256(target.read_bytes()).hexdigest()
            with Image.open(target) as decoded:
                if decoded.n_frames != len(animation):
                    raise ValueError('Animation frame count changed')
                for frame, expected in enumerate(animation):
                    decoded.seek(frame)
                    if not np.array_equal(np.asarray(decoded.convert('RGB')), np.asarray(expected)):
                        raise ValueError('Lossless animation pixel mismatch')
            summary['lossless_animation_roundtrip'] = 'PASS'
        receipt['presets'].append(summary)
    (a.output_dir/'oil-native-quality.json').write_text(json.dumps(receipt, indent=2)+'\n')
    print(json.dumps(receipt['presets'], indent=2))

if __name__ == '__main__':
    main()
