"""Offline image, exact HEAD input bytes, compiler and debug-symbol archive proof."""
from pathlib import Path
import hashlib,json,subprocess,sys,zipfile
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[3]
sys.path.insert(0,str(ROOT/'tools'))
from source_tree_fingerprint import source_tree_sha256,source_tree_dirty,PREFIXES,EXACT_PATHS
def sha(data):return hashlib.sha256(data).hexdigest()
def git(*args):return subprocess.check_output(['git',*args],cwd=ROOT)
manifest=json.loads((HERE/'candidate-image-001/ota-app-only/manifest.json').read_text())
assert git('rev-parse','HEAD').decode().strip()==manifest['source_commit']
assert not source_tree_dirty(ROOT) and source_tree_sha256(ROOT)==manifest['source_tree_sha256']
names=sorted({n for n in git('ls-files','-z','--cached','--others','--exclude-standard').decode().split('\0')
              if n and (n.startswith(PREFIXES) or n in EXACT_PATHS)})
raw=subprocess.run(['git','cat-file','--batch'],cwd=ROOT,input=''.join('HEAD:'+n+'\n' for n in names).encode(),stdout=subprocess.PIPE,check=True).stdout
pos=0;records={}
for n in names:
    end=raw.index(b'\n',pos);header=raw[pos:end].split();assert len(header)==3 and header[1]==b'blob',n
    size=int(header[2]);blob=raw[end+1:end+1+size];pos=end+2+size
    assert blob==(ROOT/n).read_bytes(),n
    records[n]=dict(bytes=size,sha256=sha(blob))
assert pos==len(raw)
image=(HERE/'candidate-image-001/ota-app-only/firmware/firmware.bin').read_bytes()
assert sha(image)==manifest['files']['firmware/firmware.bin']['sha256']
build=ROOT/'.pio/build/cyd-serial-ota-pr-scenes-028-036'
debug=HERE/'debug-symbols-001';debug.mkdir(exist_ok=False)
files={}
with zipfile.ZipFile(debug/'elf-map.zip','x',compression=zipfile.ZIP_DEFLATED) as archive:
    for name in ['firmware.elf','firmware.map']:
        data=(build/name).read_bytes();files[name]=dict(bytes=len(data),sha256=sha(data));archive.writestr(name,data)
compiler=Path.home()/'.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-g++.exe'
symbols=subprocess.check_output([str(compiler.with_name('xtensa-esp32-elf-nm.exe')),'-C',str(build/'firmware.elf')],text=True,encoding='utf-8')
retained={name:[line for line in symbols.splitlines() if f'::{name}::updateBatch(' in line]
          for name in ('Atlas','Strata','Volume','Kinetic','Aether','Hydro','Nimbus','Radiance')}
assert all(retained.values()),'Missing linked batch override'
delta=git('diff','HEAD^','HEAD','--','src/population')
(HERE/'adopted-source-delta.patch').write_bytes(delta)
receipt=dict(outcome='PASS',scope='Offline source/image/debug provenance; not a physical benchmark',
    source_commit=manifest['source_commit'],source_tree_sha256=manifest['source_tree_sha256'],source_dirty=False,
    app_bytes=len(image),app_sha256=sha(image),slot_bytes=manifest['ota_slot_bytes'],
    slot_headroom_bytes=manifest['ota_slot_bytes']-len(image),
    compiler_path=str(compiler),compiler_sha256=sha(compiler.read_bytes()),
    debug_archive_sha256=sha((debug/'elf-map.zip').read_bytes()),debug_files=files,
    linked_batch_overrides=retained,source_delta_sha256=sha(delta),
    firmware_input_count=len(records),firmware_inputs=records)
(HERE/'ready-image-audit-001.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps({k:v for k,v in receipt.items() if k!='firmware_inputs'},indent=2))
