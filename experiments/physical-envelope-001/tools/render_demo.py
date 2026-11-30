#!/usr/bin/env python3
"""Render the host-side kernel demo and encode it with the installed FFmpeg."""

from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from datetime import datetime, timezone


ROOT = Path(__file__).resolve().parents[1]
EVIDENCE = ROOT / "evidence"
OUTPUT = EVIDENCE / "native-demo.mp4"
RECEIPT = EVIDENCE / "native-demo.json"
WIDTH = 640
HEIGHT = 480
FPS = 30
FRAME_COUNT = 240


def require_tool(name: str) -> str:
    value = shutil.which(name)
    if not value:
        raise RuntimeError(f"required program not found on PATH: {name}")
    return value


def run_text(command: list[str]) -> str:
    completed = subprocess.run(command, check=True, capture_output=True, text=True)
    return completed.stdout.strip()


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def main() -> int:
    wsl = require_tool("wsl.exe")
    ffmpeg = require_tool("ffmpeg")
    ffprobe = require_tool("ffprobe")
    EVIDENCE.mkdir(parents=True, exist_ok=True)

    # Resolve all inputs into WSL paths before compiling with the WSL toolchain.
    linux_root = run_text([wsl, "--exec", "wslpath", "-a", str(ROOT)])
    linux_binary = f"/tmp/cyd-visions-native-demo-{os.getpid()}"
    cpp = f"{linux_root}/tools/render_demo.cpp"
    kernels = f"{linux_root}/src/lab_kernels.cpp"
    life = f"{linux_root}/src/life_bits.cpp"
    compile_command = [
        wsl,
        "--exec",
        "g++",
        "-std=c++17",
        "-O2",
        "-DVLAB_HOST=1",
        cpp,
        kernels,
        life,
        "-o",
        linux_binary,
    ]
    compile_result = subprocess.run(compile_command, capture_output=True, text=True)
    if compile_result.returncode:
        raise RuntimeError("WSL host build failed:\n" + compile_result.stderr)
    compiler_version = run_text([wsl, "--exec", "g++", "--version"]).splitlines()[0]

    temporary_output = EVIDENCE / ".native-demo.tmp.mp4"
    temporary_output.unlink(missing_ok=True)
    encoder_command = [
        ffmpeg,
        "-hide_banner",
        "-loglevel",
        "error",
        "-f",
        "rawvideo",
        "-pixel_format",
        "rgb24",
        "-video_size",
        f"{WIDTH}x{HEIGHT}",
        "-framerate",
        str(FPS),
        "-i",
        "pipe:0",
        "-frames:v",
        str(FRAME_COUNT),
        "-an",
        "-c:v",
        "libx264",
        "-preset",
        "medium",
        "-crf",
        "18",
        "-pix_fmt",
        "yuv444p",
        "-movflags",
        "+faststart",
        "-metadata",
        "title=CYD-VISI0NS native kernel animation demo",
        str(temporary_output),
    ]

    producer = subprocess.Popen(
        [wsl, "--exec", linux_binary], stdout=subprocess.PIPE, stderr=subprocess.PIPE
    )
    encoder = subprocess.Popen(
        encoder_command,
        stdin=subprocess.PIPE,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
    )
    assert producer.stdout is not None and producer.stderr is not None
    assert encoder.stdin is not None and encoder.stderr is not None
    copy_error: BaseException | None = None
    try:
        shutil.copyfileobj(producer.stdout, encoder.stdin, length=1024 * 1024)
    except (BrokenPipeError, OSError) as error:
        copy_error = error
    finally:
        producer.stdout.close()
        encoder.stdin.close()

    producer_stderr = producer.stderr.read().decode("utf-8", errors="replace")
    encoder_stderr = encoder.stderr.read().decode("utf-8", errors="replace")
    producer_code = producer.wait()
    encoder_code = encoder.wait()
    if copy_error or producer_code or encoder_code:
        temporary_output.unlink(missing_ok=True)
        raise RuntimeError(
            f"stream/encode failed: producer={producer_code}, encoder={encoder_code}, "
            f"pipe={copy_error!r}\nproducer stderr:\n{producer_stderr}\n"
            f"ffmpeg stderr:\n{encoder_stderr}"
        )

    temporary_output.replace(OUTPUT)
    probe = json.loads(
        run_text(
            [
                ffprobe,
                "-v",
                "error",
                "-count_frames",
                "-select_streams",
                "v:0",
                "-show_entries",
                "stream=codec_name,pix_fmt,width,height,avg_frame_rate,nb_read_frames:format=duration,format_name",
                "-of",
                "json",
                str(OUTPUT),
            ]
        )
    )
    stream = probe["streams"][0]
    duration = float(probe["format"]["duration"])
    if (
        int(stream["width"]) != WIDTH
        or int(stream["height"]) != HEIGHT
        or stream["codec_name"] != "h264"
        or stream["pix_fmt"] != "yuv444p"
        or int(stream["nb_read_frames"]) != FRAME_COUNT
        or abs(duration - FRAME_COUNT / FPS) > 0.02
    ):
        raise RuntimeError(f"encoded video did not meet expected properties: {probe}")

    source_paths = [
        ROOT / "tools" / "render_demo.cpp",
        ROOT / "tools" / "render_demo.py",
        ROOT / "src" / "lab_kernels.cpp",
        ROOT / "src" / "lab_kernels.h",
        ROOT / "src" / "life_bits.cpp",
        ROOT / "src" / "life_bits.h",
    ]
    git_head = run_text(["git", "rev-parse", "HEAD"])
    ffmpeg_version = run_text([ffmpeg, "-version"]).splitlines()[0]
    receipt = {
        "artifact": str(OUTPUT.relative_to(ROOT)).replace("\\", "/"),
        "artifact_sha256": sha256(OUTPUT),
        "generated_utc": datetime.now(timezone.utc).isoformat(),
        "provenance": {
            "classification": "host simulation; not a recording from physical CYD hardware",
            "git_head": git_head,
            "compiler": compiler_version,
            "compile_flags": ["-std=c++17", "-O2", "-DVLAB_HOST=1"],
            "ffmpeg": ffmpeg_version,
            "sources": {
                str(path.relative_to(ROOT)).replace("\\", "/"): sha256(path)
                for path in source_paths
            },
        },
        "video": {
            "width": WIDTH,
            "height": HEIGHT,
            "fps": FPS,
            "frames": FRAME_COUNT,
            "duration_seconds": duration,
            "codec": stream["codec_name"],
            "pixel_format": stream["pix_fmt"],
            "container": probe["format"]["format_name"],
            "encoding": "libx264, CRF 18, medium preset; lossy H.264 with 4:4:4 chroma sampling",
            "raw_producer_format": "RGB24",
        },
        "layout": {
            "top_left": "plasma",
            "top_right": "interference",
            "bottom_left": "cellular",
            "bottom_right": "feedback",
            "panel_size": "320x240",
        },
        "simulation": {
            "frames_advance_state_before_render": True,
            "cellular": "packed LSB-first Conway Life using the current fast simulation kernel; four oriented gliders, a blinker, and a toad seeded at frame 0",
            "feedback": "current feedbackFastStep kernel with deterministic reset seed",
            "phase_driven_scenes": "plasma and interference use the frame index as phase",
            "cellular_seed": "0x51a7e123",
            "feedback_seed": "0x51a7e124",
        },
        "probe": probe,
    }
    RECEIPT.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    print(f"Wrote {OUTPUT}")
    print(f"Wrote {RECEIPT}")
    print(json.dumps(probe, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:  # Provide one concise failure on both Windows and WSL.
        print(f"render_demo: {exc}", file=sys.stderr)
        raise SystemExit(1)
