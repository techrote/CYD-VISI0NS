from __future__ import annotations

from pathlib import Path
import subprocess
import sys

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "stormglass_v2f_host.exe"
PREVIEWS = ROOT / "evidence" / "previews"
RAW = PREVIEWS / "ppm"


def main() -> int:
    if not EXE.exists():
        print(f"missing host executable: {EXE}", file=sys.stderr)
        print("run build_host_preview.cmd from the repository root first", file=sys.stderr)
        return 2
    RAW.mkdir(parents=True, exist_ok=True)
    subprocess.run([str(EXE), str(RAW)], check=True)
    panels: list[Image.Image] = []
    for frame in (0, 48, 96):
        for preset in range(3):
            name = f"stormglass-v2f-preset-{preset}-frame-{frame:03}.ppm"
            with Image.open(RAW / name) as image:
                native = image.convert("RGB")
                native.save(PREVIEWS / name.replace(".ppm", ".png"))
                panels.append(native.copy())
    sheet = Image.new("RGB", (3 * 320, 3 * 240), (0, 0, 0))
    for row in range(3):
        for col in range(3):
            sheet.paste(panels[row * 3 + col], (col * 320, row * 240))
    sheet.save(PREVIEWS / "stormglass-v2f-contact-sheet.png", optimize=True)
    print(f"wrote nine native 320x240 previews and {PREVIEWS / 'stormglass-v2f-contact-sheet.png'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())