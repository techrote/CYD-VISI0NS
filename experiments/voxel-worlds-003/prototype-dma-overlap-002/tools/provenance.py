"""Hash exact experiment inputs, retained evidence and ignored build artifacts."""
from pathlib import Path
import hashlib
import json
import subprocess

LAB=Path(__file__).resolve().parents[1]
REPO=LAB.parents[2]
OUT=LAB/"evidence/provenance.json"
EXCLUDED={"build","candidate","target-build","target-libs","runtime-candidate","runtime-build","__pycache__"}
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def main():
    files={}
    for p in sorted(LAB.rglob("*")):
        if not p.is_file() or p==OUT or any(x in EXCLUDED for x in p.relative_to(LAB).parts):continue
        files[p.relative_to(REPO).as_posix()]=digest(p)
    pairs="".join(p+"\t"+h+"\n" for p,h in sorted(files.items())).encode("utf-8")
    artifacts={}
    for rel in ("build/prepare-tests.exe","build/existing-adapter-tests.exe",
                "target-build/dma-overlap-probe/src/probe.cpp.o",
                "target-build/dma-overlap-probe/firmware.elf","target-build/dma-overlap-probe/firmware.bin",
                "runtime-build/Release/command_live_tests.exe","runtime-build/Release/firmware_live_tests.exe"):
        p=LAB/rel
        if p.is_file():artifacts[p.relative_to(REPO).as_posix()]={"bytes":p.stat().st_size,"sha256":digest(p)}
    shared={}
    for folder in ("src/app","src/kernels","src/kernel_scenes","src/population","src/display","include","tests/firmware","tests/display/esp32_mock"):
        for p in sorted((REPO/folder).rglob("*")):
            if p.is_file() and p.suffix in (".cpp",".h",".hpp",".inc"):
                shared[p.relative_to(REPO).as_posix()]=digest(p)
    for name in ("src/platform/esp32/board.h","src/platform/esp32/telemetry.h","src/platform/esp32/profiler.h","cmake/SourceIdentity.cmake","tools/source_tree_fingerprint.py"):
        shared[name]=digest(REPO/name)
    payload={"scope":"Isolated preparation/live-control patches; native firmware-source model and target compile/link probe; no hardware or serial access",
             "worktree_head":subprocess.check_output(["git","rev-parse","HEAD"],cwd=REPO,text=True).strip(),
             "toolchains":{"host":"MSVC 2022 C++17 /O2 /W4, host RTOS/LCD doubles", "target":"Xtensa ESP32 GCC 8.4.0+2021r2-patch5, Arduino 2.0.17, LovyanGFX 1.2.32; app -O3, libraries/framework -O2"},
             "tree_fingerprint_sha256":hashlib.sha256(pairs).hexdigest(),
             "tree_rule":"SHA256 sorted repository POSIX path + TAB + exact working-copy file SHA256 + LF; provenance JSON and ignored build/candidate trees excluded",
             "files_sha256":files,"shared_compile_inputs_sha256":shared,"local_build_artifacts":artifacts}
    OUT.write_text(json.dumps(payload,indent=2)+"\n",encoding="utf-8",newline="\n")
    print(f"recorded {len(files)} inputs/evidence files, {len(artifacts)} artifacts; tree={payload['tree_fingerprint_sha256']}")
if __name__=="__main__":main()
