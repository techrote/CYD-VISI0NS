"""Check frozen admission artifacts and the independently corrected offline bounds proof."""
import argparse,hashlib,json
from pathlib import Path
HERE=Path(__file__).resolve().parent
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def load(rel):return json.loads((HERE/rel).read_text())
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True);args=p.parse_args()
    counts={};changes={}
    for label,file,key,base in [('base','base-inputs.json','files',HERE/'base'),('overlay','overlay-inputs.json','overlay_sha256',HERE/'overlay'),('host','evidence/host-007/results.json','input_sha256',HERE),('resources','evidence/resources-001/results.json','compiler_dependency_sha256',None)]:
        mapping=load(file)[key]
        for name,expected in mapping.items():
            path=Path(name) if base is None else base/name;observed=sha(path)
            if expected!=observed:
                if label!='host' or name!='test_bounds.py':raise AssertionError(('unexpected input change',label,name))
                changes[name]={'recorded_sha256':expected,'current_sha256':observed,'scope':'offline bounds helper only; not compiled into native/target firmware; independently exercised by bounds004'}
        counts[label]=len(mapping)
    if set(changes)!={'test_bounds.py'}:raise AssertionError('expected exact offline-helper-only change')
    target=load('evidence/target-003/results.json')
    if target['outcome']!='PASS' or target['overlay_sha256']!=load('overlay-inputs.json')['overlay_sha256'] or target['base_inputs_sha256']!=sha(HERE/'base-inputs.json'):raise AssertionError('target binding changed')
    for name,expected in target['artifacts'].items():
        if sha(Path(target['shadow'])/name)!=expected:raise AssertionError('target artifact changed: '+name)
    counts['target_artifacts']=len(target['artifacts'])
    host=load('evidence/host-007/results.json')
    for file,key in [('admission_test.exe','executable_sha256'),('adapter_test.exe','adapter_executable_sha256')]:
        if sha(HERE/'build/Release'/file)!=host[key]:raise AssertionError('native executable changed')
    bounds=load('evidence/bounds-004.json')
    if bounds['outcome']!='PASS' or bounds['worst_case_new_event_bytes_including_LF']!={'async_probe_begin':708,'async_probe_resource':268,'async_probe_end':1125}:raise AssertionError('corrected bounds mismatch')
    inputs={'helper':HERE/'test_bounds.py','main_adapter':HERE/'main-adapter.inc','host_commands':HERE/'evidence/host-007/commands.jsonl','host_results':HERE/'evidence/host-007/results.json','engine_inventory':HERE/'engine-inputs.json'}
    for name,path in inputs.items():
        if sha(path)!=bounds['input_sha256'][name]:raise AssertionError('corrected bounds input changed: '+name)
    preserved={}
    for file in ('evidence/bounds-002.json','evidence/bounds-003.json'):
        value=sha(HERE/file)
        if value!='f7de186c3351ae5b4b4f0d07eaf34da6d2a98ba27f3124b264669977bb9525fd':raise AssertionError('historical bound receipt changed')
        preserved[file]=value
    previous=load('evidence/qualification-check-002.json')
    if previous['app_sha256']!=target['artifacts']['.pio/build/cyd-serial-ota-async-admission/firmware.bin'] or previous['patch_sha256']!=sha(HERE/'async-admission.patch'):raise AssertionError('firmware/patch changed')
    paths=['base-inputs.json','overlay-inputs.json','engine-inputs.json','evidence/host-007/results.json','evidence/target-003/results.json','evidence/resources-001/results.json','evidence/bounds-004.json','evidence/qualification-check-002.json','test_bounds.py','check_evidence.py','README.md']
    result={'outcome':'PASS','scope':'unchanged firmware/native artifacts plus independently corrected offline bounds proof; physical admission NOT-RUN','base_commit':target['base_commit'],'target_source_tree_sha256':target['source_tree_sha256'],'checked_counts':counts,'host_inputs_unchanged':counts['host']-len(changes),'host_input_changes_after_record':changes,'preserved_historical_bounds_sha256':preserved,'supersedes':'only the old 1115-byte end bound; corrected maximum1125 includes %.6f trailing zeros and signed zero','receipts_sha256':{n:sha(HERE/n) for n in paths},'app_sha256':previous['app_sha256'],'patch_sha256':previous['patch_sha256']}
    args.output.parent.mkdir(parents=True,exist_ok=True)
    with args.output.open('x') as f:json.dump(result,f,indent=2);f.write('\n')
    print(json.dumps(result,indent=2))
if __name__=='__main__':main()
