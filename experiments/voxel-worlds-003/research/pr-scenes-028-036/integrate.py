"""Import reviewed scene-only PR stack into an explicitly gated resident-OTA lane."""
from pathlib import Path
import hashlib
import json
import re
import subprocess

ROOT = Path(__file__).resolve().parents[4]
TIP = '594f8a2c6170f828c1e77f1887ea476d6157981c'
MACRO = 'VISIONS_PR_SCENES_028_036'
PACKS = ['atlas', 'strata', 'volume', 'kinetic', 'aether', 'hydro', 'nimbus', 'radiance']

def blob(path):
    return subprocess.check_output(['git', '-C', str(ROOT), 'show', TIP + ':' + path])

def replace(path, old, new):
    p = ROOT / path
    text = p.read_text(encoding='utf-8')
    if text.count(old) != 1:
        raise ValueError('Expected unique anchor: ' + path + ': ' + old[:60])
    p.write_text(text.replace(old, new), encoding='utf-8', newline='\n')

records = []
for pack in PACKS:
    for path in [f'include/visions/population/{pack}_voxel.h',
                 f'src/population/{pack}_voxel.cpp',
                 f'tests/population/test_{pack}_voxel.cpp']:
        raw = blob(path)
        adopted = raw
        if path.startswith('src/'):
            adopted = ('// Reviewed PR scene; opt-in roster, original renderer retained.\n'
                       f'#if defined({MACRO})\n').encode() + raw + b'\n#endif\n'
        target = ROOT / path
        if target.exists():
            raise ValueError('Refusing overwrite: ' + path)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(adopted)
        records.append(dict(path=path, donor_commit=TIP,
                            donor_sha256=hashlib.sha256(raw).hexdigest(),
                            adopted_sha256=hashlib.sha256(adopted).hexdigest(),
                            change='compile gate only' if adopted != raw else 'unchanged'))

donor_common = blob('include/visions/population/common.h').decode()
indices = re.search(r'ExpeditionIndex, (AtlasCelestialIndex, .*?), SceneCount', donor_common).group(1)
decls = '\n'.join(line for line in donor_common.splitlines()
                  if any(line.startswith('Scene* make' + pack.capitalize()) for pack in PACKS))
replace('include/visions/population/common.h', '  SceneCount };',
        f'#if defined({MACRO})\n  {indices},\n#endif\n  SceneCount }};')
replace('include/visions/population/common.h', '}} // namespace visions::population',
        f'#if defined({MACRO})\n{decls}\n#endif\n}}}} // namespace visions::population')

donor_population = blob('src/population/population.cpp').decode()
rows = [line for line in donor_population.splitlines() if re.match(r'  \{"(?:' + '|'.join(PACKS) + r')-', line)]
assert len(rows) == 24
metadata = '\n'.join('  ,' + row.strip().rstrip(',') for row in rows)
replace('src/population/population.cpp', '\n};\nconst SceneInfo& kOceanInfo',
        f'\n#if defined({MACRO})\n{metadata}\n#endif\n}};\nconst SceneInfo& kOceanInfo')
cases = '\n'.join(line for line in donor_population.splitlines()
                  if any(line.startswith('    case ' + pack.capitalize()) for pack in PACKS))
assert len(cases.splitlines()) == 8
replace('src/population/population.cpp', '    default: return nullptr;',
        f'#if defined({MACRO})\n{cases}\n#endif\n    default: return nullptr;')

replace('CMakeLists.txt', 'option(VISIONS_NATIVE_SOURCE_FINGERPRINT',
        'option(VISIONS_PR_SCENES_028_036 "Register reviewed PR28/30-36 scene comparison lane" OFF)\noption(VISIONS_NATIVE_SOURCE_FINGERPRINT')
replace('CMakeLists.txt', 'add_executable(visions src/platform/native/main.cpp)',
        f'if({MACRO})\n  target_compile_definitions(visions_core PUBLIC {MACRO}=1)\nendif()\nadd_executable(visions src/platform/native/main.cpp)')
donor_cmake = blob('CMakeLists.txt').decode()
tests = donor_cmake[donor_cmake.index('  add_executable(atlas_voxel_tests'):donor_cmake.index('  add_executable(population_morphology')]
replace('CMakeLists.txt', '  add_executable(population_morphology',
        f'  if({MACRO})\n{tests}  endif()\n  add_executable(population_morphology')

with (ROOT / 'platformio.ini').open('a', encoding='utf-8', newline='\n') as out:
    out.write('\n; Submitted PR scene baseline; resident updater, original projections.\n'
              '[env:cyd-serial-ota-pr-scenes-028-036]\n'
              'extends = env:cyd-serial-ota-amber003\n'
              'build_flags =\n'
              '  ${env:cyd-serial-ota-amber003.build_flags}\n'
              f'  -D{MACRO}=1\n')

receipt = dict(scope='scene-only baseline adoption; no physical claim', donor_tip=TIP,
               feature_gate=MACRO, files=records,
               scene_ids=[re.search(r'\{"([^"]+)', row).group(1) for row in rows],
               shared_adaptations=['append-only gated enum/metadata/factories',
                                   'dedicated native tests and resident OTA build environment'])
(Path(__file__).parent / 'integration-001.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')
print('Imported 24 files / 24 families / 72 presets under explicit gate; no renderer arithmetic changed')
