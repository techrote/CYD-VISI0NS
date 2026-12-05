"""Reviewable Amber comparison overlay against immutable clean6802b11."""
from pathlib import Path
import difflib
import hashlib
import json
import re
import subprocess

LAB=Path(__file__).resolve().parents[1]
ROOT=LAB.parents[2]
BASE='6802b11316588576eb86d6a4c81a35572256b740'
ENGINE=LAB.parent/'prototype-amber-kernel-003'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def replace(text,old,new):
    assert text.count(old)==1,old[:100]
    return text.replace(old,new)
def put(name,text):
    path=LAB/'candidate'/name;path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text(text,encoding='utf8',newline='\n')

def snapshot():
    names=subprocess.check_output(['git','ls-tree','-r','--name-only',BASE],cwd=ROOT,text=True).splitlines()
    selected=[n for n in names if n.startswith(('include/','src/','cmake/','tests/firmware/','tests/display/esp32_mock/')) or n in
              ('CMakeLists.txt','platformio.ini','tests/population/test_stormglass_lmn.cpp')]
    for name in selected:
        data=subprocess.check_output(['git','show',BASE+':'+name],cwd=ROOT)
        for folder in ('base','candidate'):
            path=LAB/folder/name;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(data)

def registry():
    lineage=json.loads((ENGINE/'evidence/provenance.json').read_text())
    imports={'src/population/amber003/engine.inc':ENGINE/'candidate/amber003.cpp',
             'src/population/amber003/amber003.h':ENGINE/'include/amber003.h'}
    for name,source in imports.items():
        assert sha(source)==lineage['files_sha256'][source.relative_to(ROOT).as_posix()]
        path=LAB/'candidate'/name;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(source.read_bytes())
    put('src/population/amber003.cpp','''#if defined(VISIONS_AMBER003_EXPERIMENT)
#if !defined(VISIONS_STORMGLASS_LMN_EXPERIMENT)
#error "Amber003 comparison requires the preserved LMN Amber baseline"
#endif
// One unchanged engine snapshot, three direct factories; no wrapper allocation.
#include "amber003/engine.inc"
#endif
''')
    path='include/visions/population/common.h';text=(LAB/'base'/path).read_text()
    text=replace(text,'  SceneCount };','''#if defined(VISIONS_AMBER003_EXPERIMENT)
  Amber003CacheIndex, Amber003MathIndex, Amber003WorkerIndex,
#endif
  SceneCount };''');put(path,text)
    path='src/population/population.cpp';text=(LAB/'base'/path).read_text()
    text=replace(text,'#include "stormglass_lmn.h"\n#endif',
        '#include "stormglass_lmn.h"\n#endif\n#if defined(VISIONS_AMBER003_EXPERIMENT)\n#include "amber003/amber003.h"\n#endif')
    engine=(LAB/'candidate/src/population/amber003/engine.inc').read_text()
    assert 'constexpr uint32_t kSeed = 0x414d4252u;' in engine
    assert 'static_assert(kArenaBytes == 101376u,' in engine
    metadata=[]
    for symbol in ('kCacheInfo','kMathInfo','kWorkerInfo'):
        block=re.search(r'const SceneInfo '+symbol+r' = (\{.*?\n\});',engine,re.S).group(1)
        block=block.replace('kArenaBytes','101376u').replace('kSeed','0x414d4252u')
        # Keep the literal ID on the brace line for the existing telemetry bound scanner.
        metadata.append('  ,'+re.sub(r'^\{\s*', '{', block))
    text=replace(text,'#endif\n};\nconst SceneInfo& kOceanInfo',
        '#endif\n#if defined(VISIONS_AMBER003_EXPERIMENT)\n'+'\n'.join(metadata)+'\n#endif\n};\nconst SceneInfo& kOceanInfo')
    text=replace(text,'    default: return nullptr;',
'''#if defined(VISIONS_AMBER003_EXPERIMENT)
    case Amber003CacheIndex: return makeAmber003Cache();
    case Amber003MathIndex: return makeAmber003Math();
    case Amber003WorkerIndex: return makeAmber003Worker();
#endif
    default: return nullptr;''');put(path,text)

def build_configuration():
    path='CMakeLists.txt';text=(LAB/'base'/path).read_text()
    text=replace(text,'option(VISIONS_NATIVE_SOURCE_FINGERPRINT',
'''option(VISIONS_AMBER003_EXPERIMENT "Register exact Amber cache/math/worker comparison aliases" OFF)
if(VISIONS_AMBER003_EXPERIMENT AND NOT VISIONS_STORMGLASS_LMN_EXPERIMENT)
  message(FATAL_ERROR "Amber003 comparison requires VISIONS_STORMGLASS_LMN_EXPERIMENT=ON")
endif()
option(VISIONS_NATIVE_SOURCE_FINGERPRINT''')
    text=replace(text,'add_executable(visions src/platform/native/main.cpp)',
'''if(VISIONS_AMBER003_EXPERIMENT)
  target_compile_definitions(visions_core PUBLIC VISIONS_AMBER003_EXPERIMENT=1)
endif()
add_executable(visions src/platform/native/main.cpp)''')
    text=replace(text,'  add_executable(voxel_renaissance_tests',
'''  add_executable(amber003_integration_tests tests/population/test_amber003.cpp)
  target_link_libraries(amber003_integration_tests PRIVATE visions_core)
  add_test(NAME amber003_integration COMMAND amber003_integration_tests)
  set_tests_properties(amber003_integration PROPERTIES TIMEOUT 120)
  if(VISIONS_AMBER003_EXPERIMENT)
    add_executable(amber003_boot_tests tests/firmware/test_amber003_boot.cpp
      tests/firmware/model.cpp tests/firmware/rtos_model.cpp src/display/esp32.cpp)
    target_include_directories(amber003_boot_tests BEFORE PRIVATE tests/firmware tests/display/esp32_mock)
    target_compile_definitions(amber003_boot_tests PRIVATE ARDUINO=1 ARDUINO_ARCH_ESP32=1
      VISIONS_LCD_HZ=40000000 VISIONS_DEFAULT_STRIP_ROWS=16 VISIONS_AMBER003_BOOT_SELF_TEST=1)
    target_link_libraries(amber003_boot_tests PRIVATE visions_core)
    foreach(amber_case normal worker-fail heap-fail)
      add_test(NAME amber003_boot_${amber_case} COMMAND amber003_boot_tests ${amber_case})
      set_tests_properties(amber003_boot_${amber_case} PROPERTIES TIMEOUT 120)
    endforeach()
  endif()
  add_executable(voxel_renaissance_tests''');put(path,text)
    path='platformio.ini';text=(LAB/'base'/path).read_text();text+='''
; Same-image Amber reference/cache/math/worker lane; preserved dual OTA layout.
[env:cyd-serial-ota-amber003]
extends = env:cyd-serial-ota-stormglass-lmn
build_flags =
  ${env:cyd-serial-ota-stormglass-lmn.build_flags}
  -DVISIONS_AMBER003_EXPERIMENT=1
  -DVISIONS_AMBER003_BOOT_SELF_TEST=1
''';put(path,text)
    path='tests/population/test_stormglass_lmn.cpp';text=(LAB/'base'/path).read_text()
    text=replace(text,'  require(sceneCount() == 39u, "experimental roster is baseline32 plus seven IDs");',
'''#if defined(VISIONS_AMBER003_EXPERIMENT)
  require(sceneCount() == 42u, "LMN baseline plus three gated Amber aliases");
#else
  require(sceneCount() == 39u, "experimental roster is baseline32 plus seven IDs");
#endif''');put(path,text)

def startup_smoke():
    path='src/platform/esp32/main.cpp';text=(LAB/'base'/path).read_text()
    text=replace(text,'  const int initial=findScene("gate");',
'''#if defined(VISIONS_AMBER003_BOOT_SELF_TEST)
#if !defined(VISIONS_AMBER003_EXPERIMENT)
#error "Amber003 boot smoke requires the experimental aliases"
#endif
  const int initial=findScene("amber003-worker");
#else
  const int initial=findScene("gate");
#endif''')
    text=replace(text,'  app->setHud(true);ready=true;previous_loop_us=esp_timer_get_time();',
'''#if defined(VISIONS_AMBER003_BOOT_SELF_TEST)
  if(initial<0||!app->scene()->supportsParallelUpdate()||!parallel_rows.begin()){
    fail("Amber003 compute smoke initialization failed");return;
  }
  compute_enabled=true;app->setComputeExecutor(&parallel_rows);app->setHud(false);
  app->step(); // Synchronous compute path finishes before ready/first LCD frame.
  if(!app->healthy()||app->frame()!=1){fail("Amber003 compute smoke update failed");return;}
#else
  app->setHud(true);
#endif
  ready=true;previous_loop_us=esp_timer_get_time();''');put(path,text)
    # Keep the entire deferred confirmation/receiver region byte-identical.
    original=(LAB/'base'/path).read_text()
    begin=original.index('bool pendingOtaVerification()');end=original.index('uint32_t heapFree()')
    assert original[begin:end]==text[text.index('bool pendingOtaVerification()'):text.index('uint32_t heapFree()')]

def freeze():
    for source in (LAB/'tests').glob('*.cpp'):
        target='tests/firmware/' if source.name.endswith('_boot.cpp') else 'tests/population/'
        put(target+source.name,source.read_text())
    files=sorted(p.relative_to(LAB/'candidate').as_posix() for p in (LAB/'candidate').rglob('*') if p.is_file())
    patch=''
    for name in files:
        original=LAB/'base'/name
        if original.exists() and original.read_bytes()==(LAB/'candidate'/name).read_bytes():continue
        before=original.read_text() if original.exists() else ''
        after=(LAB/'candidate'/name).read_text()
        patch+=''.join(difflib.unified_diff(before.splitlines(True),after.splitlines(True),
            fromfile='a/'+name if original.exists() else '/dev/null',tofile='b/'+name))
    (LAB/'evidence').mkdir(exist_ok=True)
    (LAB/'amber003-integration.patch').write_text(patch,encoding='utf8',newline='\n')
    (LAB/'evidence/source-inputs.json').write_text(json.dumps({'base_commit':BASE,'imported_engine_sha256':sha(ENGINE/'candidate/amber003.cpp'),
        'imported_header_sha256':sha(ENGINE/'include/amber003.h'),'candidate_sha256':{n:sha(LAB/'candidate'/n) for n in files}},indent=2)+'\n',encoding='utf8',newline='\n')
    print('Generated isolated6802 overlay and applicable patch; real shared source untouched')

if __name__=='__main__':
    snapshot();registry();build_configuration();startup_smoke();freeze()
