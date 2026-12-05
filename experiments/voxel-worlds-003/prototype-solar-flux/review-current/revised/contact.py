from PIL import Image, ImageDraw
from pathlib import Path
p=Path('experiments/voxel-worlds-003/prototype-solar-flux/review-current/revised/motion.gif')
im=Image.open(p)
frames=[0,3,9,18,27,35]
sheet=Image.new('RGB',(960,480))
d=ImageDraw.Draw(sheet)
for i,n in enumerate(frames):
 im.seek(n); f=im.convert('RGB'); x=(i%3)*320; y=(i//3)*240; sheet.paste(f,(x,y)); d.rectangle((x,y,x+25,y+14),fill=(0,0,0)); d.text((x+3,y+2),str(n),fill='white')
sheet.save('experiments/voxel-worlds-003/prototype-solar-flux/review-current/revised/contact.png')
