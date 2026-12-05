"""Copy current inputs and apply frozen batch001 plus isolated live controls."""
from pathlib import Path
import hashlib
import importlib.util
import json
import subprocess

LAB = Path(__file__).resolve().parents[1]
ROOT = LAB.parents[2]
OLD = LAB.parent / "prototype-voxel-update-batch-001"
spec = importlib.util.spec_from_file_location("fingerprint", ROOT / "tools/source_tree_fingerprint.py")
fingerprint = importlib.util.module_from_spec(spec); spec.loader.exec_module(fingerprint)
FILES = (
    "include/visions/scene.h", "include/visions/app.h", "include/visions/command.h",
    "src/app/app.cpp", "src/app/command.cpp", "src/platform/esp32/main.cpp",
    "src/population/stormglass_lmn/named_scene.h",
    "src/population/stormglass_lmn/v2l.inc", "src/population/stormglass_lmn/v2m.inc", "src/population/stormglass_lmn/v2n.inc",
    "src/population/stormglass_lmn_l.cpp", "src/population/stormglass_lmn_m.cpp", "src/population/stormglass_lmn_n.cpp",
    "src/population/stormglass_lmn.h", "src/population/stormglass_lmn/stormglass_v2l.h", "src/population/stormglass_lmn/stormglass_v2m.h",
)

def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def apply(patch):
    directory = (LAB / "candidate").relative_to(ROOT).as_posix()
    subprocess.run(["git", "apply", "--check", "--directory="+directory, str(patch)], cwd=ROOT, check=True)
    subprocess.run(["git", "apply", "--directory="+directory, str(patch)], cwd=ROOT, check=True)

def main():
    inventory = json.loads((OLD / "evidence/provenance.json").read_text())
    original_patch = OLD / "update-batch.patch"
    assert sha(original_patch) == inventory["files_sha256"][original_patch.relative_to(ROOT).as_posix()]
    record = {"base_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
              "base_source_tree_sha256": fingerprint.source_tree_sha256(ROOT),
              "base_source_dirty": fingerprint.source_tree_dirty(ROOT),
              "reviewed_batch001_patch_sha256": sha(original_patch), "base_normalized_lf_sha256": {}}
    for name in FILES:
        text = (ROOT / name).read_text(encoding="utf8")
        record["base_normalized_lf_sha256"][name] = hashlib.sha256(text.encode()).hexdigest()
        for directory in ("base", "candidate"):
            path = LAB / directory / name; path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf8", newline="\n")
    apply(original_patch)
    for name in FILES:
        path = LAB / "batch-base" / name; path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes((LAB / "candidate" / name).read_bytes())
    live_patch = LAB / "live-controls.patch"
    if live_patch.exists():
        apply(live_patch)
        record["live_controls_patch_sha256"] = sha(live_patch)
    (LAB / "evidence").mkdir(exist_ok=True)
    (LAB / "evidence/base-inputs.json").write_text(json.dumps(record, indent=2)+"\n", encoding="utf8", newline="\n")
    print("Generated current-source candidate with reviewed batch001 patch; shared firmware untouched")

if __name__ == "__main__": main()
