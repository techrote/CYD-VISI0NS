#!/usr/bin/env python3
"""Compare the block-cache candidate against the independent flow oracle."""

from __future__ import annotations
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
FLOW = HERE.parent
sys.path.insert(0, str(FLOW))
from host_oracle import BRAID, SILK, Controls, frame_bytes, render_frame  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument('--compiler', default=os.environ.get('CXX'))
    args = parser.parse_args()
    compiler = args.compiler or shutil.which('clang++') or shutil.which('g++')
    if not compiler:
        parser.error('pass --compiler or install native clang++/g++')
    with tempfile.TemporaryDirectory(prefix='shader-flow-block-cache-') as temp:
        exe = Path(temp) / 'compare.exe'
        subprocess.run([
            compiler, '-std=c++11', '-O3', '-Wall', '-Wextra', '-Werror',
            str(HERE / 'shader_flow_block_cache.cpp'),
            str(HERE / 'host_cpp_compare_block.cpp'), '-o', str(exe)
        ], check=True)
        cases = [
            (SILK, 0, 220, 0, 1), (SILK, 37, 220, 7, 1),
            (SILK, 91, 236, 19, 2), (SILK, 257, 128, 45, 8),
            (BRAID, 0, 220, 0, 1), (BRAID, 37, 220, 7, 1),
            (BRAID, 91, 236, 19, 2), (BRAID, 257, 128, 45, 8),
        ]
        for effect, frame, strength, hue, speed in cases:
            result = subprocess.run([
                str(exe), str(effect), str(frame), str(strength), str(hue), str(speed)
            ], capture_output=True, check=True)
            expected = frame_bytes(render_frame(
                effect, Controls(strength, hue, speed), frame))
            if result.stdout != expected:
                offset = next(i for i, (a, b) in enumerate(zip(result.stdout, expected))
                              if a != b)
                raise RuntimeError(
                    f'mismatch case={(effect, frame, strength, hue, speed)} '
                    f'byte={offset} actual={result.stdout[offset:offset+8].hex()} '
                    f'expected={expected[offset:offset+8].hex()}')
            print(f'PASS effect={effect} frame={frame} strength={strength} hue={hue} '
                  f'speed={speed} sha256={hashlib.sha256(result.stdout).hexdigest()}')
    print('PASS: 8 native-resolution frames are byte-identical to Python oracle')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

