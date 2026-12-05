import importlib.util
from pathlib import Path
from PIL import Image
p = Path('experiments/voxel-worlds-003/prototype-solar-flux/render.py')
spec = importlib.util.spec_from_file_location('solar', p); s=importlib.util.module_from_spec(spec); spec.loader.exec_module(s)
out=Path('experiments/voxel-worlds-003/prototype-solar-flux/review-current')
w=s.build_world(); loops=s.make_filaments(w[0]); ims=[]
s.LOOK_TANGENT=1.2; s.CAMERA_RADIUS=64.0; s.FOCAL=105.0
for eye,horizon in ((15,70),(25,80),(32,88),(40,96)):
 s.CAMERA_ALTITUDE=eye; s.HORIZON=horizon
 im=s.render(0,36,w,loops); im.save(out/f'eye-{eye}.png'); ims.append(im.resize((160,120)))
sheet=Image.new('RGB',(320,240))
for i,im in enumerate(ims): sheet.paste(im,((i%2)*160,(i//2)*120))
sheet.save(out/'eye-sheet.png')
