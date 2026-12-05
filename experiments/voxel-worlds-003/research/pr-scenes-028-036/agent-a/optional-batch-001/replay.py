"""Replay the frozen optional patch; no donor/shared checkout modification."""
import argparse,hashlib,json,subprocess
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument("--repo",type=Path,required=True);p.add_argument("--out",type=Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False);root=Path(__file__).parent
items=json.loads((root/"inputs.json").read_text(encoding="utf-8"))
for item in items:
 dst=a.out/item["path"];dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(subprocess.check_output(["git","-C",str(a.repo),"show","594f8a2c6170f828c1e77f1887ea476d6157981c:"+item["path"]]));assert hashlib.sha256(dst.read_bytes()).hexdigest()==item["base_sha256"]
patch=(root/"tip36-exact-batch.patch").resolve()
for args in (("--check",),()):subprocess.run(["git","-c","core.autocrlf=false","-c","core.eol=lf","apply",*args,str(patch)],cwd=a.out,check=True)
for item in items:assert hashlib.sha256((a.out/item["path"]).read_bytes()).hexdigest()==item["candidate_sha256"]
print("PASS: all three candidate source files are byte-identical to the reviewed patch output")
