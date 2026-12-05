"""Read-only target/import provenance audit; does not compile, install or open UART."""
from pathlib import Path
import hashlib
import importlib.util
import json
import os
import shlex
import subprocess

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
SOURCE=ROOT/'experiments/voxel-worlds-003/prototype-async-display-integration-001'
CORE=ROOT/'experiments/voxel-worlds-003/prototype-async-display-001'

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    receipt=json.loads((SOURCE/'evidence/target-002/results.json').read_text())
    assert receipt['outcome']=='PASS'
    shadow=Path(receipt['shadow'])
    for field,name in (('base_inputs_sha256','base-inputs.json'),('overlay_inputs_sha256','overlay-inputs.json'),('patch_sha256','async-display.patch')):
        assert sha(SOURCE/name)==receipt[field]
    base=json.loads((SOURCE/'base-inputs.json').read_text())
    overlay=json.loads((SOURCE/'overlay-inputs.json').read_text())
    imported=json.loads((SOURCE/'core-inputs.json').read_text())
    assert base['commit']==receipt['base_commit']=='3c8744f8eab50fea86a4654105c34ef2fd539aea'
    for name,value in base['files'].items():
        assert sha(SOURCE/'base'/name)==value,name
        if name not in overlay['overlay_sha256']:
            assert sha(shadow/name)==value,name
    for name,value in overlay['overlay_sha256'].items():
        assert sha(SOURCE/'overlay'/name)==value==sha(shadow/name),name
    for name,row in imported['files'].items():
        original=(CORE/name).read_bytes();copy=(SOURCE/'overlay'/row['overlay']).read_bytes()
        assert sha(CORE/name)==row['sha256'] and sha(SOURCE/'overlay'/row['overlay'])==row['overlay_sha256'],name
        if copy!=original:
            guard=b'#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT) || defined(VISIONS_ASYNC_DISPLAY_HOST_MODEL)\n'
            assert copy==guard+original+b'\n#endif\n',name
    for name,value in receipt['artifacts'].items():assert sha(shadow/name)==value,name
    stack=json.loads((SOURCE/'evidence/target-002/stack-inputs.json').read_text())
    for name,value in stack.items():assert sha(SOURCE/'evidence/target-002/stack'/name)==value,name
    spec=importlib.util.spec_from_file_location('peer_finite_target_tree',shadow/'tools/source_tree_fingerprint.py')
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    assert module.source_tree_sha256(shadow)==receipt['source_tree_sha256']
    firmware=shadow/'.pio/build/cyd-serial-ota-async-display/firmware.bin'
    assert receipt['embedded_marker'].encode() in firmware.read_bytes()
    elf=shadow/'.pio/build/cyd-serial-ota-async-display/firmware.elf';header=elf.read_bytes()[:52]
    assert header[:7]==b'\x7fELF\x01\x01\x01'
    assert int.from_bytes(header[16:18],'little')==2 and int.from_bytes(header[18:20],'little')==94
    assert int.from_bytes(header[24:28],'little')>0

    # Inventory only actual listed dependencies of main and private async TUs.
    # These are compiler .d lists, not a claim to hash every system dependency.
    target=shadow/'.pio/build/cyd-serial-ota-async-display'
    deps={};depfiles=[]
    for dep in sorted((target/'src/platform/esp32').rglob('*.d')):
        if '/async_display/' not in dep.as_posix() and dep.name!='main.cpp.d':continue
        depfiles.append(dict(path=str(dep),sha256=sha(dep)))
        lines=dep.read_text().splitlines()
        for line in lines[1:]:
            for token in shlex.split(line.strip().removesuffix('\\').strip()):
                path=Path(token)
                if not path.is_absolute():path=shadow/path
                assert path.is_file(),str(path)
                deps[str(path.resolve())]=sha(path)
    toolchain=Path.home()/'.platformio/packages/toolchain-xtensa-esp32/bin'
    commands=[]
    for name,args in (('xtensa-esp32-elf-g++.exe',['--version']),('xtensa-esp32-elf-size.exe',[str(elf)]),('xtensa-esp32-elf-nm.exe',['-C',str(elf)])):
        tool=toolchain/name
        run=subprocess.run([str(tool),*args],capture_output=True,text=True,encoding='utf-8',env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1'),timeout=60)
        assert run.returncode==0
        commands.append(dict(tool=str(tool),sha256=sha(tool),args=args,stdout=run.stdout,stderr=run.stderr))
    symbols=commands[-1]['stdout']
    required=('visions::async_display::run(', 'visions::async_display::Session::begin(',
              'visions::async_display::Session::presentAndPromote(', 'visions::async_display::Session::stop(',
              'async_display_kernel::double_index::Engine::beginSplit(')
    for symbol in required:assert symbol in symbols,symbol
    (HERE/'target-commands.jsonl').write_text(''.join(json.dumps(row)+'\n' for row in commands),encoding='utf-8',newline='\n')
    result=dict(result='PASS',scope='Independent source/import/full-link artifact audit only; no target execution or admission claim',
                target_receipt_sha256=sha(SOURCE/'evidence/target-002/results.json'),base_files=len(base['files']),
                overlay_files=len(overlay['overlay_sha256']),imported_core_files=len(imported['files']),
                target_artifacts=len(receipt['artifacts']),stack_receipts=len(stack),
                source_tree_sha256=receipt['source_tree_sha256'],embedded_marker=receipt['embedded_marker'],
                image_bytes=firmware.stat().st_size,image_sha256=sha(firmware),
                listed_dependency_count=len(deps),dependency_scope='actual main/private-TU .d lists; not every system/library compiler input',
                dependency_files=depfiles,listed_dependency_sha256=deps,required_retained_symbols=list(required))
    (HERE/'target-checks.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
    print('PASS target artifacts/imports/derived full marker/Xtensa ELF/retained methods:',len(deps),'listed dependencies;',firmware.stat().st_size,'image bytes; no target execution')

if __name__=='__main__':main()
