from pathlib import Path
import json
import time

import serial

OUT = Path(__file__).resolve().parent
started = time.monotonic_ns()
port = serial.Serial(port=None, baudrate=115200, timeout=0.2, write_timeout=1)
port.dtr = False
port.rts = False
port.port = "COM28"
records = []
try:
    port.open()
    if port.dtr is not False or port.rts is not False:
        raise RuntimeError("DTR/RTS were not held low")
    deadline = time.monotonic() + 20
    with (OUT / "passive-uart.jsonl").open("x", encoding="ascii", newline="\n") as log:
        while time.monotonic() < deadline:
            chunk = port.read(512)
            if chunk:
                record = {
                    "t_ns": time.monotonic_ns() - started,
                    "direction": "rx_passive",
                    "hex": chunk.hex(),
                }
                log.write(json.dumps(record, separators=(",", ":")) + "\n")
                log.flush()
                records.append(chunk)
finally:
    if port.is_open:
        port.close()
raw = b"".join(records)
(OUT / "passive-uart.txt").write_bytes(raw)
print(json.dumps({"port": "COM28", "dtr": False, "rts": False, "transmitted_bytes": 0,
                  "received_bytes": len(raw), "received_text": raw.decode("utf-8", errors="replace")}, indent=2))
