"""Package richer comparison images and exact source inputs."""
import argparse,hashlib,json,shutil,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'evidence/richer-effects-001'
def info(p):
    b=p.read_bytes()
    return dict(file=p.name,bytes=len(b),sha256=hashlib.sha256(b).hexdigest(),md5=hashlib.md5(b).hexdigest())
def main():
    global OUT
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,default=OUT)
    args=parser.parse_args();OUT=args.output
    if (OUT/'build-manifest.json').exists():
        raise SystemExit('Evidence packages are immutable; choose a fresh --output directory')
    OUT.mkdir(parents=True,exist_ok=True)
    source=[ROOT/'platformio.ini',*sorted((ROOT/'src').glob('*')),ROOT/'tools/identity.py']
    digest=hashlib.sha256();records=[]
    for p in source:
        rel=p.relative_to(ROOT).as_posix();digest.update(rel.encode()+b'\0'+p.read_bytes());records.append(dict(path=rel,**info(p)))
    tools=[p for p in (ROOT/'tools').glob('richer*') if p.is_file()]
    tools += [ROOT/'tools'/n for n in ['test_richer_campaign.py','package_richer.py','prepare_richer_main.py','flash.py','retro_param_sweep.py','compare_lcd_snapshots.py','evidence_image.py']]
    with zipfile.ZipFile(OUT/'source-inputs.zip','w',zipfile.ZIP_DEFLATED) as z:
        for p in source+tools:z.write(p,p.relative_to(ROOT).as_posix())
    images={}
    for opt in ('O2','O3'):
        dest=OUT/f'firmware-{opt.lower()}.bin';shutil.copyfile(ROOT/f'.pio/build/cyd-richer-{opt.lower()}/firmware.bin',dest);images[opt]=info(dest)
    logs=OUT/'checks';logs.mkdir(exist_ok=True)
    for sub in ('richer','richer-pfx','richer-surfaces','richer-lut','richer-motion'):
        for p in (ROOT/'.work'/sub).glob('*.log'):shutil.copyfile(p,logs/f'{sub}-{p.name}')
    for pattern in ('richer-lut-host-*.log','richer-pearl-host-*.log'):
        for p in (ROOT/'.work').glob(pattern):shutil.copyfile(p,logs/p.name)
    previews=OUT/'surfaces-host';previews.mkdir(exist_ok=True)
    for p in (ROOT/'.work/richer-surfaces/preview').glob('*.png'):shutil.copyfile(p,previews/p.name)
    manifest=dict(mission='RICHER-EFFECTS-001',status='TARGET_BUILT_PARTIAL_HOST_CHECK_PHYSICAL_PENDING',
        board=dict(port='COM28',mac='b8:bb:11:82:b2:24',chip='ESP32-D0WD-V3',cpu_mhz=240,write_hz=40000000,width=320,height=240),
        source_digest=digest.hexdigest(),source_inputs=records,source_archive=info(OUT/'source-inputs.zip'),images=images,
        lineup=dict(new_fields=[0,17],new_surfaces=[18,35],claude_hq30=[36,59],claude_hq16=[60,83],claude_hq32=[84,107],claude_hq30_derivatives=[108,109],claude_hq16_derivatives=[110,111],claude_hq32_derivatives=[112,113]),
        timing='contiguous task service intervals with DMA tail recorded separately; no optical cadence claim',
        checks=[info(p) for p in sorted(logs.glob('*.log'))])
    (OUT/'build-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(dict(source_digest=digest.hexdigest(),images=images),indent=2))
if __name__=='__main__':main()
