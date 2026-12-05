"""Replay only the local main/environment overlay; never shared source edits."""
from pathlib import Path
import difflib,hashlib,json
HERE=Path(__file__).resolve().parent
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def once(text,old,new):
 if text.count(old)!=1:raise ValueError('base anchor changed '+old[:70])
 return text.replace(old,new)
def main():
 base=json.loads((HERE/'base-inputs.json').read_text())
 for name,value in base['files'].items():assert sha(HERE/'base'/name)==value,name
 text=(HERE/'base/src/platform/esp32/main.cpp').read_text()
 text=once(text,'#include <cerrno>','#include <cerrno>\n#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT)\n#include "async_display/controller.h"\n#if !defined(VISIONS_SERIAL_OTA_EXPERIMENT) && !defined(VISIONS_ASYNC_DISPLAY_HOST_MODEL)\n#error "Finite display requires the preserved resident OTA lane"\n#endif\n#endif')
 adapter=(HERE/'main-adapter.inc').read_text();assert '// END_RECORD' not in adapter and '// SAMPLE_HOOK' not in adapter
 dispatch='''#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT)
  visions::async_display::Request display_request;bool display_recognized=false;
  const bool valid_display=visions::async_display::parse(text,display_request,display_recognized);
  if(display_recognized){
    if(!valid_display){telemetry.line("{\\"type\\":\\"error\\",\\"message\\":\\"expected @ID asyncdisplay COUNT1..128 N1|4\\"}");return;}
    request_id=display_request.id;runAsyncDisplay(display_request);return;
  }
#endif
'''
 text=once(text,'void commandLine(std::string_view text) {','#if defined(VISIONS_ASYNC_DISPLAY_EXPERIMENT)\n'+adapter+'\n#endif\nvoid commandLine(std::string_view text) {\n'+dispatch)
 path=HERE/'overlay/src/platform/esp32/main.cpp';path.parent.mkdir(parents=True,exist_ok=True);path.write_text(text,encoding='utf8',newline='\n')
 ini=(HERE/'base/platformio.ini').read_text()+'''\n; Finite fixed-context display experiment; no partition migration or ordinary roster change.
[env:cyd-serial-ota-async-display]
extends = env:cyd-serial-ota-amber003
build_src_flags = -O3 -fstack-usage
build_flags =
  ${env:cyd-serial-ota-amber003.build_flags}
  -DVISIONS_ASYNC_DISPLAY_EXPERIMENT=1
  -DDOUBLE_INDEX_FREERTOS=1
  -Isrc/platform/esp32/async_display/private
  -Isrc/platform/esp32/async_display/private/frozen/include
'''
 (HERE/'overlay/platformio.ini').write_text(ini,encoding='utf8',newline='\n');diff=[]
 for path in sorted((HERE/'overlay').rglob('*')):
  if not path.is_file():continue
  rel=path.relative_to(HERE/'overlay').as_posix();old=HERE/'base'/rel;before=old.read_text().splitlines(True) if old.exists() else [];after=path.read_text().splitlines(True)
  if before==after:continue
  diff.append(f'diff --git a/{rel} b/{rel}\n'+('' if old.exists() else 'new file mode 100644\n'));diff.extend(difflib.unified_diff(before,after,fromfile='a/'+rel if old.exists() else '/dev/null',tofile='b/'+rel))
 (HERE/'async-display.patch').write_text(''.join(diff),encoding='utf8',newline='\n')
 receipt=dict(base_commit=base['commit'],scope='isolated finite overlay only; no install',overlay_sha256={p.relative_to(HERE/'overlay').as_posix():sha(p) for p in (HERE/'overlay').rglob('*') if p.is_file()},patch_sha256=sha(HERE/'async-display.patch'))
 (HERE/'overlay-inputs.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8');print('Generated',len(receipt['overlay_sha256']),'files on',base['commit'])
if __name__=='__main__':main()
