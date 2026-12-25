"""One-shot follow-up derivation; exclusive outputs, no imports/UART."""
from pathlib import Path
import hashlib
import json

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
BASE=HERE.parent/'amber003-physical-001'


def replace(text,before,after):
    assert text.count(before)==1,before
    return text.replace(before,after)


def write(name,text):
    with (HERE/name).open('x',encoding='utf-8',newline='\n') as stream:stream.write(text)


def main():
    inputs=[BASE/name for name in ('amber_rig.py','capture.py','analyze.py','generate_oracles.py')]
    inputs.extend(ROOT/name for name in (
        'experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/campaign.py',
        'experiments/voxel-worlds-003/evidence/stormglass-lmn-physical-001/host-oracles-001/generate.py',
        'experiments/voxel-worlds-003/evidence/voxel-scene-29fps-001/capture_scene_matrix.py'))
    lineage=dict(scope='New same-image follow-up; prior guards/files unchanged',
                 base_inputs_sha256={p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in inputs})
    write('source-lineage.json',json.dumps(lineage,indent=2)+'\n')
    text=(BASE/'capture.py').read_text().replace('import amber_rig as rig','import followup_rig as rig')
    text=text.replace("choices=('fixed','trace')","choices=('fixed',)")
    before="""            query('cap '+str(case['cap_fps']),{'cap_fps':case['cap_fps']})
            query('batch '+str(int(case['batch_updates'])))
            query('benchsteps '+str(case['bench_steps']))
            query('scene '+case['scene'],dict(scene=case['scene'],preset=0,model='default',x=.5,y=.5))
            bundle=query('palette '+str(case['palette']),{'palette':case['palette']})"""
    after="""            query('cap '+str(case['cap_fps']),{'cap_fps':case['cap_fps']})
            query('batch '+str(int(case['batch_updates'])))
            query('benchsteps '+str(case['bench_steps']))
            query('scene '+case['scene'],dict(scene=case['scene'],preset=0,model='default',x=.5,y=.5))
            query('preset '+str(case['preset']),dict(preset=case['preset'],x=.5,y=.5))
            query('compute '+str(case['compute']),{'compute':bool(case['compute'])})
            bundle=query('palette '+str(case['palette']),{'palette':case['palette']})"""
    text=replace(text,before,after).replace("case['trial_variant']","case['study']")
    text=replace(text,"            ('palette 1',{'palette':1})):","            ('preset 0',{'preset':0,'x':.5,'y':.5}),('compute 1',{'compute':True}),\n            ('palette 1',{'palette':1})):")
    start=text.index("    if args.profile=='fixed' and index is not None:")
    end=text.index("    if args.profile=='trace' and args.oracle_manifest:",start)
    text=text[:start]+"    if index is not None:rig.validate_native_coverage(native,index)\n"+text[end:]
    write('capture.py',text)
    text=(BASE/'analyze.py').read_text().replace('import amber_rig as rig','import followup_rig as rig')
    text=replace(text,"'benchsteps':'bench_steps','palette':'palette'","'benchsteps':'bench_steps','palette':'palette','preset':'preset'")
    text=replace(text,"    if name=='scene':return dict(scene=parts[1],preset=0,model='default',x=.5,y=.5)",
        "    if name=='preset':return dict(preset=int(parts[1]),x=.5,y=.5)\n    if name=='scene':return dict(scene=parts[1],preset=0,model='default',x=.5,y=.5)")
    # Preset must take its reset-aware branch before the generic integer map.
    text=replace(text,"'benchsteps':'bench_steps','palette':'palette','preset':'preset'","'benchsteps':'bench_steps','palette':'palette'")
    text=text.replace("trial_variant","study")
    text=replace(text,"outputs[(c['case']['scene'],steps)]", "outputs[(c['case']['scene'],c['case']['preset'],c['case']['palette'],c['begin']['seed'],steps)]")
    text=replace(text,"pairs[(row['study'],row['bench_steps'],row['cap_fps'])]", "pairs[(row['study'],row['preset'],row['bench_steps'],row['cap_fps'])]")
    text=replace(text,"comparisons.append(dict(study=a['study'],reference_scene=a['scene'],candidate_scene=b['scene'],bench_steps=a['bench_steps'],cap_fps=a['cap_fps'],",
        "comparisons.append(dict(study=a['study'],preset=a['preset'],reference_scene=a['scene'],candidate_scene=b['scene'],reference_compute=a['compute'],candidate_compute=b['compute'],bench_steps=a['bench_steps'],cap_fps=a['cap_fps'],")
    text=replace(text,"        steps=rig.cohort(c,package,profile)",
        "        position=next(i for i,t in enumerate(transactions) if t['request_id']==c['begin']['request_id'])\n"
        "        commands=rig.configuration_commands(expected_case)\n"
        "        rig.demand(position>=len(commands) and [t['command'] for t in transactions[position-len(commands):position]]==commands,'missing/reordered explicit study configuration')\n"
        "        rig.demand(c['configured_status']['status']['request_id']==transactions[position-1]['request_id'],'configured snapshot is not latest pre-bench status')\n"
        "        steps=rig.cohort(c,package,profile)")
    text=text.replace("scope='UART/software supplied-step and complete presentation intervals; no LCD GRAM/optical cadence. Trace modes may perform different work; compare supplied steps, clamp/drop counters and tails, not interval alone.'",
                      "scope='Fixed same-image studies; equal supplied contexts and native endpoints. Separate studies/presets/N/compute arms; no optical cadence or endurance claim.'")
    write('analyze.py',text)
    print('Created isolated follow-up capture/analyzer plus exact original-input lineage; no UART')


if __name__=='__main__':main()
