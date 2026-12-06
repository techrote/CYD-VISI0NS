"""Native320x240 scene previews only; no HUD/scaling/ports/physical FPS."""
import hashlib,json,subprocess,tempfile
from pathlib import Path
from PIL import Image,ImageDraw
HERE=Path(__file__).resolve().parent;BASE=Path('C:/cyd-diviner/CYD-VISI0NS-pr-review-b');OUT=HERE/'previews-001'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
SPECS={32:{'kinetic-cosmos':(2,3,5),'kinetic-life':(3,7,2),'kinetic-machina':(4,3,1)},33:{'aether-storm':(2,6,1),'aether-ecology':(7,4,2),'aether-cosmos':(1,5,1)},34:{'hydro-mirror':(2,1,6),'hydro-shoals':(2,7,5),'hydro-rivers':(2,1,4)}}
def image(exe,info,preset,palette,stem):
 receipts=[];pixels=[]
 with tempfile.TemporaryDirectory(prefix='NATIVE-PR-PREVIEW-') as directory:
  for compute in (0,1):
   ppm=Path(directory)/f'{compute}.ppm';args=[str(exe),'render','--scene',info['id'],'--preset',str(preset),'--palette',str(palette),'--seed',str(info['seed']),'--compute',str(compute),'--frames','240','--out',str(ppm)]
   receipts.append(json.loads(subprocess.run(args,capture_output=True,text=True,check=True).stdout))
   with Image.open(ppm) as im:assert im.size==(320,240);rgb=im.convert('RGB');pixels.append(rgb.tobytes())
   if compute:rgb.save(OUT/(stem+'.png'))
 assert pixels[0]==pixels[1] and all(receipts[0][k]==receipts[1][k] for k in ('state_hash','frame_hash','arena_bytes'))
 return receipts
OUT.mkdir(exist_ok=False);records=[]
for n,families in SPECS.items():
 root=BASE/f'pr-{n}';exe=root/'build-native/Release/visions.exe';source=json.loads((root/'SNAPSHOT-INPUTS.json').read_text())
 catalog=json.loads(subprocess.run([str(exe),'list'],capture_output=True,text=True,check=True).stdout);entries={s['id']:s for s in catalog['scenes']};tiles=[]
 for ident,palettes in families.items():
  for preset,palette in enumerate(palettes):
   info=entries[ident];stem=f'pr{n}-{ident}-p{preset}';receipts=image(exe,info,preset,palette,stem)
   records.append(dict(pr=n,head=source['exact_head'],scene=ident,preset=preset,name=info['presets'][preset],palette=palette,seed=info['seed'],receipts=receipts,png_sha256=sha(OUT/(stem+'.png')),exe_sha256=sha(exe)))
   tiles.append((OUT/(stem+'.png'),info['presets'][preset]))
 canvas=Image.new('RGB',(960,786),(10,13,20));draw=ImageDraw.Draw(canvas)
 for i,(path,label) in enumerate(tiles):
  x=i%3*320;y=i//3*262
  with Image.open(path) as im:canvas.paste(im,(x,y+22))
  draw.text((x+6,y+4),label,fill=(225,230,235))
 canvas.save(OUT/f'pr{n}-contact-sheet.png')
 for path,expected in source['files'].items():assert sha(root/path)==expected['sha256'],path
 print(f'PR{n}:9native presets, serial/parallel exact, source unchanged',flush=True)
(OUT/'manifest.json').write_text(json.dumps(dict(scope='NATIVE SOFTWARE ONLY; archive build remains unversioned/dirty; no clean firmware/physical claim',records=records,files={p.name:dict(bytes=p.stat().st_size,sha256=sha(p)) for p in OUT.iterdir() if p.is_file()}),indent=2)+'\n')
