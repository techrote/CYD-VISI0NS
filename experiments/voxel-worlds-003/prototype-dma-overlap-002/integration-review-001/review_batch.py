"""Read-only audit of the isolated batching candidate's frozen evidence."""
from pathlib import Path
import hashlib, importlib.util, json, re, subprocess, sys
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
LAB = ROOT / 'experiments/voxel-worlds-003/prototype-voxel-update-batch-001'
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def load_module(name,path):
    spec=importlib.util.spec_from_file_location(name,path)
    result=importlib.util.module_from_spec(spec);spec.loader.exec_module(result)
    return result
def main():
    receipt=json.loads((LAB/'evidence/provenance.json').read_text())
    inputs=json.loads((LAB/'evidence/candidate-inputs.json').read_text())
    counts={}
    for label in ('files_sha256','generated_candidate_sha256','shared_source_inventory_sha256'):
        for name,expected in receipt[label].items():
            assert sha(ROOT/name)==expected,(label,name)
        counts[label]=len(receipt[label])
    retained={p.relative_to(ROOT).as_posix() for p in LAB.rglob('*') if p.is_file()
        and not any(part in ('candidate','build','target-build','target-libs','__pycache__') for part in p.relative_to(LAB).parts)
        and p.name!='provenance.json'}
    assert retained==set(receipt['files_sha256']),('retained inventory incomplete',retained-set(receipt['files_sha256']))
    for item in receipt['built_artifacts']:
        path=ROOT/item['path']
        assert path.stat().st_size==item['bytes'] and sha(path)==item['sha256'],path
    for key,folder in [('base_normalized_lf_sha256',ROOT),('candidate_normalized_lf_sha256',LAB/'candidate')]:
        for name,expected in inputs[key].items():
            assert hashlib.sha256((folder/name).read_text(encoding='utf8').encode()).hexdigest()==expected,name
    inventory=''.join(p+'\t'+h+'\n' for p,h in sorted(receipt['files_sha256'].items()))
    assert hashlib.sha256(inventory.encode()).hexdigest()==receipt['tree_fingerprint_sha256']
    fingerprint=load_module('source_fingerprint',ROOT/'tools/source_tree_fingerprint.py')
    tree=fingerprint.source_tree_sha256(ROOT)
    assert tree==inputs['base_firmware_source_tree_sha256']==receipt['unchanged_firmware_source_tree_sha256']
    assert not fingerprint.source_tree_dirty(ROOT)
    subprocess.run(['git','apply','--check',str(LAB/'update-batch.patch')],cwd=ROOT,check=True)
    symbols=load_module('batch_symbols',LAB/'tools/check_target_symbols.py')
    nm=Path.home()/'.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-nm.exe'
    rows=subprocess.check_output([str(nm),'-C','--defined-only',str(symbols.ELF)],text=True).splitlines()
    hits={name:[row for row in rows if re.match(r'^[0-9a-fA-F]+\s+[TtWw]\s',row) and row.split(None,2)[2]==name] for name in symbols.NAMES}
    assert len(hits)==6 and all(hits.values()),hits
    linked=json.loads((LAB/'evidence/target-symbols-004.json').read_text())
    assert sha(symbols.ELF)==linked['elf_sha256'] and hits==linked['symbols']
    assert (linked['frame_context_bytes'],linked['four_context_array_bytes'],linked['step_batch_static_xtensa_entry_bytes'])==(28,112,160)
    output={'status':'PASS','scope':'Read-only provenance, applicability and linked-method audit; no hardware',
        'base_head':inputs['base_head'],'base_tree':tree,'inventoried_counts':counts,
        'built_artifacts_verified':len(receipt['built_artifacts']),'normalized_base_files':len(inputs['base_normalized_lf_sha256']),
        'normalized_modified_candidate_files':len(inputs['candidate_normalized_lf_sha256']),'retained_methods':hits,
        'provenance_sha256':sha(LAB/'evidence/provenance.json'),'patch_sha256':sha(LAB/'update-batch.patch'),
        'elf_sha256':sha(symbols.ELF),'tree_fingerprint':receipt['tree_fingerprint_sha256']}
    (HERE/'batch-inventory-review-002.json').write_text(json.dumps(output,indent=2)+'\n')
    print(json.dumps(output,indent=2))
if __name__=='__main__': main()
