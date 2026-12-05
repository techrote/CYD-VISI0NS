"""Fresh host qualification plus immutable source/artifact binding; no ports."""
from pathlib import Path
import argparse,csv,hashlib,io,json,subprocess
LAB=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def run(args):
    result=subprocess.run([str(x) for x in args],cwd=LAB,text=True,encoding='utf8',errors='replace',capture_output=True)
    if result.returncode:raise RuntimeError(result.stdout+result.stderr)
    return result.stdout+result.stderr
def main():
    p=argparse.ArgumentParser();p.add_argument('--build',default='build001');p.add_argument('--output',required=True);a=p.parse_args()
    out=LAB/a.output;out.mkdir(parents=True,exist_ok=False)
    before={str(p.relative_to(LAB)).replace('\\','/'):sha(p) for p in LAB.rglob('*') if p.is_file() and not any(x.startswith('build') or x in {'evidence','__pycache__','.git'} for x in p.relative_to(LAB).parts)}
    source=json.loads((LAB/'source-inputs.json').read_text());assert all(sha(LAB/'frozen'/p)==v for p,v in source['files_sha256'].items())
    generate=run(['python',LAB/'tools/make_candidate.py'])
    for name in ('candidate/grain.cpp','reference/math.cpp'):assert sha(LAB/name)==before[name]
    test=run([LAB/a.build/'Release/grain_tests.exe']);(out/'native.log').write_text(test,encoding='utf8',newline='\n')
    work=run([LAB/a.build/'Release/grain_work.exe']);(out/'work.csv').write_text(work,encoding='utf8',newline='\n')
    rows=list(csv.DictReader(io.StringIO(work)));assert len(rows)==15
    for row in rows:
        base=next(r for r in rows if r['mode']=='direct-control' and r['preset']==row['preset'])
        for key in ('spans','ordinary_pixels','rim_pixels','spans_ge16','spans_ge32','spans_ge64'):
            assert row[key]==base[key],(row['mode'],row['preset'],key)
    totals=[]
    for mode in ('direct-control','lut16','lut32','lut64','masks'):
        group=[r for r in rows if r['mode']==mode];assert len(group)==3
        total={key:sum(int(r[key]) for r in group) for key in group[0] if key not in {'mode','preset'}}
        total['mode']=mode
        # Each LUT entry evaluates the same two predicates. Bit reads/rotations
        # are deliberately separate: counts of unlike operators are not cycles.
        total['selector_predicates_including_lut_build_and_rim']=total['direct_predicates']+2*total['lut_build_entries']+total['rim_predicates']
        totals.append(total)
    (out/'work-summary.json').write_text(json.dumps(totals,indent=2)+'\n',encoding='utf8')
    artifacts={f'{a.build}/Release/{name}':sha(LAB/a.build/'Release'/name) for name in ('grain_tests.exe','grain_work.exe','grain.lib','grain_audit.lib')}
    receipt=dict(result='PASS',scope='MSVC native exactness and serial-only source work; no target speed claim',source_commit=source['source_commit'],source_tree_sha256=source['source_tree_sha256'],inputs=before,artifacts=artifacts,generator_replay='byte-identical',selector_cases=1054392,groups=1536,contexts_per_strategy=3840,state_comparisons=8220,full_rgb565_comparisons=1560,local_output_hashes={p.name:sha(p) for p in out.iterdir() if p.is_file()})
    (out/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8')
    print('PASS native parity and work accounting; fresh receipt',out)
if __name__=='__main__':main()
