import importlib.util
from pathlib import Path
from PIL import Image
p=Path('experiments/voxel-worlds-003/prototype-solar-flux/render.py')
spec=importlib.util.spec_from_file_location('solar',p); s=importlib.util.module_from_spec(spec); spec.loader.exec_module(s)
out=Path('experiments/voxel-worlds-003/prototype-solar-flux/review-current')
ims=[]
for i,(radius,angle) in enumerate(((52,0.35),(52,0.65),(60,0.35),(60,0.65))):
 s.DOME_RADIUS=radius; s.DOME_HEIGHT=28.0; s.CAMERA_RADIUS=radius+16.0; s.CAMERA_ALTITUDE=8.0; s.HORIZON=125; s.FOCAL=130.0; s.LOOK_TANGENT=angle
 # positions placed close to the visible eastern limb
 r=radius*0.78; s.SPOTS=((64+r,51.0,5.0,4.0),(64+r,77.0,5.0,4.0),(64-r,51.0,5.0,4.0),(64-r,77.0,5.0,4.0))
 w=s.build_world(); loops=s.make_filaments(w[0]); im=s.render(0,36,w,loops)
 im.save(out/f'dome-{radius}-angle-{angle:.2f}.png'); ims.append(im.resize((160,120)))
sheet=Image.new('RGB',(320,240))
for i,im in enumerate(ims): sheet.paste(im,((i%2)*160,(i//2)*120))
sheet.save(out/'dome-sheet.png')
