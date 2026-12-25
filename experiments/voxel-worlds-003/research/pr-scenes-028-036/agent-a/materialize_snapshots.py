"""Reconstruct exact reviewed source subsets from immutable local git objects."""
import argparse,hashlib,io,json,subprocess,zipfile
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument("--repo",type=Path,required=True);p.add_argument("--out",type=Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False)
for pr in (28,30,31):
 manifest=json.loads((Path(__file__).parent/f"pr-{pr}-snapshot.json").read_text(encoding="utf-8"));names=[x["path"] for x in manifest["files"]]
 raw=subprocess.check_output(["git","-C",str(a.repo),"archive","--format=zip",manifest["head"],"--",*names]);out=a.out/f"pr-{pr}-head";out.mkdir()
 z=zipfile.ZipFile(io.BytesIO(raw))
 assert set(z.namelist())-set(names)=={n for n in z.namelist() if n.endswith("/")}
 for name in names:
  path=Path(name);assert not path.is_absolute() and ".." not in path.parts
  dst=out/path;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(z.read(name))
 for item in manifest["files"]:assert hashlib.sha256((out/item["path"]).read_bytes()).hexdigest()==item["sha256"],item["path"]
 print(f"PASS PR{pr} {manifest['head']}: {len(names)} exact files",flush=True)
