"""Native software previews/contact sheets; no target timing claim or scaling."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
from PIL import Image,ImageDraw

HERE=Path(__file__).resolve().parents[1]
def digest(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,default=HERE/'build/Release/lumen_tests.exe');p.add_argument('--output',type=Path,required=True);args=p.parse_args()
 args.output.mkdir(parents=True,exist_ok=False);records=[]
 def render(name,preset,frames,pace=.5,eye=.5,horizon=-1,seed=0x4c554d4e):
  ppm=args.output/(name+'.ppm');png=args.output/(name+'.png')
  command=[str(args.exe.resolve()),'--render',str(ppm.resolve()),str(preset),str(frames),str(pace),str(eye),str(horizon),str(seed)]
  run=subprocess.run(command,text=True,capture_output=True,check=True);row=json.loads(run.stdout)
  assert row['scope']=='NATIVE SOFTWARE ONLY' and row['samples']<=11520 and row['pixels']==76800
  with Image.open(ppm) as image:assert image.size==(320,240);image.save(png)
  row.update(name=name,pace=pace,eye_parameter=eye,horizon_override=horizon,command=command,png_sha256=digest(png),ppm_sha256=digest(ppm));records.append(row)
  return png
 route=[]
 for preset in range(3):
  for frame in (24,184,344,504):route.append((render(f'p{preset}-route-{frame:04}',preset,frame),f'P{preset} · simulation step {frame}'))
 controls=[]
 for name,pace,eye,horizon in (('low-eye',.5,0,-1),('default-eye',.5,.5,-1),('high-eye',.5,1,-1),('horizon-58',.5,.5,58),('horizon-126',.5,.5,126),('fast-pace',1,.5,-1)):
  controls.append((render('control-'+name,0,280,pace,eye,horizon),name))
 def sheet(name,items,columns):
  rows=(len(items)+columns-1)//columns;canvas=Image.new('RGB',(columns*320,rows*262),(10,13,20));draw=ImageDraw.Draw(canvas)
  for i,(path,label) in enumerate(items):
   x=(i%columns)*320;y=(i//columns)*262
   with Image.open(path) as image:canvas.paste(image,(x,y+22))
   draw.text((x+7,y+4),label,fill=(214,228,225))
  canvas.save(args.output/name)
 sheet('route-contact-sheet.png',route,4);sheet('controls-contact-sheet.png',controls,3)
 manifest=dict(scope='NATIVE SOFTWARE ONLY; native320x240; no HUD/scaling; simulation positions, not physical FPS',exe_sha256=digest(args.exe),records=records,
  files={path.name:dict(bytes=path.stat().st_size,sha256=digest(path)) for path in args.output.iterdir() if path.is_file()})
 (args.output/'previews.json').write_text(json.dumps(manifest,indent=2)+'\n')
 print(f'PASS {len(records)} native previews; native resolution preserved; no target FPS claim')
if __name__=='__main__':main()
