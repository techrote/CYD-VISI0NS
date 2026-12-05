"""Fresh 24-key Amber native references across presets/endpoints; no UART."""
import argparse
import json
from pathlib import Path
import subprocess
from PIL import Image
import followup_rig as rig


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--exe',type=Path,required=True);p.add_argument('--package',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    args=p.parse_args();package=rig.load_package(args.package);exe=args.exe.resolve()
    tree,dirty=rig.native_helpers.load_fingerprint()
    rig.demand(tree==package['source_tree_sha256'] and dirty==package['source_dirty'],'current firmware inputs differ from package')
    args.output=args.output.resolve();args.output.mkdir(parents=True,exist_ok=False)
    records=[];commands=[]
    for scene in rig.SCENES:
        for preset in rig.PRESETS:
            for n in rig.BENCH_STEPS:
                steps=126*n;stem=f'{scene}-p{preset}-f{steps}';modes=[]
                for compute in (0,1):
                    ppm=args.output/(stem+f'-c{compute}.ppm')
                    command=[str(exe),'render','--scene',scene,'--preset',str(preset),'--palette','1',
                        '--seed','0','--frames',str(steps),'--x','0.5','--y','0.5','--compute',str(compute),'--out',str(ppm)]
                    meta=json.loads(subprocess.check_output(command,cwd=rig.ROOT,text=True))
                    marker=f"VISIONS_BUILD:{package['source_commit'][:12]}:{'dirty' if meta.get('source_dirty') else 'clean'}:{tree}"
                    rig.demand(meta.get('source')==package['source_commit'][:12] and meta.get('build_identity')==marker,'native source/tree marker mismatch')
                    expected=dict(scene=scene,preset=preset,palette=1,seed=rig.SEED,steps=steps,arena_bytes=101376,model='default',compute=bool(compute))
                    for field,value in expected.items():
                        rig.demand(type(meta.get(field)) is type(value) and meta[field]==value,'native metadata mismatch: '+field)
                    with Image.open(ppm) as image:
                        pixels=rig.native_helpers.rgb565(image)
                        rig.demand(image.size==(320,240) and len(pixels)==153600 and rig.native_helpers.fnv(pixels)==meta['frame_hash'],'native reconstruction/hash differs')
                        if compute:
                            image.save(args.output/(stem+'.png'))
                            (args.output/(stem+'.rgb565le')).write_bytes(pixels)
                    ppm.unlink();modes.append(meta);commands.append(dict(command=command,stdout=meta))
                rig.demand(all(modes[0][f]==modes[1][f] for f in ('seed','steps','frame_hash','state_hash')),'native compute0/1 differs')
                row={f:modes[1][f] for f in ('scene','preset','palette','seed','steps','arena_bytes','frame_hash','state_hash')}
                row.update(params=[.5,.5],horizon_row=-1,hud=False,compute_modes_match=[0,1],png=stem+'.png',rgb565le=stem+'.rgb565le')
                for field in ('png','rgb565le'):row[field+'_sha256']=rig.core.digest(args.output/row[field])
                records.append(row)
    rig.demand(rig.native_helpers.load_fingerprint()==(tree,dirty),'firmware inputs changed during generation')
    commands_path=args.output/'native-commands.jsonl'
    commands_path.write_text(''.join(json.dumps(row)+'\n' for row in commands),encoding='utf-8')
    manifest=dict(scope='NATIVE HOST SOFTWARE ORACLES; no physical FPS/GRAM/optical result',profile='fixed',
        package_source_commit=package['source_commit'],package_source_tree_sha256=tree,firmware_inputs_dirty=dirty,
        package_image_sha256=package['image_sha256'],native_executable=str(exe),native_executable_sha256=rig.core.digest(exe),
        generator_sha256=rig.core.digest(__file__),native_commands_sha256=rig.core.digest(commands_path),
        helper_sha256={str(path.resolve().relative_to(rig.ROOT)).replace('\\','/'):rig.core.digest(path) for path in
            (Path(rig.__file__),Path(rig.base.__file__),Path(rig.core.__file__),Path(rig.native_helpers.__file__),rig.ROOT/'tools/source_tree_fingerprint.py')},
        native_dirty_note='Unrelated native worktree dirt may differ; full compiled commit/tree marker must match target.',records=records)
    index={rig.oracle_key(*(row[k] for k in ('scene','preset','palette','seed','steps'))):row for row in records}
    rig.validate_native_coverage(manifest,index)
    rig.atomic_json(args.output/'manifest.json',manifest)
    rig.native_manifest(args.output/'manifest.json',package)
    print('PASS 24 exact native keys, compute0/1 and four-alias parity per preset/endpoint; no UART')


if __name__=='__main__':main()
