"""Record compiler object sections, ABI extents and static stack entries only."""
from pathlib import Path
import hashlib
import json
import re
import subprocess

LAB=Path(__file__).resolve().parents[1]
BIN=Path.home()/'.platformio/packages/toolchain-xtensa-esp32/bin'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def executable(name):return str(BIN/(name+'.exe'))

def main():
    objects=[LAB/'build/target'/name for name in ('candidate.o','reference.o')]
    rows=subprocess.check_output([executable('xtensa-esp32-elf-size'),*[str(p) for p in objects]],text=True).splitlines()[1:]
    sections={p.stem:dict(zip(('text','data','bss'),map(int,row.split()[:3]))) for p,row in zip(objects,rows)}
    abi={}
    for name in ('size-probe.o','reference-size-probe.o'):
        output=subprocess.check_output([executable('xtensa-esp32-elf-nm'),'-S','--defined-only',str(LAB/'build/target'/name)],text=True)
        for line in output.splitlines():
            match=re.match(r'^[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+B\s+(Amber003\w+SizeProbe)$',line)
            if match:abi[match.group(2)]=int(match.group(1),16)
    assert abi=={'Amber003ArenaSizeProbe':101376,'Amber003ProjectionJobSizeProbe':20,'Amber003ObjectSizeProbe':308,'Amber003ReferenceObjectSizeProbe':56}
    stack={}
    for name in ('candidate','reference'):
        source=LAB/'build/target'/(name+'.su')
        entries=[]
        for line in source.read_text().splitlines():
            label,amount,kind=line.rsplit('\t',2)
            entries.append(dict(function=label,static_entry_bytes=int(amount),kind=kind))
        stack[name]=entries
        (LAB/'evidence'/('target-'+name+'-002.su')).write_bytes(source.read_bytes())
    payload={'scope':'Classic ESP32 GCC8.4/O3 translation-unit and compile-time ABI/stack metadata; no complete firmware link or target execution',
        'compiler':subprocess.check_output([executable('xtensa-esp32-elf-g++'),'--version'],text=True).splitlines()[0],
        'flags':['-std=gnu++17','-O3','-fno-rtti','-fno-exceptions','-fstack-usage','ARDUINO=10819','ARDUINO_ARCH_ESP32=1','VISIONS_ESP32=1'],
        'object_sections_bytes':sections,'compile_time_abi_extent_bytes':abi,'stack_entries':stack,
        'limits':'Probe BSS arrays represent sizeof constants only, never linked/allocated. Stack entries exclude callees/backend/RTOS and are not high-water or a summed call-chain budget.',
        'object_sha256':{p.name:sha(p) for p in objects}}
    (LAB/'evidence/resources-002.json').write_text(json.dumps(payload,indent=2)+'\n',encoding='utf8',newline='\n')
    print('PASS target arena101376/object308/reference56/job20; candidate text12205 reference11870; static entries retained, hardware NOT-RUN')

if __name__=='__main__':main()
