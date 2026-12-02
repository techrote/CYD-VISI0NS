"""Capture/replay LCD GRAM readbacks. These are controller pixels, not photographs."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
EFFECTS=('dual-field','masked-field','layered-four-layer','binary-argb1555',
         'rgb222-half','rgba2222-four','rgb222-invert','mask-1','mask-2','mask-4','mask-8','oil','oil2','oil3','oil4')
MATERIAL_EFFECTS=(
    'fire','smoke','steam','acid','water','mercury','lava','wires',
    'neon','led','spark','charged-metal','circuitry','rocket','pipe','chainlink',
    'foam','powder','ice','wet-stone','rust','plant','fungus','mite',
    'caustics','prismatic')
EFFECTS += MATERIAL_EFFECTS + ('deltav','cockpit')


def decode(path,output,scene=None):
    receipt=json.loads((path/'receipt.json').read_text())
    raw=(path/'serial-rx.bin').read_bytes()
    if (receipt['status']!='complete' or receipt['commands']!=receipt['completed']
            or hashlib.sha256(raw).hexdigest()!=receipt['serial_rx_sha256']):
        raise ValueError('Snapshot capture is incomplete or changed')
    snapshots=[]; active=None
    for line in raw.decode('ascii').splitlines():
        if line.startswith('BEGIN,SNAP,'):
            if active is not None: raise ValueError('Nested snapshot')
            active={'context':dict(cell.split('=',1) for cell in line.split(',')[2:]),
                    'result':None,'rows':{}}
        elif active is not None and line.startswith('LCDROW,'):
            _,y,payload=line.split(',')
            y=int(y)
            row_width=int(active['context'].get('width','320'))
            row_height=int(active['context'].get('height','240'))
            if (y in active['rows'] or not 0<=y<row_height or len(payload)!=row_width*4
                    or not re.fullmatch('[0-9a-fA-F]+',payload)):
                raise ValueError('Duplicate/malformed LCD row')
            active['rows'][y]=[int(payload[x:x+4],16) for x in range(0,len(payload),4)]
        elif active is not None and line.startswith('SNAP_RESULT,'):
            cells=line.split(',')
            if active['result'] is not None or cells[1]!='PASS': raise ValueError('Invalid snapshot result')
            active['result']=dict(cell.split('=',1) for cell in cells[2:])
        elif active is not None and line=='END,SNAP':
            snapshots.append(active); active=None
    if active is not None or not snapshots or any(item['result'] is None for item in snapshots):
        raise ValueError('Missing snapshot data or boundary')
    if scene is None:
        if len(snapshots)!=1:
            raise ValueError('Multiple snapshots found; choose --scene')
        snapshot=snapshots[0]
    else:
        selected=[item for item in snapshots if item['context'].get('scene')==scene]
        if len(selected)!=1:
            raise ValueError('Requested snapshot scene is missing or duplicated')
        snapshot=selected[0]
    context=snapshot['context']; result=snapshot['result']; rows=snapshot['rows']
    orientation=context.get('orientation','landscape')
    rotation=context.get('rotation','5')
    dimensions={'landscape':('320','240','5'),
                'portrait':('240','320','0'),
                'portrait-flipped':('240','320','2')}
    if orientation not in dimensions:
        raise ValueError('Unknown snapshot orientation')
    width,height,expected_rotation=dimensions[orientation]
    if (context.get('width')!=width or context.get('height')!=height or rotation!=expected_rotation
            or context.get('format')!='rgb565' or context.get('source')!='lcd-gram'):
        raise ValueError('Unexpected snapshot context')
    width,height=int(width),int(height)
    if set(rows)!=set(range(height)) or any(len(values)!=width for values in rows.values()):
        raise ValueError('Incomplete or wrong-width LCD rows')
    if result.get('rows')!=str(height) or result.get('pixels')!=str(width*height):
        raise ValueError('Unexpected snapshot coverage')
    pixels=[v for y in range(height) for v in rows[y]]
    data=b''.join(v.to_bytes(2,'little') for v in pixels)
    fnv=2166136261
    for value in data: fnv=((fnv^value)*16777619)&0xffffffff
    if int(result['fnv32'],16)!=fnv: raise ValueError('LCD readback checksum differs')
    rgb=bytes(c for v in pixels for c in (((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
    output.parent.mkdir(parents=True,exist_ok=True)
    Image.frombytes('RGB',(width,height),rgb).save(output)
    raw_path=output.with_suffix('.rgb565le')
    raw_path.write_bytes(data)
    metadata={'classification':'LCD controller GRAM readback; not a camera photograph',
              'context':context,'capture':path.as_posix(),'firmware_sha256':receipt['firmware_sha256'],
              'identity':receipt['identity'],'provenance':receipt['provenance'],
              'serial_rx_sha256':receipt['serial_rx_sha256'],'fnv32':f'{fnv:08x}',
              'rgb565le_sha256':hashlib.sha256(data).hexdigest(),'png_sha256':hashlib.sha256(output.read_bytes()).hexdigest()}
    output.with_suffix('.json').write_text(json.dumps(metadata,indent=2)+'\n')
    print(output,flush=True)
    return metadata


def main():
    p=argparse.ArgumentParser(description=__doc__)
    commands=p.add_subparsers(dest='action',required=True)
    replay=commands.add_parser('decode')
    replay.add_argument('capture',type=Path); replay.add_argument('output',type=Path)
    replay.add_argument('--scene',help='select one scene from a capture containing multiple SNAP blocks')
    take=commands.add_parser('take')
    take.add_argument('--profile',choices=['O2','O3'],default='O3')
    take.add_argument('--firmware',type=Path)
    take.add_argument('--prefix',required=True)
    take.add_argument('--mode',choices=[2,3],type=int,default=3)
    take.add_argument('--frame',type=int,default=17)
    take.add_argument('--orientation',choices=['landscape','portrait','portrait-flipped'],default='landscape')
    take.add_argument('--effects',nargs='+',choices=EFFECTS)
    a=p.parse_args()
    if a.action=='decode': decode(a.capture,a.output,scene=a.scene); return
    if a.effects is None:
        a.effects=['fire','smoke','steam'] if a.orientation!='landscape' else list(EFFECTS)
    if not re.fullmatch('[A-Za-z0-9_-]+',a.prefix) or not 0<=a.frame<=0xffffffff:
        raise ValueError('Invalid prefix/frame')
    if a.orientation!='landscape' and any(effect not in {'fire','smoke','steam'} for effect in a.effects):
        raise ValueError('Portrait capture is supported only for fire, smoke and steam')
    image=a.firmware or ROOT/'.pio/build'/('cyd-materials-'+a.profile.lower())/'firmware.bin'
    output=ROOT/'evidence'/a.prefix; output.mkdir(exist_ok=False)
    metadata=[]
    for effect in a.effects:
        capture=ROOT/'evidence'/f'{a.prefix}-{effect}'
        snap=f'SNAP {effect} {a.frame}'
        if a.orientation!='landscape': snap+=f' {a.orientation}'
        subprocess.run([sys.executable,str(ROOT/'tools/capture.py'),'--profile',a.profile,'--firmware',str(image),
            '--output',str(capture),'--timeout','180','--commands',f'MODE {a.mode}','ROWS 8','ID','SELFTEST',
            snap],cwd=ROOT,check=True)
        metadata.append(decode(capture,output/f'{effect}.png'))
        (output/'index.json').write_text(json.dumps(metadata,indent=2)+'\n')


if __name__=='__main__': main()
