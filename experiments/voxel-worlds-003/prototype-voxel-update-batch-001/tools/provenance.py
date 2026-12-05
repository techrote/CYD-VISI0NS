"""Record exact candidate/native evidence inputs and generated-code hashes."""
from pathlib import Path
import hashlib
import importlib.util
import json
import subprocess
LAB = Path(__file__).resolve().parents[1]
ROOT = LAB.parents[2]
spec = importlib.util.spec_from_file_location("source_tree_fingerprint", ROOT / "tools/source_tree_fingerprint.py")
module = importlib.util.module_from_spec(spec); spec.loader.exec_module(module)
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
files = {}
for path in sorted(LAB.rglob("*")):
    if not path.is_file() or any(part in ("candidate", "build", "__pycache__") for part in path.relative_to(LAB).parts): continue
    if path.name == "provenance.json": continue
    files[path.relative_to(ROOT).as_posix()] = sha(path)
generated = {p.relative_to(ROOT).as_posix(): sha(p) for p in sorted((LAB / "candidate").rglob("*")) if p.is_file()}
exe = LAB / "build/Release/batch_tests.exe"
payload = {"scope": "Isolated generated candidate/native equality evidence; no shared firmware edits, target build or hardware",
    "worktree_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
    "unchanged_firmware_source_tree_sha256": module.source_tree_sha256(ROOT),
    "firmware_source_dirty": module.source_tree_dirty(ROOT),
    "host_toolchain": "MSVC19.38 Release C++17 /fp:precise",
    "files_sha256": files, "generated_candidate_sha256": generated,
    "native_executable": {"path": exe.relative_to(ROOT).as_posix(), "bytes": exe.stat().st_size, "sha256": sha(exe)},
    "tree_fingerprint_rule": "SHA256(sorted repository-relative path+TAB+file SHA256+LF); excludes provenance JSON and ignored build/candidate trees",
    "tree_fingerprint_sha256": hashlib.sha256("".join(p + "\t" + h + "\n" for p,h in sorted(files.items())).encode()).hexdigest()}
(LAB / "evidence/provenance.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf8", newline="\n")
print(f"recorded {len(files)} retained files, {len(generated)} generated inputs, native executable hash")
