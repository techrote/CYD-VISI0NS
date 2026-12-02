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
    context=metadata['context']
    width,height=int(context['width']),int(context['height'])
    orientation=context.get('orientation','landscape')
    if hashlib.sha256(actual).hexdigest()!=metadata['rgb565le_sha256'] or hashlib.sha256(png.read_bytes()).hexdigest()!=metadata['png_sha256']:
        raise ValueError('Changed LCD artifact: '+effect)
    if effect=='oil':
        reference=ROOT/'evidence/preview-oil-4.rgb565le'
        expected=reference.read_bytes()
    elif effect in MATERIAL_EFFECTS:
        frame=int(context['frame'])
        if orientation in {'portrait','portrait-flipped'}:
            if effect not in {'fire','smoke','steam'}:
                raise ValueError('Unsupported portrait material capture: '+effect)
            reference=ROOT/f'evidence/material-native-portrait-001/{effect}-t{frame:03d}.rgb565le'
        elif effect in {'acid','caustics','prismatic'}:
            reference=ROOT/f'evidence/material-native-003/{effect}-t{frame:03d}.rgb565le'
        else:
            reference=ROOT/f'evidence/material-native-002/{effect}-t{frame:03d}.rgb565le'
        expected=reference.read_bytes()
    elif effect.startswith('mask-'):
        reference=ROOT/f'evidence/native-mask-preview-{effect.split("-")[1]}.rgb565le'
        expected=reference.read_bytes()
    elif effect in {'deltav','trench'}:
        reference=ROOT/f'evidence/material-trench-flight-candidate-001/host-frames/trench-t{int(metadata["context"]["frame"]):03d}.ppm'
        with Image.open(reference) as image:
            if image.size!=(width,height): raise ValueError('Reference dimensions differ')
            rgb=image.convert('RGB').tobytes()
        values=[]
        for offset in range(0,len(rgb),3):
            r,g,b=rgb[offset:offset+3]
            values.append((((r>>3)&31)<<11)|(((g>>2)&63)<<5)|((b>>3)&31))
        expected=b''.join(v.to_bytes(2,'little') for v in values)
    elif effect=='cockpit':
        reference=ROOT/f'evidence/material-cockpit-candidate-001/host-frames/cockpit-t{int(metadata["context"]["frame"]):03d}.ppm'
        with Image.open(reference) as image:
            if image.size!=(width,height): raise ValueError('Reference dimensions differ')
            rgb=image.convert('RGB').tobytes()
        values=[]
        for offset in range(0,len(rgb),3):
            r,g,b=rgb[offset:offset+3]
            values.append((((r>>3)&31)<<11)|(((g>>2)&63)<<5)|((b>>3)&31))
        expected=b''.join(v.to_bytes(2,'little') for v in values)
    else:
        reference=ROOT/f'evidence/composite-preview-{EFFECTS.index(effect)}.ppm'
        with Image.open(reference) as image:
            if image.size!=(width,height): raise ValueError('Reference dimensions differ')
            rgb=image.convert('RGB').tobytes()
        values=[]
        for offset in range(0,len(rgb),3):
            r,g,b=rgb[offset:offset+3]
            values.append((((r*31+127)//255)<<11)|(((g*63+127)//255)<<5)|((b*31+127)//255))
        expected=b''.join(v.to_bytes(2,'little') for v in values)
    if len(actual)!=width*height*2 or len(expected)!=width*height*2: raise ValueError('Frame dimensions differ')
    different=sum(actual[j:j+2]!=expected[j:j+2] for j in range(0,len(actual),2))
    results.append({'effect':effect,'width':width,'height':height,'orientation':orientation,
                    'pixels':width*height,'different_pixels':different,
                    'reference':reference.as_posix(),'reference_rgb565le_sha256':hashlib.sha256(expected).hexdigest(),
                    'lcd_rgb565le_sha256':hashlib.sha256(actual).hexdigest(),'firmware_sha256':metadata['firmware_sha256']})
    print(effect,':',different,'different pixels',flush=True)
report={'classification':'LCD controller GRAM compared with native frame17 reference; not optical measurement',
        'pixels':sum(r['pixels'] for r in results),'different_pixels':sum(r['different_pixels'] for r in results),'results':results}
(a.directory/'comparison.json').write_text(json.dumps(report,indent=2)+'\n')
dimensions={(int(entry['context']['width']),int(entry['context']['height'])) for entry in captures}
orientations={entry['context'].get('orientation','landscape') for entry in captures}
if len(dimensions)!=1 or len(orientations)!=1:
    raise ValueError('Capture folder must contain one orientation and viewport')
cell_width,cell_height=next(iter(dimensions))
columns=4
gallery_rows=(len(selected)+columns-1)//columns
cell_step=cell_height+20
gallery=Image.new('RGB',(columns*cell_width,42+gallery_rows*cell_step),(24,24,28)); draw=ImageDraw.Draw(gallery)
try: font=ImageFont.truetype('C:/Windows/Fonts/consola.ttf',16)
except OSError: font=ImageFont.load_default()
draw.text((12,8),'CYD LCD GRAM readbacks | frame 17 | controller pixels, not photographs',font=font,fill='white')
for i,effect in enumerate(selected):
    x=(i%columns)*cell_width; y=42+(i//columns)*cell_step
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
