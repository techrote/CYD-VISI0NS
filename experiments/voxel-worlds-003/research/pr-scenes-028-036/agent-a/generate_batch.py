from pathlib import Path
import difflib,json,hashlib,shutil
root=Path(r"C:/cyd-diviner/CYD-VISI0NS-pr-review-a");out=Path(__file__).parent/"optional-batch-001";out.mkdir(exist_ok=True)
records=[]
for pr,family in [(28,"atlas"),(30,"strata"),(31,"volume")]:
 rel=f"src/population/{family}_voxel.cpp";old=(root/f"pr-{pr}-head"/rel).read_bytes();text=old.decode("utf-8")
 start=text.index("  void update(const FrameContext& f)")
 stop=text.index("  void setHorizonRow",start)
 block=text[start:stop];a=block.index("{")+1;b=block.rfind("}");body=block[a:b]
 assert body.count("project(f.compute);")==1
 body=body.replace("project(f.compute);","")
 newblock="  // Simulation never reads the projected image. Keep every camera/control\n  // context, then rebuild the final cache once. This method also compiles\n  // against pre-batch Scene headers; it overrides the newer virtual hook.\n  void advance(const FrameContext& f) {"+body+"}\n  void update(const FrameContext& f) override { advance(f); project(f.compute); }\n  void updateBatch(const FrameContext* frames,unsigned count) {\n    if(!count)return;\n    for(unsigned i=0;i<count;++i)advance(frames[i]);\n    project(frames[count-1].compute);\n  }\n"
 newtext=text[:start]+newblock+text[stop:]
 # Git stored bytes are LF; preserve that exact convention.
 assert b"\r" not in old
 dst=out/"candidate"/rel;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(newtext.encode("utf-8"))
 patch="".join(difflib.unified_diff(text.splitlines(True),newtext.splitlines(True),fromfile="a/"+rel,tofile="b/"+rel))
 patchpath=out/f"pr-{pr}-exact-batch.patch";patchpath.write_bytes(patch.encode("utf-8"))
 records.append(dict(pr=pr,path=rel,base_sha256=hashlib.sha256(old).hexdigest(),candidate_sha256=hashlib.sha256(dst.read_bytes()).hexdigest(),patch_sha256=hashlib.sha256(patchpath.read_bytes()).hexdigest()))
# Full native candidate uses one exact PR31 source snapshot and only the inherited
# Scene batch hook from current lab. It neither copies current lab engines nor App.
shadow=root/"batch-candidate-001"
if shadow.exists():raise RuntimeError("fresh shadow required")
shutil.copytree(root/"pr-31-head",shadow)
header=shadow/"include/visions/scene.h";text=header.read_text(encoding="utf-8")
needle="  virtual void update(const FrameContext& frame) = 0;\n"
replacement=needle+"  virtual void updateBatch(const FrameContext* frames,unsigned count) {\n    for(unsigned i=0;i<count;++i) update(frames[i]);\n  }\n"
assert text.count(needle)==1;header.write_text(text.replace(needle,replacement),encoding="utf-8",newline="\n")
for r in records:shutil.copyfile(out/"candidate"/r["path"],shadow/r["path"])
(out/"inputs.json").write_text(json.dumps(records,indent=2)+"\n",encoding="utf-8")
print(shadow)
