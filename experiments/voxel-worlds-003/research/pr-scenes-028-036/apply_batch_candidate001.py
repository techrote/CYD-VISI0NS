"""Adopt the two independently qualified exact-batch patches after baseline closure."""
from pathlib import Path
import hashlib,json,subprocess,sys
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[3]
sys.path.insert(0,str(ROOT/'tools'))
from source_tree_fingerprint import source_tree_sha256,source_tree_dirty,PREFIXES,EXACT_PATHS
def sha(data):return hashlib.sha256(data).hexdigest()
def git(*args):return subprocess.check_output(['git',*args],cwd=ROOT)
def inputs():
    names={n for n in git('ls-files','--cached','--others','--exclude-standard','-z').decode().split('\0')
           if n and (n.startswith(PREFIXES) or n in EXACT_PATHS)}
    return {n:sha((ROOT/n).read_bytes()) for n in sorted(names)}
def main():
    assert '--apply' in sys.argv,'Explicit --apply required'
    assert not git('diff','--cached','--name-only','-z'),'Review staged work first'
    assert not source_tree_dirty(ROOT) and source_tree_sha256(ROOT)=='718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410'
    lab=ROOT/'experiments/voxel-worlds-003/evidence/pr-scenes-028-036-physical001'
    for name in ['fixed-analysis001','trace-analysis001']:
        proof=json.loads((lab/name/'analysis.json').read_text())
        assert proof['outcome']=='TIMING_AND_NATIVE_EVIDENCE_VALID' and proof['cohorts']==72 and proof['samples']==6912
    freeze=json.loads((lab/'trace-072-001-tools/receipt.json').read_text())
    assert freeze['outcome']=='CAPTURE_AND_SOURCE_FREEZE_PASS' and freeze['child_exit_code']==0 and not freeze['changed_sources']
    patches=[(HERE/'agent-a/optional-batch-001/tip36-exact-batch.patch','0e47efd98304dd9c07efa2abc99f82719ce2a722862adbef40e03e41d68dad80'),
             (HERE/'dynamic-batch-001/dynamic-batch.patch','7c94c7718ef93963b7f021f80b6ce881db7c83ff00a397db956767ac7ad866e2')]
    before=inputs();git_options=['-c','core.autocrlf=false','-c','core.eol=lf','apply']
    for path,expected in patches:
        assert sha(path.read_bytes())==expected
        git(*git_options,'--check',str(path))
    for path,_ in patches:git(*git_options,str(path))
    after=inputs();expected_paths={f'src/population/{p}_voxel.cpp' for p in ['atlas','strata','volume','kinetic','aether','hydro','nimbus','radiance']}
    changed={n for n in set(before)|set(after) if before.get(n)!=after.get(n)}
    assert changed==expected_paths
    prefix=b'// Reviewed PR scene; opt-in roster, original renderer retained.\n#if defined(VISIONS_PR_SCENES_028_036)\n'
    suffix=b'\n#endif\n'
    for entry in json.loads((HERE/'agent-a/optional-batch-001/inputs.json').read_text()):
        data=(ROOT/entry['path']).read_bytes();assert data.startswith(prefix) and data.endswith(suffix)
        assert sha(data[len(prefix):-len(suffix)])==entry['candidate_sha256']
    for entry in json.loads((HERE/'dynamic-batch-001/SOURCE-MANIFEST.json').read_text())['candidate']['source_files']:
        assert after[entry['path']]==entry['candidate_sha256']
    git('diff','--check')
    output=HERE/'batch-integration-001.json';assert not output.exists()
    result=dict(outcome='SOURCE_ADOPTION_PASS_NOT_BUILT_OR_FLASHED',head_before=git('rev-parse','HEAD').decode().strip(),
        original_image_source='7d9446cfb691287efe4ccadb7727d6bf0a9dd15c',source_tree_before='718d1e7a1fec516cebc168ef272fd7afa08b12cbce1a44dea93b691e6a5e7410',
        source_tree_after=source_tree_sha256(ROOT),unchanged_firmware_input_count=len(set(before)-changed),
        changes={n:dict(before=before[n],after=after[n]) for n in sorted(changed)},patches={str(p.relative_to(ROOT)):h for p,h in patches},
        scope='All eight cached projections grouped; all per-context simulation preserved; no App/API/roster/pin/clock/partition/dimension change')
    output.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
    print(json.dumps({k:v for k,v in result.items() if k not in ('changes','patches')},indent=2))

if __name__=='__main__':main()
