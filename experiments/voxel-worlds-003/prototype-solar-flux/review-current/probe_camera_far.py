import importlib.util
from pathlib import Path
from PIL import Image, ImageDraw
p=Path('experiments/voxel-worlds-003/prototype-solar-flux/render.py'); spec=importlib.util.spec_from_file_location('solar',p); s=importlib.util.module_from_spec(spec); spec.loader.exec_module(s)
out=Path('experiments/voxel-worlds-003/prototype-solar-flux/review-current')
s.CAMERA_RADIUS=75.0;s.FOCAL=160.0;s.CAMERA_ALTITUDE=14.0;s.LOOK_TANGENT=.45
w=s.build_world(); loops=s.make_filaments(w[0]); frames=(0,12,36,72,108,132)
sh=Image.new('RGB',(960,480));d=ImageDraw.Draw(sh)
for i,n in enumerate(frames):
 im=s.render(n,144,w,loops);x=(i%3)*320;y=(i//3)*240;sh.paste(im,(x,y));d.rectangle((x,y,x+36,y+14),fill='black');d.text((x+2,y+1),str(n),fill='white')
sh.save(out/'camera-far-contact.png')
