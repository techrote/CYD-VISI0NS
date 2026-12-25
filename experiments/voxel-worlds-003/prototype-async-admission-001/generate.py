"""Build the isolated overlay/patch from exact retained base; never changes shared firmware."""
from pathlib import Path
import hashlib,json,subprocess,difflib
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def replace_once(text,old,new):
    if text.count(old)!=1:raise RuntimeError('base anchor mismatch: '+old[:80])
    return text.replace(old,new)
def main():
    inputs=json.loads((HERE/'base-inputs.json').read_text())
    for name,value in inputs['files'].items():
        if sha(HERE/'base'/name)!=value:raise RuntimeError('base drift: '+name)
    text=(HERE/'base/src/platform/esp32/main.cpp').read_text()
    text=replace_once(text,'#include <cerrno>','#include <cerrno>\n#if defined(VISIONS_ASYNC_ADMISSION_EXPERIMENT)\n#include "async_admission/probe.h"\n#if !defined(VISIONS_SERIAL_OTA_EXPERIMENT) && !defined(VISIONS_ASYNC_ADMISSION_HOST_MODEL)\n#error "Admission probe requires the preserved resident OTA lane"\n#endif\n#endif')
    text=replace_once(text,'void commandLine(std::string_view text) {',
      '#if defined(VISIONS_ASYNC_ADMISSION_EXPERIMENT)\n'+(HERE/'main-adapter.inc').read_text()+'\n#endif\nvoid commandLine(std::string_view text) {\n#if defined(VISIONS_ASYNC_ADMISSION_EXPERIMENT)\n  uint32_t probe_request=0;bool probe_recognized=false;\n  const bool valid_probe=visions::async_admission::parse(text,probe_request,probe_recognized);\n  if(probe_recognized){\n    if(!valid_probe){telemetry.line("{\\"type\\":\\"error\\",\\"message\\":\\"expected @ID asyncprobe 1\\"}");return;}\n    request_id=probe_request;runAsyncAdmission();return;\n  }\n#endif')
    # Existing OTA functions/receiver are not edited. Default macro-off source
    # retains the same commands, roster, setup and loop behavior.
    path=HERE/'overlay/src/platform/esp32/main.cpp';path.parent.mkdir(parents=True,exist_ok=True);path.write_text(text,newline='\n')
    ini=(HERE/'base/platformio.ini').read_text()+'''\n; Allocation/lifecycle only: no async display integration, command opt-in.\n[env:cyd-serial-ota-async-admission]\nextends = env:cyd-serial-ota-amber003\nbuild_flags =\n  ${env:cyd-serial-ota-amber003.build_flags}\n  -DVISIONS_ASYNC_ADMISSION_EXPERIMENT=1\n  -DDOUBLE_INDEX_FREERTOS=1\n  -Isrc/platform/esp32/async_admission/private/frozen/include\n'''
    (HERE/'overlay/platformio.ini').write_text(ini,newline='\n')
    # Portable project-relative patch headers, including new gated files.
    diff=[]
    for p in sorted((HERE/'overlay').rglob('*')):
        if not p.is_file():continue
        rel=p.relative_to(HERE/'overlay').as_posix();old=HERE/'base'/rel
        previous=old.read_text().splitlines(keepends=True) if old.exists() else []
        current=p.read_text().splitlines(keepends=True)
        if previous==current:continue
        diff.append(f'diff --git a/{rel} b/{rel}\n'+('' if old.exists() else 'new file mode 100644\n'))
        diff.extend(difflib.unified_diff(previous,current,fromfile='a/'+rel if old.exists() else '/dev/null',tofile='b/'+rel))
    (HERE/'async-admission.patch').write_text(''.join(diff),newline='\n')
    receipt={'base_commit':inputs['commit'],'scope':'isolated overlay only; no shared files, no upload',
      'overlay_sha256':{p.relative_to(HERE/'overlay').as_posix():sha(p) for p in (HERE/'overlay').rglob('*') if p.is_file()},'patch_sha256':sha(HERE/'async-admission.patch')}
    (HERE/'overlay-inputs.json').write_text(json.dumps(receipt,indent=2)+'\n')
    print('Generated',len(receipt['overlay_sha256']),'overlay files; base',inputs['commit'])
if __name__=='__main__':main()
