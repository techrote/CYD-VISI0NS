#!/usr/bin/env python3
"""Repeatability, native-size and parameter-clamp checks for the host build."""
from __future__ import annotations

import hashlib
import json
import subprocess
import tempfile
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent
REPO = ROOT.parents[3]
EXE = ROOT / "build" / "Release" / "citadel_capture.exe"
SCENE = ROOT / "citadel_scene.cpp"
REPORT = ROOT / "evidence" / "host-checks" / "replay-control-qualification.json"


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def capture(directory: Path, name: str, **options: str) -> dict:
    output = directory / f"{name}.ppm"
    args = [str(EXE)]
    for key, value in options.items():
        args.extend((f"--{key}", value))
    args.extend(("--frames", "160", "--output", str(output)))
    run = subprocess.run(args, cwd=REPO, check=True, text=True,
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    raw = output.read_bytes()
    header, separator, pixels = raw.partition(b"255\n")
    if not separator or not header.startswith(b"P6\n320 240\n") or len(pixels) != 320 * 240 * 3:
        raise RuntimeError(f"{name}: malformed or non-native PPM output")
    return {"name": name, "arguments": options, "bytes": len(raw),
            "sha256": hashlib.sha256(raw).hexdigest(), "stdout": run.stdout.strip()}


def compare(checks: list[dict], label: str, left: dict, right: dict, equal: bool) -> None:
    actual = left["sha256"] == right["sha256"]
    if actual != equal:
        expectation = "equal" if equal else "different"
        raise RuntimeError(f"{label}: expected captures to be {expectation}")
    checks.append({"check": label, "left": left["name"], "right": right["name"],
                   "expected_equal": equal, "passed": True,
                   "left_sha256": left["sha256"], "right_sha256": right["sha256"]})


def main() -> int:
    if not EXE.is_file():
        raise SystemExit(f"host executable not found: {EXE}; run qualify_host.ps1 first")
    base = {"preset": "0", "horizon": "76", "eye": "0.5", "speed": "0.55"}
    captures: dict[str, dict] = {}
    checks: list[dict] = []
    with tempfile.TemporaryDirectory(prefix="citadel-verify-") as temporary:
        tmp = Path(temporary)

        def run(name: str, **overrides: str) -> dict:
            options = {**base, **overrides}
            item = capture(tmp, name, **options)
            captures[name] = {k: v for k, v in item.items() if k != "stdout"}
            return item

        first = run("repeat-a")
        second = run("repeat-b")
        compare(checks, "same-seed-same-controls-repeat-exact", first, second, True)

        compare(checks, "horizon-low-clamp-31-to-32",
                run("horizon-31", horizon="31"), run("horizon-32", horizon="32"), True)
        compare(checks, "horizon-high-clamp-145-to-144",
                run("horizon-145", horizon="145"), run("horizon-144", horizon="144"), True)
        compare(checks, "camera-low-clamp-negative-to-zero",
                run("eye-neg", eye="-0.1"), run("eye-zero", eye="0.0"), True)
        compare(checks, "camera-high-clamp-above-one-to-one",
                run("eye-over", eye="1.1"), run("eye-one", eye="1.0"), True)
        compare(checks, "route-low-clamp-negative-to-zero",
                run("pace-neg", speed="-0.1"), run("pace-zero", speed="0.0"), True)
        compare(checks, "route-high-clamp-above-one-to-one",
                run("pace-over", speed="1.1"), run("pace-one", speed="1.0"), True)
        compare(checks, "palette-index-wrap-3-to-0",
                run("preset-3", preset="3"), run("preset-0", preset="0"), True)
        compare(checks, "horizon-control-visibly-changes-frame",
                run("horizon-low-distinct", horizon="32"), run("horizon-high-distinct", horizon="144"), False)
        compare(checks, "palette-control-visibly-changes-frame",
                run("palette-0-distinct", preset="0"), run("palette-1-distinct", preset="1"), False)

    report = {
        "schema": 1,
        "captured_utc": datetime.now(timezone.utc).isoformat(),
        "scope": "host-only repeatability, native-size and control-clamp checks; no ESP32 or LCD qualification",
        "resolution": [320, 240],
        "host_executable": {"path": str(EXE.relative_to(REPO)), "sha256": sha256(EXE)},
        "scene_source": {"path": str(SCENE.relative_to(REPO)), "sha256": sha256(SCENE)},
        "captures": captures,
        "checks": checks,
        "result": "PASS" if all(check["passed"] for check in checks) else "FAIL",
    }
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"result": report["result"], "checks": checks,
                      "capture_count": len(captures), "report": str(REPORT)}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
