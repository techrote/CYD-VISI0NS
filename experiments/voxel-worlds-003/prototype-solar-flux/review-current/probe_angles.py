import importlib.util
from pathlib import Path
from PIL import Image
p = Path('experiments/voxel-worlds-003/prototype-solar-flux/render.py')
spec = importlib.util.spec_from_file_location('solar', p)
s = importlib.util.module_from_spec(spec)
spec.loader.exec_module(s)
out = Path('experiments/voxel-worlds-003/prototype-solar-flux/review-current')
world = s.build_world(); loops = s.make_filaments(world[0])
ims=[]
for angle in (0.65, 0.95, 1.20, 1.40):
    s.LOOK_TANGENT=angle
    s.HORIZON=130
    s.FOCAL=105.0
    s.CAMERA_RADIUS=64.0
    im=s.render(0,36,world,loops)
    im.save(out / f'angle-{angle:.2f}.png')
    ims.append(im.resize((160,120)))
sheet=Image.new('RGB',(320,240))
for i,im in enumerate(ims): sheet.paste(im,((i%2)*160,(i//2)*120))
sheet.save(out/'angle-sheet.png')
