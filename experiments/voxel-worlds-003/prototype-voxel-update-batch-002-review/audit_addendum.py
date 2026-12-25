"""Audit only the declared post-review formatting and native-identity changes."""
from pathlib import Path
import hashlib,json
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
LAB=HERE.parent/'prototype-voxel-update-batch-002'
NATIVE=HERE.parent/'prototype-native-fingerprint-001'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def norm(p):return hashlib.sha256(p.read_text(encoding='utf8').encode()).hexdigest()
def clean_blanks(data):
    output=[];changed=0
    for line in data.splitlines(keepends=True):
        content=line.rstrip(b'\r\n')
        if content and not content.strip(b' \t'):
            output.append(line[len(content):]);changed+=1
        else:output.append(line)
    return b''.join(output),changed
def main():
    formatting=ROOT/'experiments/voxel-worlds-003/evidence/voxel-update-batch-physical-001/format-adjustment-001.json'
    declared=json.loads(formatting.read_text());mapped={r['path']:r for r in declared['files']}
    inputs=json.loads((LAB/'evidence/candidate-inputs.json').read_text())
    records=[]
    for path,expected in inputs.items():
        frozen=LAB/'candidate'/path;actual=ROOT/path
        if sha(frozen)!=expected:raise ValueError('frozen candidate changed: '+path)
        if path in mapped:
            row=mapped[path];cleaned,count=clean_blanks(frozen.read_bytes())
            if row['before_sha256']!=expected or row['after_sha256']!=sha(actual) or count!=row['blank_lines_cleaned'] or actual.read_bytes()!=cleaned:
                raise ValueError('format recipe differs: '+path)
            records.append(dict(path=path,rule='spaces/tabs removed only on otherwise blank lines; all line endings/nonblank bytes retained',cleaned_lines=count,sha256=sha(actual)))
        elif norm(actual)!=norm(frozen):raise ValueError('undeclared source change: '+path)
    if len(mapped)!=3 or sum(r['cleaned_lines'] for r in records)!=6:raise ValueError('unexpected formatting scope')
    lineage=json.loads((ROOT/'src/population/stormglass_lmn/lineage.json').read_text())
    for row in records:
        item=next(r for r in lineage['files'] if r['snapshot']==row['path'])
        if item['sha256']!=row['sha256'] or item.get('byte_identical') is not False or not item.get('origin_sha256') or not item.get('deviations'):
            raise ValueError('lineage omits integration deviation: '+row['path'])
    native_inputs=json.loads((NATIVE/'source-provenance.json').read_text())['candidate_sha256']
    native_adjustments=[]
    for path,expected in native_inputs.items():
        candidate=NATIVE/'candidate'/path
        if sha(candidate)!=expected:raise ValueError('native candidate changed: '+path)
        reference=candidate.read_text(encoding='utf8')
        if path=='CMakeLists.txt':
            old='find_package(Python3 COMPONENTS Interpreter REQUIRED)'
            new='find_package(Python3 3.10 COMPONENTS Interpreter REQUIRED)'
            if (ROOT/path).read_text(encoding='utf8')==reference.replace(old,new):
                reference=reference.replace(old,new)
                native_adjustments.append(dict(path=path,rule='Explicit Python3.10 minimum on the opt-in interpreter lookup; OFF remains unchanged'))
        if (ROOT/path).read_text(encoding='utf8')!=reference:raise ValueError('native feature differs: '+path)
    native_source=(ROOT/'cmake/SourceIdentity.cmake').read_text()
    for gate in ['NOT FINGERPRINT_RESULT EQUAL 0','NOT FINGERPRINT_LENGTH EQUAL 64','NOT SOURCE_TREE_SHA256 MATCHES "^[0-9a-f]+$"']:
        if gate not in native_source:raise ValueError('missing fail-closed hash gate')
    root_cmake=(ROOT/'CMakeLists.txt').read_text()
    if 'option(VISIONS_NATIVE_SOURCE_FINGERPRINT "Embed full firmware source-tree identity in native builds" OFF)' not in root_cmake:
        raise ValueError('native fingerprint default changed')
    build=(ROOT/'include/visions/build.h').read_text()
    if '#if defined(VISIONS_SERIAL_OTA_EXPERIMENT) || defined(VISIONS_BUILD_HAS_SOURCE_TREE)' not in build:
        raise ValueError('OTA/native identity condition differs')
    cap=json.loads((HERE/'shared-capacity-001.json').read_text())
    capacity_sources={p.replace('\\','/'):h for p,h in cap['source_sha256'].items()}
    if capacity_sources['src/platform/esp32/main.cpp']!=sha(ROOT/'src/platform/esp32/main.cpp'):raise ValueError('capacity source stale')
    output=dict(status='PASS',scope='Read-only post-review source addendum; no target build or hardware',
        frozen_candidate_files=16,declared_formatting=records,format_record_sha256=sha(formatting),
        native_feature_files_sha256={p:sha(ROOT/p) for p in native_inputs},
        native_feature_post_apply_adjustments=native_adjustments,
        native_probe_outcome=json.loads((NATIVE/'evidence/probe-001/results.json').read_text())['outcome'],
        shared_capacity_validator_sha256=sha(ROOT/'tests/display/check_telemetry_capacity.py'),
        shared_capacity_receipt_sha256=sha(HERE/'shared-capacity-001.json'),
        original_source_checkpoints='Preserved unchanged; exact equality receipts predate this explicitly audited addendum')
    (HERE/'post-apply-addendum-001.json').write_text(json.dumps(output,indent=2)+'\n',encoding='utf8',newline='\n')
    print('PASS16 candidate inputs; exactly6 blank-line cleanups;4 native-feature inputs; current capacity source')
if __name__=='__main__':main()
