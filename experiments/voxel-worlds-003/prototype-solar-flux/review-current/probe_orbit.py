import importlib.util
from pathlib import Path
from PIL import Image
p=Path('experiments/voxel-worlds-003/prototype-solar-flux/render.py')
spec=importlib.util.spec_from_file_location('solar',p); s=importlib.util.module_from_spec(spec); spec.loader.exec_module(s)
out=Path('experiments/voxel-worlds-003/prototype-solar-flux/review-current')
s.DOME_RADIUS=60.0; s.DOME_HEIGHT=28.0; s.CAMERA_RADIUS=70.0; s.CAMERA_ALTITUDE=8.0; s.HORIZON=130; s.FOCAL=130.0; s.LOOK_TANGENT=.40
r=46.0; s.SPOTS=((64+r,51.0,5.0,4.0),(64+r,77.0,5.0,4.0),(64-r,51.0,5.0,4.0),(64-r,77.0,5.0,4.0))
w=s.build_world(); loops=s.make_filaments(w[0]); fs=[s.render(f,144,w,loops) for f in (0,12,72,108)]
sheet=Image.new('RGB',(640,480))
for i,im in enumerate(fs): sheet.paste(im,(i%2*320,i//2*240))
sheet.save(out/'orbit-candidates.png')
