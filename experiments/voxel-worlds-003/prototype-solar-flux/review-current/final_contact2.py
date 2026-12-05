from PIL import Image, ImageDraw
from pathlib import Path
p=Path('experiments/voxel-worlds-003/prototype-solar-flux/motion.gif')
im=Image.open(p); picks=(0,12,36,72,108,132); sheet=Image.new('RGB',(960,480)); d=ImageDraw.Draw(sheet)
for i,n in enumerate(picks):
 im.seek(n); f=im.convert('RGB'); x=(i%3)*320; y=(i//3)*240; sheet.paste(f,(x,y)); d.rectangle((x,y,x+36,y+14),fill='black'); d.text((x+2,y+1),str(n),fill='white')
sheet.save('experiments/voxel-worlds-003/prototype-solar-flux/review-current/final-contact-2.png')
