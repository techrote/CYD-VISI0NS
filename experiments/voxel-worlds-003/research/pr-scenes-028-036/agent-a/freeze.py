"""Freeze/check this lane's byte evidence; never operate firmware or UART."""
from pathlib import Path
import argparse,hashlib,json
p=argparse.ArgumentParser();p.add_argument("--check",action="store_true");a=p.parse_args();root=Path(__file__).parent;receipt=root/"provenance-001.json"
def rows():
 return [dict(path=x.relative_to(root).as_posix(),bytes=x.stat().st_size,sha256=hashlib.sha256(x.read_bytes()).hexdigest()) for x in sorted(root.rglob("*")) if x.is_file() and x!=receipt and "__pycache__" not in x.parts]
items=rows();tree=hashlib.sha256(json.dumps(items,sort_keys=True,separators=(",",":"),ensure_ascii=True).encode()).hexdigest()
if a.check:
 expected=json.loads(receipt.read_text(encoding="utf-8"));assert items==expected["files"] and tree==expected["evidence_tree_sha256"],"Evidence bytes changed"
else:
 assert not receipt.exists(),"Frozen receipt exists; preserve it and create a new checkpoint"
 receipt.write_text(json.dumps(dict(schema=1,scope="Independent lane A exact-head source review/import/native/ET_REL/preview/optional batch evidence. This evidence-tree SHA is not a firmware source fingerprint or physical qualification.",evidence_tree_sha256=tree,files=items),indent=2)+"\n",encoding="utf-8",newline="\n")
print("PASS",len(items),"files",tree)
