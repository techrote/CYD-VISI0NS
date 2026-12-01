"""Verify LCD readback pixels against native references and build a labelled gallery."""
import argparse
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
from screenshots import EFFECTS, MATERIAL_EFFECTS

ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('directory',type=Path)
a=p.parse_args()
results=[]
captures=json.loads((a.directory/'index.json').read_text())
selected=[entry['context']['scene'] for entry in captures]
if not selected or any(effect not in EFFECTS for effect in selected):
    raise ValueError('Screenshot index is empty or contains an unknown effect')
for i,effect in enumerate(selected):
    metadata=json.loads((a.directory/(effect+'.json')).read_text())
    actual=(a.directory/(effect+'.rgb565le')).read_bytes()
    png=a.directory/(effect+'.png')
    if hashlib.sha256(actual).hexdigest()!=metadata['rgb565le_sha256'] or hashlib.sha256(png.read_bytes()).hexdigest()!=metadata['png_sha256']:
        raise ValueError('Changed LCD artifact: '+effect)
    if effect=='oil':
        reference=ROOT/'evidence/preview-oil-4.rgb565le'
        expected=reference.read_bytes()
    elif effect in MATERIAL_EFFECTS:
        frame=int(metadata['context']['frame'])
        reference=ROOT/f'evidence/material-native-002/{effect}-t{frame:03d}.rgb565le'
        expected=reference.read_bytes()
    elif effect.startswith('mask-'):
        reference=ROOT/f'evidence/native-mask-preview-{effect.split("-")[1]}.rgb565le'
        expected=reference.read_bytes()
    else:
        reference=ROOT/f'evidence/composite-preview-{EFFECTS.index(effect)}.ppm'
        with Image.open(reference) as image:
            if image.size!=(320,240): raise ValueError('Reference dimensions differ')
            rgb=image.convert('RGB').tobytes()
        values=[]
        for offset in range(0,len(rgb),3):
            r,g,b=rgb[offset:offset+3]
            values.append((((r*31+127)//255)<<11)|(((g*63+127)//255)<<5)|((b*31+127)//255))
        expected=b''.join(v.to_bytes(2,'little') for v in values)
    if len(actual)!=153600 or len(expected)!=153600: raise ValueError('Frame dimensions differ')
    different=sum(actual[j:j+2]!=expected[j:j+2] for j in range(0,len(actual),2))
    results.append({'effect':effect,'pixels':76800,'different_pixels':different,
                    'reference':reference.as_posix(),'reference_rgb565le_sha256':hashlib.sha256(expected).hexdigest(),
                    'lcd_rgb565le_sha256':hashlib.sha256(actual).hexdigest(),'firmware_sha256':metadata['firmware_sha256']})
    print(effect,':',different,'different pixels',flush=True)
report={'classification':'LCD controller GRAM compared with native frame17 reference; not optical measurement',
        'pixels':sum(r['pixels'] for r in results),'different_pixels':sum(r['different_pixels'] for r in results),'results':results}
(a.directory/'comparison.json').write_text(json.dumps(report,indent=2)+'\n')
columns=4
gallery_rows=(len(selected)+columns-1)//columns
gallery=Image.new('RGB',(columns*320,42+gallery_rows*260),(24,24,28)); draw=ImageDraw.Draw(gallery)
try: font=ImageFont.truetype('C:/Windows/Fonts/consola.ttf',16)
except OSError: font=ImageFont.load_default()
draw.text((12,8),'CYD LCD GRAM readbacks | frame 17 | controller pixels, not photographs',font=font,fill='white')
for i,effect in enumerate(selected):
    x=(i%columns)*320; y=42+(i//columns)*260
    draw.text((x+8,y),effect,font=font,fill='white')
    with Image.open(a.directory/(effect+'.png')) as image: gallery.paste(image,(x,y+20))
gallery.save(a.directory/'gallery.png')
text=['# LCD controller screenshots','',
      'These PNGs come from LCD GRAM read through the configured 4 MHz SPI path. Raw RGB565LE, serial capture, FNV, firmware/source provenance and PNG hashes are preserved. They are not camera photographs or scanout/tearing measurements.',
      '',f"At frame17, {report['pixels']:,} pixels were compared with native references; {report['different_pixels']:,} differ. Exact hashes and source paths are in comparison.json.",
      '', '| Effect | LCD readback | Different pixels |','| --- | --- | ---: |']
for r in results: text.append(f"| {r['effect']} | [PNG]({r['effect']}.png) | {r['different_pixels']} |")
text+=['','![LCD screenshot gallery](gallery.png)','']
(a.directory/'README.md').write_text('\n'.join(text),encoding='utf-8')
if report['different_pixels']: raise SystemExit('Readback/reference mismatch: inspect comparison.json')
