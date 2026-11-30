"""Compare three oil-flow LCD GRAM captures with exact native frame-17 files."""
import argparse
import hashlib
import json
from pathlib import Path
from capture import validate_snapshot_records


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('screenshots',type=Path)
    parser.add_argument('--native',type=Path,default=Path('evidence/oil-flow-native'))
    parser.add_argument('--manifest',type=Path,default=Path('evidence/oil-flow-image/build-manifest.json'))
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    manifest=json.loads(args.manifest.read_text())
    build=next(x for x in manifest['builds'] if x['environment']=='cyd-oil-o3')
    results=[]
    for preset in range(3):
        name='oil'+str(preset+2)
        meta=json.loads((args.screenshots/(name+'.json')).read_text())
        capture=Path(meta['capture'])
        receipt=json.loads((capture/'receipt.json').read_text())
        raw=(capture/'serial-rx.bin').read_bytes()
        if (receipt['status']!='complete' or receipt['commands']!=receipt['completed']
                or sha(raw)!=receipt['serial_rx_sha256'] or sha(raw)!=meta['serial_rx_sha256']
                or receipt['firmware_sha256']!=build['sha256']
                or 'source_digest='+manifest['source_digest'] not in receipt['provenance']
                or 'sketch_md5='+build['md5'] not in receipt['provenance']):
            raise ValueError('Incomplete or changed image/source/capture '+name)
        commands=[x for x in receipt['commands'] if x.startswith('SNAP ')]
        if commands!=['SNAP '+name+' 17']:
            raise ValueError('Unexpected snapshot command '+name)
        _,pixels=validate_snapshot_records(commands[0],raw.decode('ascii').splitlines())
        reference=(args.native/('preview-p%d-frame17.rgb565le'%preset)).read_bytes()
        if len(pixels)!=153600 or len(reference)!=len(pixels):
            raise ValueError('Incomplete RGB565 frame '+name)
        if (pixels!=(args.screenshots/(name+'.rgb565le')).read_bytes()
                or sha(pixels)!=meta['rgb565le_sha256']
                or sha((args.screenshots/(name+'.png')).read_bytes())!=meta['png_sha256']):
            raise ValueError('Changed decoded artifacts '+name)
        count=sum(pixels[i:i+2]!=reference[i:i+2] for i in range(0,len(pixels),2))
        results.append(dict(scene=name,preset=preset,pixels=76800,different_pixels=count,
                            native_sha256=sha(reference),lcd_sha256=sha(pixels),serial_sha256=sha(raw)))
    different=sum(x['different_pixels'] for x in results)
    result=dict(status='PASS' if not different else 'FAIL',source_digest=manifest['source_digest'],
                firmware_sha256=build['sha256'],classification='LCD GRAM vs native; optical motion judged by owner',
                different_pixels=different,results=results)
    args.output.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,indent=2))
    if different: raise SystemExit(1)


if __name__=='__main__': main()
