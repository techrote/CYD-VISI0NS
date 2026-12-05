"""Inventory frozen isolated source, model inputs, evidence and native binaries."""
from pathlib import Path
import hashlib
import json
import subprocess

LAB = Path(__file__).resolve().parents[1]
ROOT = LAB.parents[2]
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    base = json.loads((LAB / "evidence/base-inputs.json").read_text())
    candidate = json.loads((LAB / "evidence/candidate-inputs.json").read_text())
    assert all(sha(LAB / "candidate" / name) == value for name,value in candidate.items()), "Generated source changed"
    shared = json.loads((LAB / "evidence/shared-build-inputs-001.json").read_text())["sha256"]
    assert all(sha(ROOT / name) == value for name,value in shared.items()), "Shared compilation inputs changed"
    skipped = {"candidate", "base", "batch-base", "build", "__pycache__"}
    retained = {p.relative_to(ROOT).as_posix():sha(p) for p in sorted(LAB.rglob("*"))
                if p.is_file() and not (set(p.relative_to(LAB).parts)&skipped) and p.name != "provenance.json"}
    generated = {}
    for folder in ("candidate", "base", "batch-base"):
        for p in sorted((LAB/folder).rglob("*")):
            if p.is_file():generated[p.relative_to(ROOT).as_posix()] = sha(p)
    for name in ("legacy_main.cpp", "model_include/visions/build.h"):
        p=LAB/"build"/name;generated[p.relative_to(ROOT).as_posix()] = sha(p)
    artifacts=[]
    for name in ("batch_api_exact.exe", "batch_live_protocol.exe", "batch_legacy_main.exe"):
        p=LAB/"build/Release"/name
        artifacts.append(dict(path=p.relative_to(ROOT).as_posix(),bytes=p.stat().st_size,sha256=sha(p)))
    payload={"scope":"Isolated exact source/actual-main software qualification; no target build, ports or hardware",
        "base":base,"toolchain":"MSVC19.38 Release C++17 /fp:precise",
        "files_sha256":retained,"generated_inputs_sha256":generated,"shared_build_inputs_sha256":shared,"built_artifacts":artifacts,
        "test_identity_scope":"Synthetic 12-character source and 64-character tree marker only for actual OTA-length model telemetry; not a firmware identity",
        "tree_fingerprint_rule":"SHA256(sorted repo-relative path+TAB+fileSHA256+LF); retained inputs exclude provenance itself and ignored generated/build trees",
        "tree_fingerprint_sha256":hashlib.sha256("".join(n+"\t"+v+"\n" for n,v in sorted(retained.items())).encode()).hexdigest()}
    (LAB/"evidence/provenance.json").write_text(json.dumps(payload,indent=2)+"\n",encoding="utf8",newline="\n")
    print(f"Recorded {len(retained)} retained files, {len(generated)} generated inputs, {len(shared)} shared inputs, {len(artifacts)} native artifacts")

if __name__ == "__main__":main()
