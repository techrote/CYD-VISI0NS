"""Record exact Amber experiment inputs/artifacts; no hardware access."""
import hashlib
import json
from pathlib import Path
import subprocess
LAB=Path(__file__).resolve().parents[1]
ROOT=LAB.parents[2]
OUT=LAB/'evidence/provenance.json'
files=[p for p in LAB.rglob('*') if p.is_file() and p!=OUT and 'build' not in p.relative_to(LAB).parts and '__pycache__' not in p.parts]
files += [ROOT/p for p in ('include/visions/scene.h','include/visions/compute.h','include/visions/population/common.h',
                         'include/visions/population/signed_quotient_stepper.h','include/visions/population/voxel_projection.h',
                         'src/population/sine.cpp','src/app/palette.cpp')]
hashes={p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(set(files))}
tree=hashlib.sha256(''.join(k+'\t'+v+'\n' for k,v in sorted(hashes.items())).encode()).hexdigest()
binaries={p.relative_to(ROOT).as_posix():{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()}
          for p in sorted((LAB/'build').glob('*')) if p.suffix in ('.exe','.o')}
payload={'scope':'isolated exact-output host and Xtensa translation-unit experiments; no firmware link/board/FPS',
         'worktree_head':subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
         'tree_fingerprint_sha256':tree,'tree_rule':'SHA256 of sorted POSIX repository path + TAB + per-file SHA256 + LF; self/build excluded',
         'files_sha256':hashes,'binary_artifacts':binaries,
         'toolchains':{'host':'MSVC2022 C++17 /O2 /W4 /fp:precise','target':'Xtensa ESP32 GCC8.4 O3 translation units, ARDUINO paths'},
         'canonical_receipts':['evidence/host-003.log','evidence/target-001.log'],
         'native_exact_frames_per_candidate':741,'native_state_comparisons':17307,'quotient_oracle_cases':2609376}
OUT.write_text(json.dumps(payload,indent=2)+'\n',encoding='utf-8',newline='\n')
print('recorded',len(hashes),'inputs;',len(binaries),'binaries; fingerprint',tree)
