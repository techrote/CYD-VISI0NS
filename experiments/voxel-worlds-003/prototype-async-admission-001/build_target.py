"""Compile the admission overlay in its own shadow project. No upload/serial operation."""
import argparse,hashlib,json,shutil,subprocess,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
ENV='cyd-serial-ota-async-admission'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--output',type=Path,required=True);parser.add_argument('--shadow',type=Path,default=HERE/'shadow');args=parser.parse_args()
    out=args.output.resolve();out.mkdir(parents=True,exist_ok=False);shadow=args.shadow.resolve()
    if shadow.exists():raise RuntimeError('shadow exists; retain it and choose a fresh shadow name in script before another full compile')
    inputs=json.loads((HERE/'base-inputs.json').read_text());overlay=json.loads((HERE/'overlay-inputs.json').read_text())
    base_receipt=sha(HERE/'base-inputs.json');overlay_receipt=sha(HERE/'overlay-inputs.json');patch_receipt=sha(HERE/'async-admission.patch')
    for prefix,files in [('base',inputs['files']),('overlay',overlay['overlay_sha256'])]:
        for name,value in files.items():
            p=HERE/prefix/name
            if sha(p)!=value:raise RuntimeError('input drift '+str(p))
    shutil.copytree(HERE/'base',shadow);shutil.copytree(HERE/'overlay',shadow,dirs_exist_ok=True)
    records=[];outcome='FAIL'
    def run(cmd,timeout=120):
        p=subprocess.run([str(x) for x in cmd],cwd=shadow,capture_output=True,text=True,encoding='utf-8',timeout=timeout)
        records.append({'command':[str(x) for x in cmd],'exit':p.returncode,'stdout':p.stdout,'stderr':p.stderr})
        if p.returncode:raise RuntimeError(p.stdout+'\n'+p.stderr)
        return p.stdout.strip()
    try:
        # A private read-only object alternate gives the exact base commit to the
        # normal identity hook. No commit or shared worktree/source change.
        common=Path(subprocess.check_output(['git','-C',str(ROOT),'rev-parse','--path-format=absolute','--git-common-dir'],text=True).strip())
        run(['git','init']);(shadow/'.git/objects/info/alternates').write_bytes(((common/'objects').as_posix()+'\n').encode())
        run(['git','update-ref','refs/heads/admission-base',inputs['commit']]);run(['git','symbolic-ref','HEAD','refs/heads/admission-base']);run(['git','read-tree',inputs['commit']])
        run(['git','apply','--check','--reverse',HERE/'async-admission.patch'])
        deps=ROOT/'.pio/libdeps/cyd-serial-ota-amber003'
        if deps.exists():shutil.copytree(deps,shadow/'.pio/libdeps'/ENV)
        pio=shutil.which('pio');run([pio,'run','-e',ENV],timeout=360)
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('probe_tree',shadow/'tools/source_tree_fingerprint.py');mod=module_from_spec(spec);spec.loader.exec_module(mod)
        tree=mod.source_tree_sha256(shadow)
        marker=('VISIONS_BUILD:'+inputs['commit'][:12]+':dirty:'+tree).encode()
        image=(shadow/'.pio/build'/ENV/'firmware.bin').read_bytes()
        if marker not in image:raise RuntimeError('target image missing exact full source-tree marker')
        for name,value in overlay['overlay_sha256'].items():
            if sha(shadow/name)!=value:raise RuntimeError('shadow overlay drift: '+name)
        outcome='PASS';print('PASS isolated target compile; source tree',tree)
    finally:
        artifacts={p.relative_to(shadow).as_posix():sha(p) for p in (shadow/'.pio/build'/ENV).rglob('*') if p.is_file() and p.suffix in ('.elf','.bin','.map','.a')}
        (out/'commands.jsonl').write_text(''.join(json.dumps(x)+'\n' for x in records))
        (out/'results.json').write_text(json.dumps({'outcome':outcome,'scope':'isolated target compile only; no physical allocation/admission/display/FPS result','base_commit':inputs['commit'],'source_dirty':True,'source_tree_sha256':locals().get('tree'),'base_inputs_sha256':base_receipt,'overlay_inputs_sha256':overlay_receipt,'patch_sha256':patch_receipt,'overlay_sha256':overlay['overlay_sha256'],'shadow':str(shadow),'artifacts':artifacts},indent=2)+'\n')
if __name__=='__main__':main()
