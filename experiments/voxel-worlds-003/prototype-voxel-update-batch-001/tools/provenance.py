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
    if not path.is_file() or any(part in ("candidate", "build", "target-build", "target-libs", "__pycache__") for part in path.relative_to(LAB).parts): continue
    if path.name == "provenance.json": continue
    files[path.relative_to(ROOT).as_posix()] = sha(path)
generated = {p.relative_to(ROOT).as_posix(): sha(p) for p in sorted((LAB / "candidate").rglob("*")) if p.is_file()}
inputs = json.loads((LAB / "evidence/candidate-inputs.json").read_text(encoding="utf8"))
current_tree = module.source_tree_sha256(ROOT)
assert current_tree == inputs["base_firmware_source_tree_sha256"], "Shared firmware inputs changed since generation; regenerate/rebuild before recording"
artifacts = [LAB / "build/Release" / name for name in ("batch_tests.exe", "batch_scheduler_0.exe", "batch_scheduler_1.exe")]
artifacts += [LAB / "target-build/voxel-batch-probe" / name for name in ("firmware.elf", "firmware.bin")]
shared = {}
for folder in ("include", "src", "tests/firmware", "tests/display/esp32_mock"):
    for path in sorted((ROOT / folder).rglob("*")):
        if path.is_file(): shared[path.relative_to(ROOT).as_posix()] = sha(path)
payload = {"scope": "Isolated generated candidate/native equality and actual-main scheduler model plus classic ESP32 linked-method probe; no shared firmware edits or hardware",
    "worktree_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
    "unchanged_firmware_source_tree_sha256": current_tree,
    "firmware_source_dirty": module.source_tree_dirty(ROOT),
    "host_toolchain": "MSVC19.38 Release C++17 /fp:precise",
    "files_sha256": files, "generated_candidate_sha256": generated,
    "shared_source_inventory_sha256": shared,
    "shared_inventory_scope": "All include/src and firmware-model/mock source files, a superset of compiled inputs; candidate replacements are separately fingerprinted",
    "built_artifacts": [{"path": p.relative_to(ROOT).as_posix(), "bytes": p.stat().st_size, "sha256": sha(p)} for p in artifacts],
    "tree_fingerprint_rule": "SHA256(sorted repository-relative path+TAB+file SHA256+LF); excludes provenance JSON and ignored build/candidate trees",
    "tree_fingerprint_sha256": hashlib.sha256("".join(p + "\t" + h + "\n" for p,h in sorted(files.items())).encode()).hexdigest()}
(LAB / "evidence/provenance.json").write_text(json.dumps(payload, indent=2) + "\n", encoding="utf8", newline="\n")
print(f"recorded {len(files)} retained files, {len(generated)} generated inputs, {len(shared)} shared source hashes and {len(artifacts)} built artifacts")
