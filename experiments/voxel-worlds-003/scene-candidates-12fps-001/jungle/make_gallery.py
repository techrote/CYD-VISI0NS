"""Assemble native 320x240 audition frames and a short palette-stable GIF."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent
names = [
    "mosslight", "amberbreak", "deep-cyan",
    "camera-low", "camera-mid", "camera-high",
    "horizon-row-32", "horizon-row-60", "horizon-row-112",
]
sheet = Image.new("RGB", (960, 720), (0, 0, 0))
for index, name in enumerate(names):
    image = Image.open(ROOT / "previews" / f"{name}.ppm").convert("RGB")
    if image.size != (320, 240):
        raise SystemExit(f"{name}: expected native 320x240, got {image.size}")
    x = (index % 3) * 320
    y = (index // 3) * 240
    sheet.paste(image, (x, y))
sheet.save(ROOT / "previews" / "jungle-comparison.png", optimize=True)

motion_dir = ROOT / "previews" / "motion"
frame_paths = [motion_dir / f"frame-{frame}.ppm" for frame in range(160, 172)]
frames = [Image.open(path).convert("RGB") for path in frame_paths]
if any(frame.size != (320, 240) for frame in frames):
    raise SystemExit("motion sequence must remain native 320x240")
if any(a.tobytes() == b.tobytes() for a, b in zip(frames, frames[1:])):
    raise SystemExit("motion sequence contains an identical adjacent frame")
palette_source = Image.new("RGB", (320, 240 * len(frames)))
for index, frame in enumerate(frames):
    palette_source.paste(frame, (0, index * 240))
shared_palette = palette_source.quantize(colors=256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
indexed = [frame.quantize(palette=shared_palette, dither=Image.Dither.NONE) for frame in frames]
gif_path = motion_dir / "verdant-sink-motion.gif"
indexed[0].save(gif_path, format="GIF", save_all=True, append_images=indexed[1:],
                duration=80, loop=0, optimize=False, disposal=2)
with Image.open(gif_path) as check:
    if check.size != (320, 240) or check.n_frames != len(frames):
        raise SystemExit(f"GIF validation failed: size={check.size}, frames={check.n_frames}")
    decoded = []
    for index in range(check.n_frames):
        check.seek(index)
        decoded.append(check.convert("RGB").tobytes())
    if any(a == b for a, b in zip(decoded, decoded[1:])):
        raise SystemExit("GIF contains an identical adjacent frame")
    if check.info.get("duration") != 80:
        raise SystemExit(f"GIF duration mismatch: {check.info.get('duration')} ms")
