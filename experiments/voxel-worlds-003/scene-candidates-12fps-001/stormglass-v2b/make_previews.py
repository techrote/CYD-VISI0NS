"""Convert the deterministic native PPM evidence to portable PNG/GIF views."""

from pathlib import Path
from PIL import Image

evidence = Path(__file__).parent / "native-evidence-001"
for ppm in sorted(evidence.glob("*.ppm")):
    with Image.open(ppm) as image:
        image.save(ppm.with_suffix(".png"), optimize=True)

frames = [Image.open(evidence / f"p0-f{frame:03d}.png").convert("RGB")
          for frame in (0, 35, 71, 107, 143, 179)]
frames[0].save(evidence / "motion-p0.gif", save_all=True, append_images=frames[1:],
               duration=140, loop=0, optimize=False)
