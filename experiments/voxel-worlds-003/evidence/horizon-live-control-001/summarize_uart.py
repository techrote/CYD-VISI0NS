"""Decode one or more JSONL UART captures for concise evidence review."""
from __future__ import annotations

import json
from pathlib import Path
import sys


for argument in sys.argv[1:]:
    path = Path(argument)
    records = [json.loads(line) for line in path.read_text(encoding="ascii").splitlines()]
    rx = bytearray()
    print(f"## {path.name}")
    for item in records:
        payload = bytes.fromhex(item["hex"])
        if item["direction"].startswith("tx"):
            print("TX", payload.decode("ascii", errors="replace").strip())
        elif item["direction"].startswith("rx"):
            rx.extend(payload)
    for raw in rx.splitlines():
        raw = raw.strip()
        if not raw.startswith(b"{"):
            continue
        try:
            record = json.loads(raw)
        except json.JSONDecodeError:
            continue
        kind = record.get("type")
        if kind == "status":
            print("STATUS", record.get("request_id"), record.get("scene"),
                  "row", record.get("horizon_override_row"),
                  "paused", record.get("paused"), "step", record.get("step"))
        elif kind == "error":
            print("ERROR", record)
        elif kind in {"ota_status", "ota_session"}:
            print(kind, record)
