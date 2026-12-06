"""18 source-bound native previews/matched host cohorts; no LCD or hardware."""
from pathlib import Path
import csv,hashlib,json,os,subprocess,tempfile
from PIL import Image,ImageDraw,ImageFont

HERE=Path(__file__).resolve().parent
SOURCE=Path('C:/cyd-diviner/CYD-VISI0NS-pr-review-c')
FAMILIES={'nimbus-skies':(2,1,6),'nimbus-climes':(2,5,7),'nimbus-expeditions':(2,5,1),
          'radiance-polar':(7,3,2),'radiance-nebula':(1,5,2),'radiance-expeditions':(7,5,1)}

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    out=HERE/'native-gallery-001';out.mkdir(parents=True,exist_ok=False)
    exe=SOURCE/'build-pr-c-001/Release/visions.exe'
    baseline=json.loads((HERE/'native-baseline-001/results.json').read_text())
    assert baseline['outcome']=='PASS' and sha(exe)==baseline['artifact_sha256']['visions.exe']
    commands=[];scenes=[]
    def run(*args):
        command=[str(exe),*map(str,args)]
        r=subprocess.run(command,cwd=SOURCE,env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1'),capture_output=True,text=True,encoding='utf-8',timeout=180)
        commands.append(dict(command=command,exit_code=r.returncode,stdout=r.stdout,stderr=r.stderr))
        (out/'commands.jsonl').write_text(''.join(json.dumps(row)+'\n' for row in commands),encoding='utf-8',newline='\n')
        assert r.returncode==0,r.stdout+r.stderr
        receipt=json.loads(r.stdout)
        assert receipt['source']=='594f8a2c6170' and receipt['source_dirty'] is False
        return receipt
    catalog=run('list');metadata={s['id']:s for s in catalog['scenes']}
    for ident,palettes in FAMILIES.items():
        for preset,palette in enumerate(palettes):
            stem=f'{ident}-{preset}';meta=metadata[ident]
            common=['--scene',ident,'--preset',preset,'--palette',palette,'--seed',meta['seed'],'--x',.5,'--y',.5]
            render=[];cohorts=[]
            with tempfile.TemporaryDirectory(prefix='PR35-36-native-only-') as temporary:
                temp=Path(temporary)
                for compute in (0,1):
                    ppm=temp/f'{compute}.ppm';receipt=run('render',*common,'--compute',compute,'--frames',240,'--out',ppm)
                    assert receipt['arena_bytes']==(100864 if ident.startswith('nimbus') else 99328)
                    with Image.open(ppm) as im:
                        assert im.size==(320,240)
                        rgb=im.convert('RGB');rgb_hash=hashlib.sha256(rgb.tobytes()).hexdigest()
                        if compute:rgb.save(out/f'{stem}.png')
                    render.append(dict(receipt=receipt,rgb_sha256=rgb_hash))
                    csv_path=out/f'{stem}-compute{compute}.csv'
                    bench=run('benchmark',*common,'--compute',compute,'--samples',96,'--warmup',30,'--out',csv_path)
                    with csv_path.open(newline='') as stream:rows=list(csv.DictReader(stream))
                    assert len(rows)==96 and all(row['source']=='594f8a2c6170' and row['scene']==ident for row in rows)
                    cohorts.append(dict(receipt=bench,csv=csv_path.name,frame_hashes=[row['frame_hash'] for row in rows]))
                assert render[0]['rgb_sha256']==render[1]['rgb_sha256']
                assert all(render[0]['receipt'][k]==render[1]['receipt'][k] for k in ('frame_hash','state_hash'))
                assert cohorts[0]['frame_hashes']==cohorts[1]['frame_hashes']
                folder=temp/'sequence'
                clip=run('sequence',*common,'--compute',1,'--warmup',0,'--frames',24,'--stride',6,'--out',folder)
                files=sorted(folder.glob('*.ppm'));assert len(files)==24
                frames=[]
                for file in files:
                    with Image.open(file) as im:assert im.size==(320,240);frames.append(im.convert('RGB'))
                frames[0].save(out/f'{stem}.webp',save_all=True,append_images=frames[1:],duration=100,loop=0,lossless=True)
                scenes.append(dict(id=ident,preset=preset,name=meta['presets'][preset],palette=palette,seed=meta['seed'],
                                   png=f'{stem}.png',animation=f'{stem}.webp',render=render,cohorts=cohorts,sequence=clip))
                print('PASS',stem,'native exact compute0/1 and96 matched hashes; no hardware',flush=True)
    for family in ('nimbus','radiance'):
        selected=[s for s in scenes if s['id'].startswith(family)]
        sheet=Image.new('RGB',(960,786),(17,20,28));draw=ImageDraw.Draw(sheet)
        for index,s in enumerate(selected):
            x=index%3*320;y=index//3*262
            draw.text((x+5,y+4),s['name']+' | host frame240',fill=(230,235,242))
            with Image.open(out/s['png']) as im:sheet.paste(im,(x,y+22))
        sheet.save(out/f'{family}-contact.png')
    files={p.name:dict(bytes=p.stat().st_size,sha256=sha(p)) for p in out.iterdir() if p.is_file()}
    manifest=dict(scope='NATIVE HOST ONLY: MSVC Release previews and exploratory shared-host timings; LCD/target/FPS NOT RUN',
                  source_commit=baseline['source_commit'],native_exe_sha256=sha(exe),output=(320,240),hud=False,
                  image_steps=240,sequence='24 frames at6-step stride; source frames6..144,100ms encoded duration',
                  benchmark='96 measured steps after30 warmup; serial/parallel hash equality, not target performance',
                  scene_count=len(scenes),scenes=scenes,files=files)
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n')

if __name__=='__main__':main()
