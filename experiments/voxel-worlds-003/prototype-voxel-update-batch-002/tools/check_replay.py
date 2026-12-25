"""Reconstruct frozen candidate from captured base; never reread shared source."""
from pathlib import Path
import hashlib
import json
import subprocess
import make_candidate

LAB=Path(__file__).resolve().parents[1]
ROOT=LAB.parents[2]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    original=LAB.parent/"prototype-voxel-update-batch-001/update-batch.patch"
    base=json.loads((LAB/"evidence/base-inputs.json").read_text())
    assert sha(original)==base["reviewed_batch001_patch_sha256"]
    expected=json.loads((LAB/"evidence/candidate-inputs.json").read_text())
    paths={}
    for lane,patches in (("replay",(original,LAB/"live-controls.patch")),("replay-full",(LAB/"update-batch-002.patch",))):
        output=LAB/"build"/lane
        for name in make_candidate.FILES:
            dest=output/name;dest.parent.mkdir(parents=True,exist_ok=True)
            dest.write_bytes((LAB/"base"/name).read_bytes())
        for patch in patches:
            command=["git","apply","--whitespace=nowarn","--directory="+output.relative_to(ROOT).as_posix(),str(patch)]
            subprocess.run(command,cwd=ROOT,check=True)
        hashes={name:sha(output/name) for name in make_candidate.FILES}
        assert hashes==expected, lane+" does not reconstruct frozen source"
        paths[lane]=hashes
    result={"status":"PASS","scope":"Byte-identical source reconstruction from captured clean base, no compilation/hardware",
        "reviewed_batch001_patch_sha256":sha(original),"live_controls_patch_sha256":sha(LAB/"live-controls.patch"),
        "complete_patch_sha256":sha(LAB/"update-batch-002.patch"),"generated_sha256":paths}
    (LAB/"evidence/replay-001.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf8",newline="\n")
    print("PASS both patch lanes reconstruct all16 frozen candidate inputs byte-identically")

if __name__=="__main__":main()
