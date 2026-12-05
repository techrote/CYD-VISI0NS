import importlib.util
from pathlib import Path
from PIL import Image
p=Path('experiments/voxel-worlds-003/prototype-solar-flux/render.py')
spec=importlib.util.spec_from_file_location('solar_flux',p)
s=importlib.util.module_from_spec(spec); spec.loader.exec_module(s)
im=s.render(0)
assert im.size == (320,240)
g=Image.open('experiments/voxel-worlds-003/prototype-solar-flux/motion.gif')
assert g.size == (320,240) and g.n_frames == 144 and g.info.get('duration') == 50
print('direct render() without supplied world/paths:', im.size)
print('motion loop:', g.size, g.n_frames, 'frames,', g.info.get('duration'), 'ms/frame')
