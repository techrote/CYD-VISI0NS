"""Render actual portable compositor output; these are not LCD photographs."""
import hashlib
import json
from pathlib import Path
import subprocess
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
linux='/mnt/'+ROOT.drive[0].lower()+ROOT.as_posix()[2:]
subprocess.run(['wsl','--cd',linux,'g++','-std=c++17','-O2','src/composite_kernels.cpp',
                'tools/render_composite_preview.cpp','-o','/tmp/visions-composite-preview'],check=True)
subprocess.run(['wsl','--cd',linux,'/tmp/visions-composite-preview'],check=True)
labels=['Two fields, 50% alpha','Feathered alpha mask','Four ordered layers','ARGB1555 binary alpha',
        'RGB222: half / solid / black','RGBA2222: thirds','RGB222: masked invert']
fig,axes=plt.subplots(3,3,figsize=(12,9))
for index,axis in enumerate(axes.flat):
    axis.axis('off')
    if index<len(labels):
        axis.imshow(Image.open(ROOT/f'evidence/composite-preview-{index}.ppm'),interpolation='nearest')
        axis.set_title(labels[index],fontsize=11)
fig.suptitle('Native compositor output, frame 17 — host simulation, not hardware recording',fontsize=13)
fig.tight_layout()
path=ROOT/'evidence/composite-preview.png'
fig.savefig(path,dpi=140); plt.close(fig)
sources=['src/composite_kernels.cpp','src/composite_kernels.h','tools/render_composite_preview.cpp','tools/render_composite_preview.py']
manifest={'classification':'host simulation; not a CYD photograph','frame':17,'scenes':labels,
          'artifact_sha256':hashlib.sha256(path.read_bytes()).hexdigest(),
          'source_sha256':{p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest() for p in sources}}
(ROOT/'evidence/composite-preview.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(path)
