"""Independent offline frozen-rig replay. No serial object is constructed."""
from pathlib import Path
import hashlib
import importlib.util
import json
import os
import subprocess
import sys
import tempfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
RIG=ROOT/'experiments/voxel-worlds-003/evidence/async-display-physical001'
PROTO=ROOT/'experiments/voxel-worlds-003/prototype-async-display-integration-001'

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    provenance=json.loads((RIG/'provenance-001.json').read_text())
    expected='3dee200600676c7052ec92247b2e5ea385e438e59d11c220024c82ace16a9566'
    assert provenance['inventory_sha256']==expected and len(provenance['files'])==28
    def check():
        for name,row in provenance['files'].items():
            path=ROOT/name
            assert dict(bytes=path.stat().st_size,sha256=sha(path))==row,name
    check()
    env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1',PYTHONIOENCODING='utf-8')
    commands=[[sys.executable,str(RIG/'freeze.py'),'--check'],[sys.executable,str(RIG/'test_rig.py')],
              [sys.executable,str(RIG/'capture.py'),'--help'],[sys.executable,str(RIG/'analyze.py'),'--help']]
    commands.extend([sys.executable,str(RIG/'capture.py'),'plan','--stage',stage,'--transport',transport]
                    for transport in ('window','stream') for stage in ('smoke','short','qualification'))
    records=[]
    for command in commands:
        run=subprocess.run(command,cwd=HERE,env=env,capture_output=True,text=True,encoding='utf-8',timeout=120)
        records.append(dict(command=command,exit_code=run.returncode,stdout=run.stdout,stderr=run.stderr))
        assert run.returncode==0,run.stdout+run.stderr
    (HERE/'commands.jsonl').write_text(''.join(json.dumps(r)+'\n' for r in records),encoding='utf-8',newline='\n')

    sys.path.insert(0,str(RIG))
    spec=importlib.util.spec_from_file_location('peer_finite_rig_fixture',RIG/'test_rig.py')
    fixture=importlib.util.module_from_spec(spec);spec.loader.exec_module(fixture)
    rig=fixture.rig
    measured=fixture.analyze.distribution([30000,31000,50000,90000])
    expected_distribution=dict(count=4,mean_us=50250,minimum_us=30000,p50_us=40500,
                               p95_us=84000,p99_us=88800,maximum_us=90000)
    assert all(abs(measured[k]-v)<1e-7 for k,v in expected_distribution.items())
    assert fixture.analyze.distribution([]) is None
    extra=[]
    with tempfile.TemporaryDirectory(prefix='SYNTHETIC-peer-finite-') as folder:
        root=Path(folder);p=fixture.package(root);before=fixture.board(p,True)
        # Extra rejection checks independent of the author's mutation loop.
        for name in ('wrong-mac','wrong-tree','not-valid','selected-mismatch','wrong-clock','loss','missing-end','duplicate-end','extra-status','bool-timing','nonfinite-parameter','end-contexts'):
            rows,_=fixture.response(before,p,77,8,4)
            status=next(r for r in rows if r['type']=='status')
            ota=next(r for r in rows if r['type']=='ota_status')
            sample=next(r for r in rows if r['type']=='async_display_sample')
            end=next(r for r in rows if r['type']=='async_display_end')
            if name=='wrong-mac':status['mac']='00:00:00:00:00:00'
            elif name=='wrong-tree':ota['source_tree_sha256']='9'*64
            elif name=='not-valid':ota['image_state']=1
            elif name=='selected-mismatch':ota['selected_offset']=ota['inactive_offset']
            elif name=='wrong-clock':status['lcd_hz']=80000000
            elif name=='loss':status['input_drops']+=1
            elif name=='missing-end':rows.remove(end)
            elif name=='duplicate-end':rows.insert(rows.index(end),dict(end))
            elif name=='extra-status':rows.append(dict(status))
            elif name=='bool-timing':sample['owner_cycle_us']=True
            elif name=='nonfinite-parameter':rows[0]['x']=float('nan')
            elif name=='end-contexts':end['completed_contexts']=8
            try:rig.finite(rows,p,before['status'],rig.plan('short','window')[1])
            except (ValueError,KeyError):extra.append(name)
            else:raise AssertionError('Accepted peer mutation '+name)
        # Corrupt a completed chain's transport-specific prior and early raw TX.
        stage=root/'smoke';stage.mkdir();fixture.run(stage,p)
        try:fixture.capture.prior_pass(stage/'capture',p,fixture.INSTALL,'short','stream')
        except ValueError:extra.append('cross-transport-prior')
        else:raise AssertionError('cross-transport prior accepted')
        # Record nonblocking strictness observation honestly, without inventing
        # a failed hardware packet or altering any retained capture.
        rows,_=fixture.response(before,p,78,1,1)
        next(r for r in rows if r['type']=='async_display_sample')['i']=False
        accepted_bool_index=False
        try:rig.finite(rows,p,before['status'],rig.plan('smoke','window')[0]);accepted_bool_index=True
        except ValueError:pass
    # Compare the actual root integration, allowing its declared CRLF/LF
    # normalization. No generated source or firmware is written here.
    overlay=json.loads((PROTO/'overlay-inputs.json').read_text())
    normalized=[]
    for name in overlay['overlay_sha256']:
        source=PROTO/'overlay'/name;current=ROOT/name
        assert current.is_file(),name
        assert source.read_bytes().replace(b'\r\n',b'\n')==current.read_bytes().replace(b'\r\n',b'\n'),name
        normalized.append(name)
    check()
    result=dict(result='PASS',scope='Independent offline parser/controller/analysis/CLI review; no ports or physical results',
                provenance_sha256=sha(RIG/'provenance-001.json'),inventory_sha256=expected,files_verified=28,
                offline_groups=8,offline_commands=len(records),extra_rejections=extra,
                nonuniform_distribution_check=measured,
                normalized_applied_source_files=len(normalized),
                actual_clean_candidate_plan='PENDING root candidate package; mandatory before physical capture',
                nonblocking_bool_sample_index_accepted=accepted_bool_index,
                nonblocking_note='sample i bool can compare equal to0/1; actual source emits uint32 and positive sequence/counters remain independently checked; optional strict type hardening')
    (HERE/'results.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8',newline='\n')
    print('PASS frozen28/8offlinegroups/6plans/13extra rejection checks/26 applied source files; actual clean package plan pending root; no ports')

if __name__=='__main__':main()
