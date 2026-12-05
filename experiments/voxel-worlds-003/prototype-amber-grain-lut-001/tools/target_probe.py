"""Classic ESP32 compiler-only O3 candidate/reference evidence, no PIO/ports."""
from pathlib import Path
import argparse,hashlib,json,os,re,subprocess
LAB=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser();p.add_argument('--output',required=True);a=p.parse_args();out=LAB/a.output;out.mkdir(parents=True,exist_ok=False)
    tool=Path(os.environ['USERPROFILE'])/'.platformio/packages/toolchain-xtensa-esp32/bin'
    def command(name,args):
        result=subprocess.run([str(tool/('xtensa-esp32-elf-'+name+'.exe')),*map(str,args)],cwd=LAB,text=True,encoding='utf8',errors='replace',capture_output=True)
        if result.returncode:raise RuntimeError(result.stdout+result.stderr)
        return result.stdout+result.stderr
    flags=['-std=gnu++17','-O3','-fno-rtti','-fno-exceptions','-fstack-usage','-DARDUINO=10819','-DARDUINO_ARCH_ESP32=1','-DVISIONS_ESP32=1','-I',LAB/'frozen/include','-I',LAB/'include','-I',LAB/'frozen/src/population/amber003','-Wall','-Wextra']
    sources={'candidate':'candidate/grain.cpp','reference':'reference/math.cpp','size-probe':'target/size_probe.cpp','reference-size-probe':'target/reference_size_probe.cpp'}
    logs=[]
    for name,src in sources.items():
        cmd=[*flags,'-MMD','-MF',out/(name+'.d'),'-c',LAB/src,'-o',out/(name+'.o')]
        logs.append({'command':[str(x) for x in cmd],'output':command('g++',cmd)})
    text=command('size',[out/'candidate.o',out/'reference.o']);(out/'sizes.txt').write_text(text)
    symbols=command('nm',['-C','-S','--size-sort',out/'candidate.o']);(out/'candidate-symbols.txt').write_text(symbols)
    # GCC inlines projectRange into this retained synchronous column callback.
    # Inspect actual optimized roots rather than disabling inlining for a probe.
    for symbol in ('AmberShear003::updateBatch','AmberShear003::renderSpan','AmberShear003::projectColumns','visions::grain::make'):
        assert symbol in symbols,symbol
    (out/'candidate-disassembly.txt').write_text(command('objdump',['-d','-C',out/'candidate.o']))
    size_symbols=command('nm',['-S','--size-sort',out/'size-probe.o'])+command('nm',['-S','--size-sort',out/'reference-size-probe.o'])
    (out/'resource-symbols.txt').write_text(size_symbols)
    resources={m.group(2):int(m.group(1),16) for m in re.finditer(r'^[0-9a-f]+\s+([0-9a-f]+)\s+[A-Za-z]\s+(Grain\w+)$',size_symbols,re.M)}
    assert resources['GrainColorLutBytes']==32 and resources['GrainMasksBytes']==8 and resources['GrainArenaBytes']==101376
    # Retain the full compiler dependency set, including actual toolchain headers.
    deps={}
    for path in out.glob('*.d'):
        data=path.read_text().replace('\\\n','');rhs=data.split('.o:',1)[1]
        for item in re.findall(r'(?:[^\s\\]|\\.)+',rhs):
            dep=Path(item.replace('\\ ', ' '));dep=dep if dep.is_absolute() else LAB/dep
            assert dep.is_file(),dep;deps[str(dep.resolve())]=sha(dep)
    inputs={str(p.relative_to(LAB)).replace('\\','/'):sha(p) for p in LAB.rglob('*') if p.is_file() and not any(x.startswith('build') or x in {'evidence','__pycache__'} for x in p.relative_to(LAB).parts)}
    (out/'commands.json').write_text(json.dumps(logs,indent=2)+'\n')
    receipt=dict(result='PASS',scope='Classic ESP32 real GCC O3 ET_REL objects only; not full application link, allocation or physical performance',compiler=command('g++',['--version']),flags=list(map(str,flags)),retained_roots=['updateBatch','renderSpan','projectColumns (projectRange inlined)','grain::make'],resources=resources,inputs=inputs,compiler_dependencies=deps,artifacts={p.name:sha(p) for p in out.iterdir() if p.is_file()})
    (out/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf8');print(text);print(json.dumps(resources,indent=2));print('PASS retained classic ESP32 methods + ABI + stack metadata; hardware NOT RUN')
if __name__=='__main__':main()
