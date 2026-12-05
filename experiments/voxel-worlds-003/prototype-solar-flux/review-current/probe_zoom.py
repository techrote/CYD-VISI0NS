import importlib.util
from pathlib import Path
from PIL import Image
p=Path('experiments/voxel-worlds-003/prototype-solar-flux/render.py')
spec=importlib.util.spec_from_file_location('solar',p); s=importlib.util.module_from_spec(spec); spec.loader.exec_module(s)
out=Path('experiments/voxel-worlds-003/prototype-solar-flux/review-current')
ims=[]
s.DOME_RADIUS=60.0; s.DOME_HEIGHT=28.0; s.CAMERA_ALTITUDE=5.0; s.HORIZON=130; s.LOOK_TANGENT=0.68
r=45.0; s.SPOTS=((64+r,51.0,5.0,4.0),(64+r,77.0,5.0,4.0),(64-r,51.0,5.0,4.0),(64-r,77.0,5.0,4.0))
w=s.build_world(); loops=s.make_filaments(w[0])
for cam,focal in ((70,120),(70,175),(66,120),(66,175)):
 s.CAMERA_RADIUS=cam; s.FOCAL=focal
 im=s.render(0,36,w,loops); im.save(out/f'zoom-{cam}-{focal}.png'); ims.append(im.resize((160,120)))
sheet=Image.new('RGB',(320,240))
for i,im in enumerate(ims): sheet.paste(im,((i%2)*160,(i//2)*120))
sheet.save(out/'zoom-sheet.png')
