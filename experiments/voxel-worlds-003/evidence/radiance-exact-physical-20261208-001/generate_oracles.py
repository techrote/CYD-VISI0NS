"""Fresh native-only 126-step oracles for the exact Radiance candidate.

No serial dependency or hardware access. The clean source, executable hash and
actual compiled metadata are independently pinned; these are host renders.
"""
from datetime import datetime, timezone
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
from PIL import Image

HERE=Path(__file__).resolve().parent
SOURCE=Path('C:/cyd-diviner/_radiance-exact-hotpath-20261208-001')
COMMIT='0b630a1f5b3614f489b61b36ed2f841cf809f811'
TREE='9b46c1921c5095f39b24d4eac64d9616be8eb378627faf84434e07327aafc185'
EXE=SOURCE/'out/radiance-exact-hotpath-001/native-final-fingerprint/Release/visions.exe'
EXE_SHA='bea0bc79c52bad1f9b550e4b49cd4bbf321677c73a90cb6c4911692919142d2b'
CASES=[dict(scene=scene,preset=p,palette=2,seed=seed,steps=126,arena_bytes=99584)
       for scene,seed in [('radiance-polar',0x52414450),('radiance-nebula',0x5241444e),
                         ('radiance-expeditions',0x52414445)] for p in range(3)]


def require(condition,message):
    if not condition:
        raise ValueError(message)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def identity():
    p=SOURCE/'tools/source_tree_fingerprint.py'
    spec=importlib.util.spec_from_file_location('radexact_fingerprint',p)
    module=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    head=subprocess.check_output(['git','-C',str(SOURCE),'rev-parse','HEAD'],text=True).strip()
    return head,module.source_tree_sha256(SOURCE),module.source_tree_dirty(SOURCE),sha(EXE)


def rgb565(image):
    red={n*255//31:n for n in range(32)}
    green={n*255//63:n for n in range(64)}
    return b''.join(struct.pack('<H',(red[r]<<11)|(green[g]<<5)|red[b])
                    for r,g,b in image.convert('RGB').getdata())


def fnv(data):
    value=14695981039346656037
    for b in data:
        value=((value^b)*1099511628211)&0xffffffffffffffff
    return f'{value:016x}'


def main():
    require(identity()==(COMMIT,TREE,False,EXE_SHA),'Frozen native source/executable identity differs')
    output=HERE/'native-oracles-001'
    output.mkdir(exist_ok=False)
    rows=[]
    command_rows=[]
    receipt=dict(schema=1,outcome='RUNNING',scope='NATIVE HOST RGB565/STATE ORACLES; not LCD/optical/FPS',
                 started_utc=datetime.now(timezone.utc).isoformat(),source_commit=COMMIT,
                 source_tree_sha256=TREE,source_dirty=False,native_executable=str(EXE),native_executable_sha256=EXE_SHA,
                 native_features='PR-scenes ON, HOTPATH ON, RECONSTRUCT_MAP ON; other optional catalog lanes OFF',
                 actual_feature_catalog_is_target_identical=False,
                 note='The selected Radiance kernels/geometry match combined target flags; unrelated optional scene registrations differ.',
                 warmup_frames=30,samples=96,endpoint_app_steps=126,records=rows)
    try:
        for case in CASES:
            stem=f"{case['scene']}-p{case['preset']}-pal2-s{case['seed']}-f126"
            modes=[]
            for compute in (0,1):
                ppm=output/f'{stem}-c{compute}.ppm'
                cmd=[str(EXE),'render','--scene',case['scene'],'--preset',str(case['preset']),
                     '--palette','2','--seed',str(case['seed']),'--frames','126','--x','0.5','--y','0.5',
                     '--compute',str(compute),'--out',str(ppm)]
                raw=subprocess.check_output(cmd,cwd=SOURCE)
                metadata=json.loads(raw)
                command_rows.append(dict(command=cmd,stdout=metadata))
                require(metadata.get('schema')==1 and metadata.get('evidence')=='native-host','Native evidence schema differs')
                for key,value in {**case,'model':'default','compute':bool(compute),'source':COMMIT[:12],
                                  'source_dirty':False,'build_identity':f'VISIONS_BUILD:{COMMIT[:12]}:clean:{TREE}'}.items():
                    require(type(metadata.get(key)) is type(value) and metadata[key]==value,f'Native metadata differs: {key}')
                with Image.open(ppm) as image:
                    pixels=rgb565(image)
                    require(image.size==(320,240) and len(pixels)==153600,'Wrong native frame size')
                    require(fnv(pixels)==metadata['frame_hash'],'PPM pixels differ from native software hash')
                    if compute:
                        image.save(output/f'{stem}.png')
                        (output/f'{stem}.rgb565le').write_bytes(pixels)
                modes.append(metadata)
            require(all(modes[0][k]==modes[1][k] for k in ('frame_hash','state_hash','steps','seed')),
                    'Native compute0/1 endpoints differ')
            rows.append({**case,'compute_modes':[0,1],'frame_hash':modes[1]['frame_hash'],'state_hash':modes[1]['state_hash'],
                         'png':stem+'.png','rgb565le':stem+'.rgb565le',
                         'png_sha256':sha(output/f'{stem}.png'),'rgb565le_sha256':sha(output/f'{stem}.rgb565le')})
        require(identity()==(COMMIT,TREE,False,EXE_SHA),'Native inputs changed during oracle generation')
        receipt['outcome']='PASS'
    except BaseException as error:
        receipt.update(outcome='FAIL_PRESERVED',failure=f'{type(error).__name__}: {error}')
        raise
    finally:
        receipt['finished_utc']=datetime.now(timezone.utc).isoformat()
        (output/'native-commands.jsonl').write_text(''.join(json.dumps(x)+'\n' for x in command_rows),encoding='utf-8')
        (output/'manifest.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8')
    print(f'PASS: {len(rows)} exact native endpoints, compute0/1; no hardware opened')


if __name__=='__main__':
    main()
