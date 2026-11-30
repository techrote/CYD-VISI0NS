"""Verify the oil side mission's raw receipts against both preserved image sets."""
import hashlib
import json
from pathlib import Path
from oil_report import load_capture_evidence
from capture import OIL_COMMANDS, FLOW_COMMANDS, composite_blocks, validate_oil_records, validate_flow_records, validate_snapshot_records


def main():
    root=Path(__file__).resolve().parents[1]
    images={}
    archives=[]
    for directory in ('oil-physical-image','oil-flow-image'):
        path=root/'evidence'/directory
        manifest=json.loads((path/'build-manifest.json').read_text())
        for build in manifest['builds']:
            image=path/(build['environment']+'.bin')
            if not image.exists(): continue
            raw=image.read_bytes()
            if hashlib.sha256(raw).hexdigest()!=build['sha256'] or hashlib.md5(raw).hexdigest()!=build['md5']:
                raise ValueError('Archived image changed: '+str(image))
            images[build['sha256']]=image
        archives.append({'directory':directory,'source_commit':manifest['source_commit'],'source_digest':manifest['source_digest']})
    captures=[]
    for receipt_path in sorted((root/'evidence').glob('oil-*/receipt.json')):
        receipt=json.loads(receipt_path.read_text())
        image=images.get(receipt.get('firmware_sha256'))
        if image is None: raise ValueError('Unknown oil image '+str(receipt_path))
        receipt,lines=load_capture_evidence(receipt_path.parent,image)
        # Check repeated command instances separately without repairing a transcript.
        blocks=composite_blocks(lines,OIL_COMMANDS|FLOW_COMMANDS|{'SNAP'},set(),set())
        for name,block in blocks:
            command=next(c for c in receipt['commands'] if c.split()[0].upper()==name)
            if name in OIL_COMMANDS: validate_oil_records(command,block)
            elif name in FLOW_COMMANDS: validate_flow_records(command,block)
            elif name=='SNAP': validate_snapshot_records(command,block)
        holds=receipt.get('demo_holds',[])
        if any(h.get('status')!='complete' or h.get('elapsed_seconds',0)<h['requested_seconds'] for h in holds):
            raise ValueError('Unqualified live demo hold '+str(receipt_path))
        captures.append({'directory':receipt_path.parent.name,'firmware_sha256':receipt['firmware_sha256'],
                         'serial_rx_sha256':receipt['serial_rx_sha256'],'demo_holds':holds,'end_state':receipt.get('end_state','idle')})
    if not captures: raise ValueError('No oil captures')
    result={'status':'PASS','image_count':len(images),'archives':archives,'complete_capture_count':len(captures),'captures':captures}
    (root/'evidence/oil-campaign-audit.json').write_text(json.dumps(result,indent=2)+'\n')
    print('PASS:',len(captures),'oil captures bound to',len(images),'archived images')


if __name__=='__main__': main()
