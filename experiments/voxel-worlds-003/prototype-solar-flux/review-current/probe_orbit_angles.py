import importlib.util
from pathlib import Path
from PIL import Image, ImageDraw
p=Path('experiments/voxel-worlds-003/prototype-solar-flux/render.py'); spec=importlib.util.spec_from_file_location('solar',p); s=importlib.util.module_from_spec(spec); spec.loader.exec_module(s)
out=Path('experiments/voxel-worlds-003/prototype-solar-flux/review-current')
w=s.build_world(); loops=s.make_filaments(w[0])
for angle in (.65,.90,1.15):
 s.LOOK_TANGENT=angle; s.CAMERA_ALTITUDE=12.0
 ims=[s.render(f,36,w,loops) for f in (0,6,18,30)]
 sh=Image.new('RGB',(640,480)); d=ImageDraw.Draw(sh)
 for i,im in enumerate(ims):
  x=(i%2)*320;y=(i//2)*240;sh.paste(im,(x,y));d.rectangle((x,y,x+40,y+16),fill=(0,0,0));d.text((x+2,y+1),str((0,6,18,30)[i]),fill=(255,255,255))
 sh.save(out/f'angle-orbit-{angle:.2f}.png')
