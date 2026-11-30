"""Verify accepted captures against stored images and exact physical outputs."""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile
from capture import (COMPOSITE_COMMANDS, MASK_COMMANDS, composite_blocks, mask_blocks,
                     validate_composite_records, validate_mask_records, validate_snapshot_records)

if not __debug__:
    raise RuntimeError('Run ordinary Python: this audit requires assertions')

ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser()
p.add_argument('--output',type=Path,required=True)
a=p.parse_args()
images={}
def add_image(data,manifest,origin):
    digest=hashlib.sha256(data).hexdigest()
    build=next((b for b in manifest['builds'] if b.get('firmware_sha256',b.get('sha256','')).lower()==digest),None)
    if not build: raise ValueError('Image differs from manifest: '+str(origin))
    images[digest]={'source_digest':manifest.get('source_digest'),'origin':str(origin)}
for directory in ['baseline-image','iteration1-image','iteration2-image','prefetch-image','composite-image','core-masks-image']:
    root=ROOT/'evidence'/directory
    manifest=json.loads((root/'build-manifest.json').read_text())
    for image in root.glob('*.bin'): add_image(image.read_bytes(),manifest,image)
manifest=json.loads((ROOT/'evidence/build-manifest.json').read_text())
source_hash=hashlib.sha256()
for relative, expected in manifest['source_sha256'].items():
    data=(ROOT/relative).read_bytes()
    assert hashlib.sha256(data).hexdigest()==expected,relative
for relative in manifest['digest_inputs']:
    normalized=relative.replace('\\','/')
    source_hash.update(normalized.encode()+b'\0'+(ROOT/normalized).read_bytes())
assert source_hash.hexdigest()==manifest['source_digest'],'Current firmware source digest differs from physical manifest'
for image in (ROOT/'package').glob('cyd-lab-*.zip'):
    with zipfile.ZipFile(image) as z: add_image(z.read('firmware.bin'),manifest,image)
receipts=[]
for path in sorted((ROOT/'evidence').glob('*/receipt.json')):
    if path.parent.name.startswith('validation-'): continue  # Preserved preparation diagnostics.
    d=json.loads(path.read_text())
    if d.get('status')!='complete':
        receipts.append({'capture':path.parent.name,'status':d.get('status'),'error':d.get('error')});continue
    raw=(path.parent/'serial-rx.bin').read_bytes()
    assert hashlib.sha256(raw).hexdigest()==d['serial_rx_sha256'],path
    image=images[d['firmware_sha256'].lower()]
    if image['source_digest']: assert 'source_digest='+image['source_digest'] in d['provenance'],path
    composite_commands=[c for c in d['commands'] if c.split()[0].upper() in COMPOSITE_COMMANDS]
    blocks=composite_blocks(raw.decode(errors='replace').splitlines())
    assert [c.split()[0].upper() for c in composite_commands]==[name for name,_ in blocks],path
    for command,(_,records) in zip(composite_commands,blocks):
        validate_composite_records(command,records)
    mask_commands=[c for c in d['commands'] if c.split()[0].upper() in MASK_COMMANDS]
    blocks=mask_blocks(raw.decode(errors='replace').splitlines())
    assert [c.split()[0].upper() for c in mask_commands]==[name for name,_ in blocks],path
    for command,(_,records) in zip(mask_commands,blocks):
        validate_mask_records(command,records)
    snapshots=[c for c in d['commands'] if c.split()[0].upper()=='SNAP']
    blocks=composite_blocks(raw.decode(errors='replace').splitlines(),{'SNAP'},{'LCDROW'},{'SNAP_RESULT'})
    assert len(snapshots)==len(blocks),path
    for command,(_,records) in zip(snapshots,blocks): validate_snapshot_records(command,records)
    hashes={}
    frames=0
    for line in raw.decode(errors='replace').splitlines():
        parts=line.split(',')
        if parts[0] in {'KR','LCR','FR','FRC','FRW','FRI','FRB','COR','SCR','PRAW','CKR','CBR','CFR','CFC','CFW','CFI','MKR','MGR','MFR','MFC','MFU','MFW','MFI'}:
            assert len(parts)==6+int(parts[5]),(path,parts[0])
            if parts[0]=='FR': frames+=int(parts[5])
        if parts[0]=='OPT_HASH': hashes[(parts[1],parts[2],parts[3])]=parts[4]
        assert 'SELFTEST_RESULT,FAIL' not in line and 'VERIFY_RESULT,FAIL' not in line and 'COMPCHECK_RESULT,FAIL' not in line,path
        if line.startswith('COMPSTRESS_END,'): assert 'heap_ok=1' in line,path
    pairs=[('rgb565-reference','rgb565-fast'),('cellular-packed-matched','cellular-bits'),('blend-reference','blend-packed'),('feedback-reference','feedback-rolling')]
    for ref,fast in pairs:
        keys=[k for k in hashes if k[0]==ref]
        for _,size,rep in keys: assert hashes[(ref,size,rep)]==hashes[(fast,size,rep)],(path,ref,fast)
    receipts.append({'capture':path.parent.name,'status':'verified','image':image,'displayed_frame_samples':frames})
result={'status':'PASS','current_source_digest':source_hash.hexdigest(),'image_count':len(images),'captures':receipts,'verified_captures':sum(r['status']=='verified' for r in receipts)}
a.output.write_text(json.dumps(result,indent=2))
print('PASS:',result['verified_captures'],'complete captures bound to',len(images),'stored images; incomplete captures remain listed')
