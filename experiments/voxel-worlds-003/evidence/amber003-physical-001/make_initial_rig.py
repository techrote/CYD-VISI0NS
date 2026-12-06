"""Create the initial isolated Amber rig from the frozen batching tool checkpoint.

Run once only. Outputs use exclusive creation; later edits are separate source
changes. This imports no UART library and opens no port.
"""
from pathlib import Path
import hashlib
import json

HERE = Path(__file__).resolve().parent
BASE = HERE.parent / 'voxel-update-batch-physical-001'

def replace(text, before, after):
    assert text.count(before) == 1, before
    return text.replace(before, after)

def write(name, text):
    with (HERE / name).open('x', encoding='utf-8', newline='\n') as output:
        output.write(text)

def main():
    names = ('batch_rig.py', 'capture.py', 'analyze.py', 'generate_oracles.py')
    inputs = {name: hashlib.sha256((BASE / name).read_bytes()).hexdigest() for name in names}
    rig = (BASE / 'batch_rig.py').read_text()
    rig = replace(rig, 'SCENES=(\'stormglass-v2l\',\'stormglass-v2m\',\'stormglass-v2n-interleaved\')\nPALETTES=(2,1,2)',
        "REFERENCE='stormglass-v2m'\nVARIANTS=('amber003-cache','amber003-math','amber003-worker')\nSCENES=(REFERENCE,*VARIANTS)\nPALETTES=(1,1,1,1)\nBENCH_STEPS=(1,4)")
    rig = replace(rig, "KEYS=('scene'", "KEYS=('trial_variant','arm','scene'")
    begin, end = rig.index('def plan(profile):'), rig.index('\ndef identity(', rig.index('def plan(profile):'))
    rig = rig[:begin] + '''def plan(profile):
    demand(profile in ('fixed','trace'),'unknown profile');cases=[]
    for variant in VARIANTS:
        for n in (BENCH_STEPS if profile=='fixed' else (0,30)):
            repeats={'reference':0,'candidate':0}
            for slot,arm in enumerate(('reference','candidate','candidate','reference')):
                scene=REFERENCE if arm=='reference' else variant
                cases.append(dict(trial_variant=variant,arm=arm,scene=scene,preset=0,palette=1,
                    transport='window',parallel=1,compute=1,pipeline=16,param_x=.5,param_y=.5,
                    horizon_row=-1,prepare_before_wait=True,batch_updates=True,
                    bench_steps=n if profile=='fixed' else 1,cap_fps=0 if profile=='fixed' else n,
                    repeat=repeats[arm],abba_slot=slot,ordinal=len(cases)))
                repeats[arm]+=1
    return cases
''' + rig[end:]
    rig = replace(rig, "    identity(bundle,package,case['batch_updates'],case['bench_steps'],expected)",
        "    identity(bundle,package,case['batch_updates'],case['bench_steps'],expected)\n"
        "    demand(bundle['resource_status'].get('compute_supported') is (case['scene']=='amber003-worker'),\n"
        "           'untruthful Amber parallel-update capability metadata')")
    write('amber_rig.py', rig)

    capture = (BASE / 'capture.py').read_text().replace('import batch_rig as rig', 'import amber_rig as rig')
    capture = capture.replace('scene stormglass-v2n-interleaved', 'scene amber003-worker')
    capture = capture.replace("scene='stormglass-v2n-interleaved'", "scene='amber003-worker'")
    capture = replace(capture, "('palette 2',{'palette':2})", "('palette 1',{'palette':1})")
    capture = capture.replace('len(index)==12', 'len(index)==8').replace('12-key native manifest', '8-key native manifest')
    capture = replace(capture, 'for n in (1,2,3,4):', 'for n in rig.BENCH_STEPS:')
    capture = replace(capture, "f\"{args.profile} batch={int(case['batch_updates'])} N={case['bench_steps']} \"",
        "f\"{args.profile} {case['trial_variant']} {case['arm']} N={case['bench_steps']} \"")
    write('capture.py', capture)

    analyze = (BASE / 'analyze.py').read_text().replace('import batch_rig as rig', 'import amber_rig as rig')
    analyze = replace(analyze, "for row in rows:pairs[tuple(row[k] for k in rig.KEYS[:-1] if k!='batch_updates')][row['batch_updates']]=row",
        "for row in rows:pairs[(row['trial_variant'],row['bench_steps'],row['cap_fps'])][row['arm']]=row")
    analyze = replace(analyze, 'a,b=modes[False],modes[True]', "a,b=modes['reference'],modes['candidate']")
    analyze = replace(analyze, "comparisons.append(dict(scene=a['scene'],bench_steps=a['bench_steps'],cap_fps=a['cap_fps'],",
        "comparisons.append(dict(trial_variant=a['trial_variant'],reference_scene=a['scene'],candidate_scene=b['scene'],bench_steps=a['bench_steps'],cap_fps=a['cap_fps'],")
    analyze = replace(analyze, "request_id=b['request_id'],scene=b['scene'],cap_fps=b['cap_fps'],batch_updates=b['batch_updates'],",
        "request_id=b['request_id'],trial_variant=c['case']['trial_variant'],arm=c['case']['arm'],scene=b['scene'],cap_fps=b['cap_fps'],batch_updates=b['batch_updates'],")
    write('analyze.py', analyze)

    native = (BASE / 'generate_oracles.py').read_text().replace('import batch_rig as rig', 'import amber_rig as rig')
    native = replace(native, 'for n in (1,2,3,4)]', 'for n in rig.BENCH_STEPS]')
    native = replace(native, "    rig.demand(rig.native_helpers.load_fingerprint()==(tree,dirty),'firmware inputs changed during native generation')",
        "    if not args.trace_capture:\n"
        "        for steps in (126*n for n in rig.BENCH_STEPS):\n"
        "            same=[r for r in records if r['steps']==steps]\n"
        "            rig.demand(len(same)==4 and len({(r['seed'],r['frame_hash'],r['state_hash']) for r in same})==1,\n"
        "                       'Amber aliases differ from the current exact reference')\n"
        "    rig.demand(rig.native_helpers.load_fingerprint()==(tree,dirty),'firmware inputs changed during native generation')")
    write('generate_oracles.py', native)
    write('source-lineage.json', json.dumps({'scope':'Initial tool derivation, no UART or physical measurement',
        'base':'experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001',
        'base_commit':'bb529746c993360b18d0c8721614df86a8acaa01','base_tool_sha256':inputs,
        'changes':['Same-image reference/candidate scene ABBA with batching held on',
                   'Four Amber aliases, fixed N1/4; truthful worker capability admission',
                   'Reference/candidate grouping and exact fixed-native cross-alias equality',
                   'Cleanup selects Amber worker, palette1; all prior source/raw/VALID/timing guards retained']},indent=2)+'\n')

if __name__ == '__main__':
    main()
