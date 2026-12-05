import importlib.util, math
from pathlib import Path
from PIL import Image
p=Path('experiments/voxel-worlds-003/prototype-solar-flux/render.py')
spec=importlib.util.spec_from_file_location('solar',p); s=importlib.util.module_from_spec(spec); spec.loader.exec_module(s)
out=Path('experiments/voxel-worlds-003/prototype-solar-flux/review-current')
s.DOME_RADIUS=60.0; s.DOME_HEIGHT=28.0; s.CAMERA_RADIUS=70.0; s.CAMERA_ALTITUDE=8.0; s.HORIZON=140; s.FOCAL=130.0; s.LOOK_TANGENT=.40
r=46.0; s.SPOTS=((64+r,51.0,5.0,4.0),(64+r,77.0,5.0,4.0),(64-r,51.0,5.0,4.0),(64-r,77.0,5.0,4.0))
w=s.build_world(); loops=s.make_filaments(w[0]); im=s.render(0,36,w,loops)
d=math.sqrt(s.CAMERA_RADIUS**2+s.CAMERA_ALTITUDE**2)
radpx=s.FOCAL*s.DOME_RADIUS/math.sqrt(d*d-s.DOME_RADIUS*s.DOME_RADIUS)
cx=s.WIDTH/2-math.tan(s.LOOK_TANGENT)*s.FOCAL
cy=s.HORIZON+s.CAMERA_ALTITUDE*s.FOCAL/(s.CAMERA_RADIUS*math.cos(s.LOOK_TANGENT))
pix=im.load()
for y in range(s.HEIGHT):
 for x in range(s.WIDTH):
  if (x-cx)**2+(y-cy)**2>radpx**2: pix[x,y]=(0,0,0)
im.save(out/'masked-globe.png')
