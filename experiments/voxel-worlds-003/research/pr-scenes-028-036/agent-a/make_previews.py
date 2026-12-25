from pathlib import Path
import json,hashlib,subprocess
from PIL import Image,ImageDraw
root=Path(r"C:/cyd-diviner/CYD-VISI0NS-pr-review-a");base=Path(__file__).parent;out=base/"evidence/native-previews-001";out.mkdir(parents=True,exist_ok=True)
allrecords=[]
for pr,prefix in [(28,"atlas-"),(30,"strata-"),(31,"volume-")]:
 exe=root/f"build-pr-{pr}-001/Release/visions.exe";inventory=json.loads((root/f"pr-{pr}-snapshot.json").read_text(encoding="utf-8"))
 for item in inventory["files"]:
  p=root/f"pr-{pr}-head"/item["path"]
  assert hashlib.sha256(p.read_bytes()).hexdigest()==item["sha256"],p
 catalog=json.loads(subprocess.check_output([str(exe),"list"],text=True));scenes=[s for s in catalog["scenes"] if s["id"].startswith(prefix)];assert len(scenes)==3
 sheet=Image.new("RGB",(960,3*264),(18,18,22));draw=ImageDraw.Draw(sheet)
 for row,s in enumerate(scenes):
  for preset in range(3):
   key=f"{s['id']}-{preset}";receipts=[];pixels=[]
   for compute in (0,1):
    path=out/f"{key}-compute{compute}.ppm"
    cmd=[str(exe),"render","--scene",s["id"],"--preset",str(preset),"--palette","2","--seed",str(s["seed"]),"--compute",str(compute),"--frames","240","--out",str(path)]
    receipt=json.loads(subprocess.check_output(cmd,text=True));receipts.append(dict(argv=cmd,receipt=receipt))
    with Image.open(path) as im: assert im.size==(320,240);pixels.append(im.convert("RGB").copy())
   assert pixels[0].tobytes()==pixels[1].tobytes()
   for k in ('frame_hash','state_hash','arena_bytes','steps'):assert receipts[0]["receipt"][k]==receipts[1]["receipt"][k]
   assert receipts[0]["receipt"]["arena_bytes"]==101376
   png=out/f"{key}.png";pixels[0].save(png)
   sheet.paste(pixels[0],(preset*320,row*264+24));draw.text((preset*320+4,row*264+5),s["presets"][preset],fill="white")
   allrecords.append(dict(pr=pr,head=inventory["head"],exe_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),id=s["id"],preset=preset,name=s["presets"][preset],native_png=png.name,png_sha256=hashlib.sha256(png.read_bytes()).hexdigest(),rgb_sha256=hashlib.sha256(pixels[0].tobytes()).hexdigest(),receipts=receipts))
   print('PASS',key,flush=True)
 sheet.save(out/f"pr-{pr}-contact.png")
(out/"manifest.json").write_text(json.dumps(dict(scope="source-inventoried exact-head archive native evaluator; unversioned/dirty executable marker expected; HUD off/no scaling. Not LCD GRAM or physical motion evidence.",entries=allrecords),indent=2)+"\n",encoding="utf-8")
