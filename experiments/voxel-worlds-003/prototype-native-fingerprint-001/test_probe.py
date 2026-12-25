"""Actual isolated CMake/header/C++ identity probes; no shared source or hardware."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
MINI='''cmake_minimum_required(VERSION 3.20)
project(native_identity_probe LANGUAGES CXX)
option(VISIONS_NATIVE_SOURCE_FINGERPRINT "Opt-in source tree" OFF)
if(VISIONS_NATIVE_SOURCE_FINGERPRINT)
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
endif()
add_custom_target(source_identity
  COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_SOURCE_DIR} -DOUTPUT_DIR=${CMAKE_BINARY_DIR}/generated
    -DVISIONS_NATIVE_SOURCE_FINGERPRINT=${VISIONS_NATIVE_SOURCE_FINGERPRINT}
    -DVISIONS_NATIVE_PYTHON_EXECUTABLE=${Python3_EXECUTABLE}
    -P ${CMAKE_SOURCE_DIR}/cmake/SourceIdentity.cmake
  BYPRODUCTS ${CMAKE_BINARY_DIR}/generated/visions_generated_build.h VERBATIM)
add_executable(identity_probe src/app/identity_probe.cpp)
add_dependencies(identity_probe source_identity)
target_include_directories(identity_probe PRIVATE include ${CMAKE_BINARY_DIR}/generated)
target_compile_definitions(identity_probe PRIVATE VISIONS_CMAKE_BUILD=1)
add_executable(ota_probe src/app/identity_probe.cpp)
add_dependencies(ota_probe source_identity)
target_include_directories(ota_probe PRIVATE include ${CMAKE_BINARY_DIR}/generated)
target_compile_definitions(ota_probe PRIVATE VISIONS_CMAKE_BUILD=1 VISIONS_SERIAL_OTA_EXPERIMENT=1 VISIONS_SOURCE_TREE_SHA256="${OTA_PROBE_TREE}")
'''

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cmake',type=Path);parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    cmake=args.cmake or shutil.which('cmake')
    if not cmake:
        cache=(ROOT/'build-stormglass-lmn/CMakeCache.txt').read_text(encoding='utf-8')
        cmake=re.search(r'^CMAKE_COMMAND:INTERNAL=(.+)$',cache,re.M)[1]
    args.output=args.output.resolve();args.output.mkdir(parents=True,exist_ok=False)
    commands=[];checks=[]
    def run(argv,cwd,ok=True):
        result=subprocess.run([str(a) for a in argv],cwd=cwd,capture_output=True,text=True,encoding='utf-8')
        commands.append(dict(command=[str(a) for a in argv],exit=result.returncode,stdout=result.stdout,stderr=result.stderr))
        if ok and result.returncode:raise RuntimeError(result.stdout+'\n'+result.stderr)
        if not ok and result.returncode==0:raise AssertionError('expected closed failure')
        return result.stdout.strip()
    def save(outcome,error=None):
        (args.output/'commands.jsonl').write_text(''.join(json.dumps(c)+'\n' for c in commands),encoding='utf-8')
        (args.output/'results.json').write_text(json.dumps(dict(outcome=outcome,error=error,
            scope='ISOLATED ACTUAL NATIVE CMAKE/HEADER/EXE PROBE; no CYD or physical performance result',checks=checks),indent=2)+'\n',encoding='utf-8')
    try:
        with tempfile.TemporaryDirectory(prefix='visions-native-identity-') as temp:
            source=Path(temp)
            for name in ('cmake/SourceIdentity.cmake','include/visions/build.h','tools/native_source_fingerprint.py'):
                target=source/name;target.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(HERE/'candidate'/name,target)
            shutil.copyfile(ROOT/'tools/source_tree_fingerprint.py',source/'tools/source_tree_fingerprint.py')
            (source/'CMakeLists.txt').write_text(MINI,encoding='utf-8')
            (source/'src/app').mkdir(parents=True)
            (source/'src/app/identity_probe.cpp').write_text('#include "visions/build.h"\n#include <iostream>\nint main(){std::cout<<visions::kBuildIdentity<<"\\n";}\n',encoding='utf-8')
            (source/'README.md').write_text('host probe\n',encoding='utf-8')
            (source/'.gitignore').write_text('out*/\n',encoding='utf-8')
            run(['git','init','-q'],source);run(['git','add','.'],source)
            run(['git','-c','user.name=Identity Probe','-c','user.email=identity-probe@example.invalid','commit','-qm','isolated probe inputs'],source)
            def tree():return run([sys.executable,source/'tools/native_source_fingerprint.py','--root',source],source)
            initial_tree=tree();assert re.fullmatch('[0-9a-f]{64}',initial_tree)
            def configure(mode):
                build=source/('out-'+mode.lower())
                run([cmake,'-S',source,'-B',build,'-G','Visual Studio 17 2022',f'-DVISIONS_NATIVE_SOURCE_FINGERPRINT={mode}',f'-DPython3_EXECUTABLE={sys.executable}',f'-DOTA_PROBE_TREE={initial_tree}'],source)
                return build
            def build_probe(build,target='identity_probe'):
                run([cmake,'--build',build,'--config','Release','--target',target],source)
                exe=build/'Release'/(target+'.exe');marker=run([exe],source)
                header=(build/'generated/visions_generated_build.h').read_text(encoding='utf-8')
                checks.append(dict(target=target,build=build.name,identity=marker,header=header,exe_sha256=hashlib.sha256(exe.read_bytes()).hexdigest(),firmware_tree=tree()))
                return marker,header
            off=configure('OFF');marker,header=build_probe(off)
            assert re.fullmatch('VISIONS_BUILD:[0-9a-f]{12}:(clean|dirty)',marker) and 'VISIONS_BUILD_HAS_SOURCE_TREE' not in header
            ota_marker,_=build_probe(off,'ota_probe');assert ota_marker.endswith(':'+initial_tree)
            on=configure('ON');marker,header=build_probe(on)
            assert marker.endswith(':'+initial_tree) and '#define VISIONS_BUILD_HAS_SOURCE_TREE 1' in header and tree()==initial_tree
            (source/'README.md').write_text('docs only change\n',encoding='utf-8')
            marker,_=build_probe(on);assert tree()==initial_tree and marker.endswith(':'+initial_tree)
            (source/'src/app/identity_probe.cpp').write_text((source/'src/app/identity_probe.cpp').read_text()+'// changed firmware input\n',encoding='utf-8')
            changed_tree=tree();assert changed_tree!=initial_tree
            marker,_=build_probe(on);assert marker.endswith(':'+changed_tree)
            (source/'tools/native_source_fingerprint.py').write_text('print("bad")\n',encoding='utf-8')
            run([cmake,'--build',on,'--config','Release','--target','source_identity'],source,ok=False)
            checks.append(dict(check='invalid derived fingerprint fails closed',pass_=True))
        save('PASS');print('PASS: actual CMake OFF/ON, C++ identities, unchanged OTA branch, docs/generated invariance, firmware change and invalid-derive rejection')
    except Exception as error:save('FAIL',repr(error));raise

if __name__=='__main__':main()
