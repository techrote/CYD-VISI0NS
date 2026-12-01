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
    'foam','powder','ice','wet-stone','rust','plant','fungus','mite')
EFFECTS += MATERIAL_EFFECTS


def decode(path,output):
    receipt=json.loads((path/'receipt.json').read_text())
    raw=(path/'serial-rx.bin').read_bytes()
    if (receipt['status']!='complete' or receipt['commands']!=receipt['completed']
            or hashlib.sha256(raw).hexdigest()!=receipt['serial_rx_sha256']):
        raise ValueError('Snapshot capture is incomplete or changed')
    context=None; result=None; rows={}; active=False; blocks=0
    for line in raw.decode('ascii').splitlines():
        if line.startswith('BEGIN,SNAP,'):
            if active: raise ValueError('Nested snapshot')
            active=True; blocks+=1
            context=dict(cell.split('=',1) for cell in line.split(',')[2:])
        elif active and line.startswith('LCDROW,'):
            _,y,payload=line.split(',')
            y=int(y)
            if y in rows or not 0<=y<240 or not re.fullmatch('[0-9a-fA-F]{1280}',payload):
                raise ValueError('Duplicate/malformed LCD row')
            rows[y]=[int(payload[x:x+4],16) for x in range(0,1280,4)]
        elif active and line.startswith('SNAP_RESULT,'):
            cells=line.split(',')
            if result is not None or cells[1]!='PASS': raise ValueError('Invalid snapshot result')
            result=dict(cell.split('=',1) for cell in cells[2:])
        elif active and line=='END,SNAP': active=False
    if blocks!=1 or active or set(rows)!=set(range(240)) or result is None:
        raise ValueError('Missing snapshot data or boundary')
    if any(context.get(k)!=v for k,v in {'width':'320','height':'240','format':'rgb565','source':'lcd-gram'}.items()):
        raise ValueError('Unexpected snapshot context')
    if result.get('rows')!='240' or result.get('pixels')!='76800': raise ValueError('Unexpected snapshot coverage')
    pixels=[v for y in range(240) for v in rows[y]]
    data=b''.join(v.to_bytes(2,'little') for v in pixels)
    fnv=2166136261
    for value in data: fnv=((fnv^value)*16777619)&0xffffffff
    if int(result['fnv32'],16)!=fnv: raise ValueError('LCD readback checksum differs')
    rgb=bytes(c for v in pixels for c in (((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
    output.parent.mkdir(parents=True,exist_ok=True)
    Image.frombytes('RGB',(320,240),rgb).save(output)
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
    take=commands.add_parser('take')
    take.add_argument('--profile',choices=['O2','O3'],default='O3')
    take.add_argument('--firmware',type=Path)
    take.add_argument('--prefix',required=True)
    take.add_argument('--mode',choices=[2,3],type=int,default=3)
    take.add_argument('--frame',type=int,default=17)
    take.add_argument('--effects',nargs='+',choices=EFFECTS,default=list(EFFECTS))
    a=p.parse_args()
    if a.action=='decode': decode(a.capture,a.output); return
    if not re.fullmatch('[A-Za-z0-9_-]+',a.prefix) or not 0<=a.frame<=0xffffffff:
        raise ValueError('Invalid prefix/frame')
    image=a.firmware or ROOT/'.pio/build'/('cyd-materials-'+a.profile.lower())/'firmware.bin'
    output=ROOT/'evidence'/a.prefix; output.mkdir(exist_ok=False)
    metadata=[]
    for effect in a.effects:
        capture=ROOT/'evidence'/f'{a.prefix}-{effect}'
        subprocess.run([sys.executable,str(ROOT/'tools/capture.py'),'--profile',a.profile,'--firmware',str(image),
            '--output',str(capture),'--timeout','180','--commands',f'MODE {a.mode}','ROWS 8','ID','SELFTEST',
            f'SNAP {effect} {a.frame}'],cwd=ROOT,check=True)
        metadata.append(decode(capture,output/f'{effect}.png'))
        (output/'index.json').write_text(json.dumps(metadata,indent=2)+'\n')


if __name__=='__main__': main()
