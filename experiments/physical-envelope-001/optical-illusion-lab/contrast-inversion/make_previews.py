#!/usr/bin/env python3
"""Build, check, and export native-size host previews (no external packages)."""

from __future__ import annotations

import os
import shlex
import struct
import subprocess
import tempfile
import zlib
from pathlib import Path


HERE = Path(__file__).resolve().parent
PREVIEW_DIR = HERE / "previews"
CONTACT_TILES = (
    "invert_mix_064",
    "scintillating_grid",
    "simultaneous_contrast",
    "cornsweet_edge",
)


def read_ppm(path: Path) -> tuple[int, int, bytes]:
    data = path.read_bytes()
    pos = 0
    tokens: list[bytes] = []
    while len(tokens) < 4:
        while pos < len(data) and data[pos] in b" \t\r\n":
            pos += 1
        if pos < len(data) and data[pos] == ord("#"):
            while pos < len(data) and data[pos] not in b"\r\n":
                pos += 1
            continue
        start = pos
        while pos < len(data) and data[pos] not in b" \t\r\n":
            pos += 1
        tokens.append(data[start:pos])
    if tokens[0] != b"P6" or tokens[3] != b"255":
        raise ValueError(f"unsupported PPM header in {path}")
    # Consume the single whitespace delimiter after maxval.
    if pos >= len(data) or data[pos] not in b" \t\r\n":
        raise ValueError(f"missing PPM pixel delimiter in {path}")
    pos += 1
    width, height = int(tokens[1]), int(tokens[2])
    pixels = data[pos:]
    if len(pixels) != width * height * 3:
        raise ValueError(f"wrong pixel byte count in {path}")
    return width, height, pixels


def png_chunk(kind: bytes, payload: bytes) -> bytes:
    body = kind + payload
    return struct.pack(">I", len(payload)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)


def write_png(path: Path, width: int, height: int, pixels: bytes) -> None:
    stride = width * 3
    raw = b"".join(b"\0" + pixels[y * stride : (y + 1) * stride] for y in range(height))
    header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    path.write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + png_chunk(b"IHDR", header)
        + png_chunk(b"IDAT", zlib.compress(raw, level=9))
        + png_chunk(b"IEND", b"")
    )


def main() -> None:
    PREVIEW_DIR.mkdir(parents=True, exist_ok=True)
    compiler_value = os.environ.get("CXX", "g++")
    compiler_path = Path(compiler_value.strip('"'))
    if compiler_path.is_file():
        compiler = [str(compiler_path)]
    else:
        compiler = shlex.split(compiler_value, posix=os.name != "nt")
        if os.name == "nt":
            compiler = [part.strip('"') for part in compiler]
    with tempfile.TemporaryDirectory(prefix="contrast-inversion-") as temp:
        executable = Path(temp) / "host_check"
        subprocess.run(
            compiler
            + [
                "-std=c++11",
                "-O2",
                str(HERE / "contrast_inversion.cpp"),
                str(HERE / "host_check.cpp"),
                "-o",
                str(executable),
            ],
            check=True,
        )
        subprocess.run([str(executable), str(PREVIEW_DIR)], check=True)

    for ppm in sorted(PREVIEW_DIR.glob("*.ppm")):
        width, height, pixels = read_ppm(ppm)
        write_png(ppm.with_suffix(".png"), width, height, pixels)

    tiles = [read_ppm(PREVIEW_DIR / f"{name}.ppm") for name in CONTACT_TILES]
    width, height, _ = tiles[0]
    if any(tile[:2] != (width, height) for tile in tiles):
        raise ValueError("contact-sheet tiles must have identical native dimensions")
    sheet = bytearray(width * 2 * height * 2 * 3)
    sheet_width = width * 2
    for index, (_, _, pixels) in enumerate(tiles):
        tile_x = (index % 2) * width
        tile_y = (index // 2) * height
        for y in range(height):
            source = y * width * 3
            target = ((tile_y + y) * sheet_width + tile_x) * 3
            sheet[target : target + width * 3] = pixels[source : source + width * 3]
    write_png(PREVIEW_DIR / "contact_sheet.png", sheet_width, height * 2, bytes(sheet))
    print(f"PNG previews and 2x2 native-tile contact sheet: {PREVIEW_DIR}")


if __name__ == "__main__":
    main()
