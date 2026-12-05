"""Require batching entry points in the final ESP32 link, not just objects."""
from pathlib import Path
import hashlib
import json
import re
import shutil
import subprocess

LAB = Path(__file__).resolve().parents[1]
ELF = LAB / "target-build/voxel-batch-probe/firmware.elf"
NAMES = (
    "visions::App::stepBatch(unsigned int)",
    "visions::Scene::updateBatch(visions::FrameContext const*, unsigned int)",
    "visions::population::lmn_detail::NamedScene::updateBatch(visions::FrameContext const*, unsigned int)",
    "visions::population::(anonymous namespace)::StormglassV2l::updateBatch(visions::FrameContext const*, unsigned int)",
    "visions::population::(anonymous namespace)::AmberShear::updateBatch(visions::FrameContext const*, unsigned int)",
    "visions::population::(anonymous namespace)::StormglassV2n::updateBatch(visions::FrameContext const*, unsigned int)",
)

def main():
    nm = shutil.which("xtensa-esp32-elf-nm") or str(
        Path.home() / ".platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-nm.exe")
    rows = subprocess.check_output([nm, "-C", "--defined-only", str(ELF)], text=True).splitlines()
    # Anonymous scene classes are local text (t); default/adapter virtuals can be
    # weak text (W). Require the exact demangled method, excluding lambda clones.
    hits = {name: [row for row in rows if re.match(r"^[0-9a-fA-F]+\s+[TtWw]\s", row)
                  and row.split(None, 2)[2] == name] for name in NAMES}
    missing = [name for name, matches in hits.items() if not matches]
    if missing:
        raise SystemExit("FAIL missing linked batching methods: " + ", ".join(missing))
    objdump = str(Path(nm).with_name("xtensa-esp32-elf-objdump.exe")) if nm.endswith(".exe") else "xtensa-esp32-elf-objdump"
    assembly = subprocess.check_output([objdump, "-d", "--disassemble=_ZN7visions3App9stepBatchEj", str(ELF)], text=True)
    entry = re.search(r"\bentry\s+a1,\s*(\d+)", assembly)
    if not entry:
        raise SystemExit("FAIL missing Xtensa App::stepBatch stack entry")
    (LAB / "evidence/target-stepbatch-004.disassembly.txt").write_text(assembly, encoding="utf8", newline="\n")
    payload = {"status": "PASS", "scope": "Linked retention probe only; no complete application or target execution",
               "elf_sha256": hashlib.sha256(ELF.read_bytes()).hexdigest(), "symbols": hits,
               "frame_context_bytes": 28, "four_context_array_bytes": 112,
               "step_batch_static_xtensa_entry_bytes": int(entry.group(1)),
               "stack_scope": "Compiler entry frame only; excludes callees, worker task and hardware stack high-water"}
    (LAB / "evidence/target-symbols-004.json").write_text(
        json.dumps(payload, indent=2) + "\n", encoding="utf8", newline="\n")
    for values in hits.values():
        print("\n".join(values))
    print("PASS six exact batching entry points retained in classic ESP32 ELF; hardware NOT-RUN")

if __name__ == "__main__":
    main()
