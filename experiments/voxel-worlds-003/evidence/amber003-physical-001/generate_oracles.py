"""Fresh exact-image native references; trace uses actual final steps after capture."""
import argparse
import json
from pathlib import Path
import subprocess
from PIL import Image
import amber_rig as rig
import analyze

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--exe',type=Path,required=True);p.add_argument('--package',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True);p.add_argument('--trace-capture',type=Path)
    p.add_argument('--install-receipt',type=Path)
    args=p.parse_args();package=rig.load_package(args.package);exe=args.exe.resolve()
    tree,dirty=rig.native_helpers.load_fingerprint()
    rig.demand(tree==package['source_tree_sha256'] and dirty==package['source_dirty'],'current firmware inputs differ from target package')
    bindings={};requests=[]
    if args.trace_capture:
        if not args.install_receipt:p.error('--trace-capture requires --install-receipt')
        installation=rig.core.verify_install(args.install_receipt,package)
        data=json.loads((args.trace_capture/'results.json').read_text(encoding='utf-8'))
        rig.demand(data.get('profile')=='trace' and data.get('rig_installation')==installation,'not matching completed trace capture')
        raw=rig.raw_uart(args.trace_capture/'uart.jsonl','trace')
        for c,steps in analyze.structure(data,package,raw):
            b=c['begin'];requests.append((b['scene'],b['preset'],b['palette'],b['seed'],steps))
        bindings=dict(capture_results_sha256=rig.core.digest(args.trace_capture/'results.json'),
                      capture_uart_sha256=rig.core.digest(args.trace_capture/'uart.jsonl'))
        rig.demand(data.get('raw_uart_sha256')==bindings['capture_uart_sha256'],'trace raw bytes changed')
    else:
        requests=[(s,0,p,0,126*n) for s,p in zip(rig.SCENES,rig.PALETTES) for n in rig.BENCH_STEPS]
    args.output=args.output.resolve();args.output.mkdir(parents=True,exist_ok=False)
    records=[];commands=[]
    for scene,preset,palette,seed,steps in sorted(set(requests)):
        stem=f'{scene}-p{preset}-s{seed}-f{steps}';modes=[]
        for compute in (0,1):
            ppm=args.output/(stem+f'-c{compute}.ppm')
            command=[str(exe),'render','--scene',scene,'--preset',str(preset),'--palette',str(palette),
                '--seed',str(seed),'--frames',str(steps),'--x','0.5','--y','0.5','--compute',str(compute),'--out',str(ppm)]
            stdout=subprocess.check_output(command,cwd=rig.ROOT,text=True);meta=json.loads(stdout)
            marker=f"VISIONS_BUILD:{package['source_commit'][:12]}:{'dirty' if meta.get('source_dirty') else 'clean'}:{tree}"
            rig.demand(meta.get('source')==package['source_commit'][:12] and meta.get('build_identity')==marker,'native evaluator source/tree marker mismatch')
            for field,value in dict(scene=scene,preset=preset,palette=palette,steps=steps,arena_bytes=101376,model='default',compute=bool(compute)).items():
                rig.demand(meta.get(field)==value,'native evaluator metadata mismatch: '+field)
            if seed:rig.demand(meta.get('seed')==seed,'native seed differs')
            with Image.open(ppm) as image:
                pixels=rig.native_helpers.rgb565(image)
                rig.demand(image.size==(320,240) and len(pixels)==153600 and rig.native_helpers.fnv(pixels)==meta['frame_hash'],'native RGB565 reconstruction/hash mismatch')
                if compute:
                    image.save(args.output/(stem+'.png'))
                    (args.output/(stem+'.rgb565le')).write_bytes(pixels)
            ppm.unlink();modes.append(meta);commands.append(dict(command=command,stdout=meta))
        rig.demand(all(modes[0][f]==modes[1][f] for f in ('seed','steps','frame_hash','state_hash')),'native compute0/1 output differs')
        row={f:modes[1][f] for f in ('scene','preset','palette','seed','steps','arena_bytes','frame_hash','state_hash')}
        row.update(params=[.5,.5],horizon_row=-1,hud=False,compute_modes_match=[0,1],png=stem+'.png',rgb565le=stem+'.rgb565le')
        for field in ('png','rgb565le'):row[field+'_sha256']=rig.core.digest(args.output/row[field])
        records.append(row)
    if not args.trace_capture:
        for steps in (126*n for n in rig.BENCH_STEPS):
            same=[r for r in records if r['steps']==steps]
            rig.demand(len(same)==4 and len({(r['seed'],r['frame_hash'],r['state_hash']) for r in same})==1,
                       'Amber aliases differ from the current exact reference')
    rig.demand(rig.native_helpers.load_fingerprint()==(tree,dirty),'firmware inputs changed during native generation')
    if args.trace_capture:
        rig.demand(rig.core.digest(args.trace_capture/'results.json')==bindings['capture_results_sha256'] and rig.core.digest(args.trace_capture/'uart.jsonl')==bindings['capture_uart_sha256'],'closed capture changed during native generation')
    (args.output/'native-commands.jsonl').write_text(''.join(json.dumps(c)+'\n' for c in commands),encoding='utf-8')
    manifest=dict(scope='NATIVE HOST SOFTWARE ORACLES; no physical FPS/LCD/optical result',
        profile='trace' if args.trace_capture else 'fixed',package_source_commit=package['source_commit'],
        package_source_tree_sha256=tree,firmware_inputs_dirty=dirty,package_image_sha256=package['image_sha256'],
        native_executable=str(exe),native_executable_sha256=rig.core.digest(exe),generator_sha256=rig.core.digest(__file__),
        native_commands_sha256=rig.core.digest(args.output/'native-commands.jsonl'),
        helper_sha256={str(path.resolve().relative_to(rig.ROOT)).replace('\\','/'):rig.core.digest(path)
            for path in (Path(rig.__file__),Path(rig.core.__file__),Path(rig.native_helpers.__file__),rig.ROOT/'tools/source_tree_fingerprint.py')},
        native_dirty_note='Native CMake may mark unrelated worktree files dirty; full commit/tree marker must match target.',
        records=records,**bindings)
    rig.atomic_json(args.output/'manifest.json',manifest)
    rig.native_manifest(args.output/'manifest.json',package)
    print(f'PASS: {len(records)} exact final-step native references, compute0/1 parity; no hardware accessed')

if __name__=='__main__':main()
