"""Independent read-only admission receipt/model audit; never builds or opens UART."""
from pathlib import Path
import hashlib
import json
import re
import subprocess

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[4]
LAB=ROOT/'experiments/voxel-worlds-003/prototype-async-admission-001'


def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    host=json.loads((LAB/'evidence/host-007/results.json').read_text())
    target=json.loads((LAB/'evidence/target-003/results.json').read_text())
    resources=json.loads((LAB/'evidence/resources-001/results.json').read_text())
    assert host['outcome']==target['outcome']==resources['outcome']=='PASS'
    drift=[name for name,h in host['input_sha256'].items() if digest(LAB/name)!=h]
    critical=[name for name in drift if name.startswith(('overlay/','base/src/','base/include/')) or name.endswith(('.cpp','.h','.inc','.ini','.cmake')) or name=='CMakeLists.txt']
    assert not critical,critical
    assert all(digest(LAB/'overlay'/name)==h for name,h in target['overlay_sha256'].items())
    assert digest(LAB/'async-admission.patch')==target['patch_sha256']
    shadow=Path(target['shadow'])
    assert all(digest(shadow/name)==h for name,h in target['artifacts'].items())
    marker=f"VISIONS_BUILD:{target['base_commit'][:12]}:dirty:{target['source_tree_sha256']}".encode()
    firmware=shadow/'.pio/build/cyd-serial-ota-async-admission/firmware.bin'
    assert marker in firmware.read_bytes()
    assert all(digest(Path(name))==h for name,h in resources['compiler_dependency_sha256'].items())
    records=[]
    for name,key in (('admission_test','executable_sha256'),('adapter_test','adapter_executable_sha256')):
        exe=LAB/'build/Release'/(name+'.exe');assert digest(exe)==host[key]
        result=subprocess.run([str(exe)],cwd=ROOT,text=True,capture_output=True,timeout=90)
        assert result.returncode==0,result.stderr
        (HERE/(name+'-rerun.log')).write_text(result.stdout+result.stderr,encoding='utf-8')
        records.append(dict(executable=str(exe),sha256=digest(exe),exit=result.returncode))
    commands=[json.loads(line) for line in (LAB/'evidence/host-007/commands.jsonl').read_text().splitlines()]
    raw=next(row['stdout'] for row in commands if 'BEGIN_SYNTHETIC_ADAPTER_UART' in row['stdout'])
    body=raw.split('BEGIN_SYNTHETIC_ADAPTER_UART\n')[1].split('END_SYNTHETIC_ADAPTER_UART')[0]
    limits={};corrected={};u64={'accepted_jobs','completed_jobs','completed_contexts','promoted_jobs','front_sequence'}
    for event in map(json.loads,body.splitlines()):
        if not event['type'].startswith('async_probe_'):continue
        for key,value in list(event.items()):
            if isinstance(value,bool):event[key]=False
            elif isinstance(value,int):event[key]=2**(64 if key in u64 else 32)-1
        for field,value in (('source','f'*12),('build_identity','VISIONS_BUILD:'+'f'*12+':dirty:'+'f'*64),('scene','s'*47),('outcome','engine-stop-quarantine')):
            if field in event:event[field]=value
        if 'horizon_override_row' in event:event['horizon_override_row']=144
        line=json.dumps(event,separators=(',',':'))
        limits[event['type']]=max(limits.get(event['type'],0),len(line.encode())+1)
        # printf %.6f emits eight characters for any clamped [0,1] control.
        # JSON's shortest float spelling is not the firmware format width.
        for field in ('x','y'):
            if field in event:line,n=re.subn('"'+field+r'":-?[0-9.]+', '"'+field+'":1.000000', line);assert n==1
        corrected[event['type']]=max(corrected.get(event['type'],0),len(line.encode())+1)
    assert limits=={'async_probe_begin':708,'async_probe_resource':268,'async_probe_end':1115}
    assert corrected=={'async_probe_begin':708,'async_probe_resource':268,'async_probe_end':1123}
    receipt=dict(outcome='SOURCE_AND_REPLAY_PASS_WITH_BOUNDS_CORRECTION',physical='NOT-RUN',
        host_checkpoint='007',historical_host_checkpoint='006',target_checkpoint='003',
        noncompiled_host_tool_drift=drift,critical_host_source_drift=critical,
        target_artifact_count=len(target['artifacts']),target_overlay_count=len(target['overlay_sha256']),
        resource_dependency_count=len(resources['compiler_dependency_sha256']),target_marker=marker.decode(),
        model_reruns=records,original_json_roundtrip_bounds=limits,printf_float_width_corrected_bounds=corrected,
        scope='Existing native binaries rerun, receipt/artifact/source hashes checked; no rebuild/target execution/live admission/display/FPS/optical claim',
        reviewed_sha256={str(p.relative_to(ROOT)):digest(p) for p in (
            LAB/'overlay/src/platform/esp32/async_admission/probe.cpp',LAB/'overlay/src/platform/esp32/async_admission/driver.cpp',
            LAB/'main-adapter.inc',LAB/'evidence/host-006/results.json',LAB/'evidence/host-007/results.json',
            LAB/'evidence/target-003/results.json',LAB/'evidence/resources-001/results.json',LAB/'evidence/bounds-002.json')})
    (HERE/'receipt-001.json').write_text(json.dumps(receipt,indent=2)+'\n')
    print(json.dumps({key:value for key,value in receipt.items() if key!='reviewed_sha256'},indent=2))


if __name__=='__main__':main()
