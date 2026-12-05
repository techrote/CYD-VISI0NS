"""Freeze generated edits as reviewable patches, without touching shared source."""
from pathlib import Path
import difflib
import hashlib
import json
import make_candidate

LAB = Path(__file__).resolve().parents[1]
ROOT = LAB.parents[2]

def patch(base):
    return "".join("".join(difflib.unified_diff(
        (LAB / base / name).read_text().splitlines(True),
        (LAB / "candidate" / name).read_text().splitlines(True),
        fromfile="a/"+name, tofile="b/"+name)) for name in make_candidate.FILES)

def main():
    record = json.loads((LAB / "evidence/base-inputs.json").read_text())
    assert make_candidate.fingerprint.source_tree_sha256(ROOT) == record["base_source_tree_sha256"], "Shared base changed"
    for base, filename in (("batch-base", "live-controls.patch"), ("base", "update-batch-002.patch")):
        (LAB / filename).write_text(patch(base), encoding="utf8", newline="\n")
    hashes = {name:hashlib.sha256((LAB / "candidate" / name).read_bytes()).hexdigest() for name in make_candidate.FILES}
    (LAB / "evidence/candidate-inputs.json").write_text(json.dumps(hashes, indent=2)+"\n", encoding="utf8", newline="\n")
    print("Frozen live-controls.patch, complete update-batch-002.patch and generated input hashes")

if __name__ == "__main__": main()
