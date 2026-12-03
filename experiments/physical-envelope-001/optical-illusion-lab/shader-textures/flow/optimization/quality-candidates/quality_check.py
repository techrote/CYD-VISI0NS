#!/usr/bin/env python3
"""Compare optional C++ presets against the independent Python reference."""

from __future__ import annotations
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

import quality_oracle
from quality_oracle import base

HERE = Path(__file__).resolve().parent


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument('--compiler', default=os.environ.get('CXX'))
    args = parser.parse_args()
    compiler = args.compiler or shutil.which('clang++') or shutil.which('g++')
    if not compiler:
        parser.error('pass --compiler or install native clang++/g++')
    subprocess.run([str(Path(os.sys.executable)), str(HERE / 'quality_oracle.py'), '--check'],
                   check=True)
    with tempfile.TemporaryDirectory(prefix='shader-flow-quality-') as temp:
        exe = Path(temp) / 'compare.exe'
        subprocess.run([
            compiler, '-std=c++11', '-O3', '-Wall', '-Wextra', '-Werror',
            str(HERE / 'shader_flow_quality.cpp'),
            str(HERE / 'quality_cpp_compare.cpp'), '-o', str(exe)
        ], check=True)
        cases = [
            (0, 0, 220, 0, 1), (0, 37, 220, 7, 1),
            (0, 91, 236, 19, 2), (0, 257, 128, 45, 8),
            (1, 0, 220, 0, 1), (1, 37, 220, 7, 1),
            (1, 91, 236, 19, 2), (1, 257, 128, 45, 8),
            (2, 0, 220, 0, 1), (2, 37, 220, 7, 1),
            (2, 91, 236, 19, 2), (2, 257, 128, 45, 8),
            (3, 0, 220, 0, 1), (3, 37, 220, 7, 1),
            (3, 91, 236, 19, 2), (3, 257, 128, 45, 8),
            (4, 0, 220, 0, 1), (4, 37, 220, 7, 1),
            (4, 91, 236, 19, 2), (4, 257, 128, 45, 8),
        ]
        for effect, frame, strength, hue, speed in cases:
            actual = subprocess.run([
                str(exe), str(effect), str(frame), str(strength), str(hue), str(speed)
            ], capture_output=True, check=True).stdout
            expected = base.frame_bytes(quality_oracle.render_frame(
                effect, base.Controls(strength, hue, speed), frame))
            if actual != expected:
                offset = next(i for i, (a, b) in enumerate(zip(actual, expected)) if a != b)
                raise RuntimeError(f'mismatch effect={effect} frame={frame} byte={offset}')
            print(f'PASS preset={effect} frame={frame} sha256={hashlib.sha256(actual).hexdigest()}')
    print('PASS: 20 quality-preset frames match the independent Python reference')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
