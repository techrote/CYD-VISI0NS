#!/usr/bin/env python3
"""Build the same committed firmware in a fresh path and compare exact bytes."""
from __future__ import annotations
import argparse
import hashlib
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FILES = ("firmware.bin", "firmware.elf", "partitions.bin", "bootloader.bin", "boot_app0.bin")

def run(*command: str, cwd: Path = ROOT, **kwargs):
    return subprocess.run(command, cwd=cwd, check=True, **kwargs)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference", type=Path, default=ROOT/".pio/build/cyd")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    dirty = subprocess.check_output(["git", "status", "--porcelain", "--untracked-files=normal"], cwd=ROOT, text=True)
    if dirty: raise ValueError("Commit source before qualification; the rebuild uses exactly HEAD")
    source = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    epoch = subprocess.check_output(["git", "show", "-s", "--format=%ct", "HEAD"], cwd=ROOT, text=True).strip()
    receipt = {"schema": 1, "evidence": "independent-path-firmware-rebuild", "source": source,
               "source_date_epoch": int(epoch), "physical_qualification": "NOT-RUN", "files": {}, "pass": False}
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="visions-rebuild-") as temporary:
        checkout = Path(temporary)/"different-checkout-location"
        registered = False
        try:
            run("git", "worktree", "add", "--detach", str(checkout), source); registered = True
            environment = dict(os.environ, PLATFORMIO_SETTING_ENABLE_TELEMETRY="no")
            run(sys.executable, "-m", "platformio", "run", "-e", "cyd", "-j", "2", cwd=checkout, env=environment)
            for name in FILES:
                a = (args.reference/name).read_bytes(); b = (checkout/".pio/build/cyd"/name).read_bytes()
                receipt["files"][name] = {"reference_sha256": hashlib.sha256(a).hexdigest(),
                    "rebuild_sha256": hashlib.sha256(b).hexdigest(), "bytes": len(a), "equal": a == b}
            receipt["pass"] = all(item["equal"] for item in receipt["files"].values())
        except Exception as error:
            receipt["error"] = repr(error)
            raise
        finally:
            args.out.write_text(json.dumps(receipt, indent=2)+"\n")
            if registered: run("git", "worktree", "remove", "--force", str(checkout))
    print(json.dumps(receipt, indent=2))
    if not receipt["pass"]: raise ValueError("Independent rebuild differs; see exact-byte receipt")

if __name__ == "__main__": main()
