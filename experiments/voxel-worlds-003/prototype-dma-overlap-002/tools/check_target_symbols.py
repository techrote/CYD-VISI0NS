"""Require the actual candidate render/preparation methods in the linked ELF."""
from pathlib import Path
import hashlib
import json
import re
import shutil
import subprocess

LAB=Path(__file__).resolve().parents[1]
ELF=LAB/"target-build/dma-overlap-probe/firmware.elf"
NAMES=("visions::display::LovyanSink::prepare(",
       "visions::display::LovyanSink::submit(",
       "visions::display::LovyanStreamSink::prepare(",
       "visions::display::LovyanStreamSink::submit(",
       "visions::display::Pipeline::present(",
       "visions::display::swapRgb565Scalar(")

def main():
    nm=shutil.which("xtensa-esp32-elf-nm")
    if nm is None:
        nm=str(Path.home()/".platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-nm.exe")
    rows=subprocess.check_output([nm,"-C",str(ELF)],text=True).splitlines()
    hits={name:[row for row in rows if name in row and re.match(r"^[0-9a-fA-F]+\s+[TW]\s",row) and "::{" not in row] for name in NAMES}
    missing=[name for name,values in hits.items() if not values]
    if missing:raise SystemExit("FAIL missing linked entry points: "+", ".join(missing))
    payload={"status":"PASS", "scope":"Linked symbol retention only; target execution/hardware NOT-RUN",
             "elf_sha256":hashlib.sha256(ELF.read_bytes()).hexdigest(),"symbols":hits}
    (LAB/"evidence/target-symbols-002.json").write_text(json.dumps(payload,indent=2)+"\n",encoding="utf-8",newline="\n")
    for values in hits.values():print("\n".join(values))
    print("PASS: six required candidate methods retained in target ELF; hardware NOT-RUN")
if __name__=="__main__":main()
