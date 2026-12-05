"""Summarise retained UART qualification receipts without opening hardware."""
import argparse
import hashlib
import json
from pathlib import Path
import statistics

from protocol import Kind, decode, ProtocolError


def analyze(folder):
    receipt_path = folder / "receipt.json"
    receipt = json.loads(receipt_path.read_text())
    rows = []
    cases = {case["uart_log"]: case for case in receipt.get("cases", [])}
    for path in sorted(folder.glob("*.uart.jsonl")):
        frames = []
        for line in path.read_text().splitlines():
            event = json.loads(line)
            if event.get("event") != "tx":
                continue
            try:
                frame = decode(bytes.fromhex(event["hex"]))
            except (KeyError, ValueError, ProtocolError):
                continue
            if frame.kind == Kind.DATA:
                frames.append((event["t_ns"], len(frame.payload) - 4))
        gaps = [(b[0] - a[0]) / 1e6 for a, b in zip(frames, frames[1:])]
        case = cases.get(path.name, {})
        row = {"case": case.get("name", path.stem), "status": case.get("status", "INCOMPLETE"),
               "elapsed_s": case.get("elapsed_s"), "data_frames": len(frames),
               "data_bytes": sum(f[1] for f in frames),
               "median_interchunk_ms": statistics.median(gaps) if gaps else None,
               "uart_log_sha256": hashlib.sha256(path.read_bytes()).hexdigest()}
        snapshot = case.get("snapshot_after", case.get("snapshot", {}))
        if snapshot:
            row["ota_status"] = snapshot.get("ota_status")
            row["heap_free"] = snapshot.get("status", {}).get("heap_free")
            row["largest_block"] = snapshot.get("status", {}).get("largest_block")
        rows.append(row)
    return {"schema": 1, "campaign": str(folder.resolve()), "outcome": receipt["outcome"],
            "receipt_sha256": hashlib.sha256(receipt_path.read_bytes()).hexdigest(), "cases": rows}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("campaign", type=Path)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    result = analyze(args.campaign)
    text = json.dumps(result, indent=2) + "\n"
    if args.out:
        args.out.write_text(text)
    print(text)
