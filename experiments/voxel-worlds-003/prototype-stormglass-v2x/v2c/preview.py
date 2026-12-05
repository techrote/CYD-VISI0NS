"""Run the isolated host audition and convert its PPM frames to PNG."""
from pathlib import Path
import subprocess

from PIL import Image

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
EXE = HERE / "build" / "stormglass_v2c_host.exe"
PREVIEWS = HERE / "previews"

if not EXE.exists():
    raise SystemExit("Build first with build_host_preview.cmd")

PREVIEWS.mkdir(parents=True, exist_ok=True)
subprocess.run([str(EXE), str(PREVIEWS)], cwd=REPO, check=True)
for ppm in PREVIEWS.glob("stormglass-v2c-*-frame-*.ppm"):
    Image.open(ppm).save(ppm.with_suffix(".png"))
