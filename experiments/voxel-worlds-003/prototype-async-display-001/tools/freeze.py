"""One-shot isolated snapshot; no source specimen/shared edits."""
from pathlib import Path
import hashlib,json
LAB=Path(__file__).resolve().parents[1];ROOT=LAB.parents[2]
SOURCE=ROOT/'experiments/voxel-worlds-003/prototype-async-admission-001/overlay/src/platform/esp32/async_admission/private'
SHARED=ROOT/'experiments/voxel-worlds-003/prototype-amber-grain-lut-001/frozen/include'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    if (LAB/'frozen').exists() or (LAB/'private').exists():raise FileExistsError('snapshot already exists')
    inputs={};outputs={}
    for source in sorted(SOURCE.rglob('*')):
        if not source.is_file():continue
        rel=source.relative_to(SOURCE);original=LAB/'frozen/actor'/rel;original.parent.mkdir(parents=True,exist_ok=True);original.write_bytes(source.read_bytes())
        name=rel.as_posix().replace('async_probe_kernel','async_display_kernel');dest=LAB/'private'/name;dest.parent.mkdir(parents=True,exist_ok=True)
        text=source.read_text(encoding='utf8').replace('async_probe_kernel','async_display_kernel').replace('VISIONS_ASYNC_ADMISSION_EXPERIMENT','VISIONS_ASYNC_DISPLAY_EXPERIMENT').replace('VISIONS_ASYNC_ADMISSION_HOST_MODEL','VISIONS_ASYNC_DISPLAY_HOST_MODEL')
        dest.write_text(text,encoding='utf8',newline='\n');inputs[source.relative_to(ROOT).as_posix()]=sha(source);outputs[dest.relative_to(LAB).as_posix()]=sha(dest)
    for source in sorted(SHARED.rglob('*')):
        if not source.is_file():continue
        dest=LAB/'frozen/shared/include'/source.relative_to(SHARED);dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(source.read_bytes());inputs[source.relative_to(ROOT).as_posix()]=sha(source)
    receipt=dict(base_commit='d37ada07f373afb637caaf85b8f28df4fee2aa23',scope='Frozen Engine002/Amber002 actor namespace + display macro rename only; no Amber003 kernel substitution',inputs_sha256=inputs,generated_sha256=outputs)
    (LAB/'source-inputs.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8');print('FROZEN',len(inputs),'inputs',len(outputs),'private files')
if __name__=='__main__':main()
