#!/usr/bin/env python3
"""Send non-resetting serial controls to the optical-illusion CYD firmware."""

from __future__ import annotations

import argparse
import sys
import time


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="COM28")
    parser.add_argument("--timeout", type=float, default=2.0)
    parser.add_argument("command", choices=("status", "select", "play", "set", "bench", "help"))
    parser.add_argument("args", nargs="*")
    args = parser.parse_args()

    try:
        import serial
    except ImportError:
        print("pyserial is required: python -m pip install pyserial", file=sys.stderr)
        return 2

    if args.command == "status":
        wire = "STATUS"
    elif args.command == "help":
        wire = "HELP"
    elif args.command == "select" and len(args.args) == 1:
        wire = "SELECT," + args.args[0]
    elif args.command == "play" and len(args.args) == 1:
        wire = "PLAY," + args.args[0].upper()
    elif args.command == "set" and len(args.args) == 2:
        wire = "SET," + args.args[0].upper() + "," + args.args[1]
    elif args.command == "bench" and len(args.args) == 1:
        wire = "BENCH," + args.args[0]
    else:
        parser.error("command arguments: select ID | play on/off | set KEY VALUE | bench N")

    port = serial.Serial()
    port.port = args.port
    port.baudrate = 115200
    port.timeout = args.timeout
    port.write_timeout = args.timeout
    port.dtr = False
    port.rts = False
    port.open()
    try:
        time.sleep(0.05)
        port.reset_input_buffer()
        port.write((wire + "\n").encode("ascii"))
        port.flush()
        deadline = time.monotonic() + max(args.timeout, 60.0 if args.command == "bench" else 0.0)
        while time.monotonic() < deadline:
            raw = port.readline()
            if not raw:
                continue
            line = raw.decode("ascii", errors="replace").rstrip()
            if line:
                print(line)
            if args.command == "bench" and line.startswith("BENCH_DONE,"):
                return 0
            if args.command == "bench" and line.startswith("BENCH,"):
                continue
            if line.startswith(("OK,", "ERROR,", "STATUS,", "COMMANDS,")):
                return 0 if not line.startswith("ERROR,") else 1
        print("No command response before timeout", file=sys.stderr)
        return 1
    finally:
        port.close()


if __name__ == "__main__":
    raise SystemExit(main())

