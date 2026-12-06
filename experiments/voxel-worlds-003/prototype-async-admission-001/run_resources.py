"""Retain actual classic-LX6 type accounting; ET_REL compile only, no runtime claim."""
import argparse,hashlib,json,struct,subprocess
from pathlib import Path
HERE=Path(__file__).resolve().parent
FIELDS=('engine_bytes','driver_static_bytes','control_bytes','control_alignment','producer_stack_request_bytes','tcb_api_bytes','saved_bytes','result_bytes','hooks_bytes','engine_info_bytes','context_bytes','palette_bytes','primary_bytes','back_bytes')
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--output',type=Path,required=True);args=parser.parse_args();out=args.output.resolve();out.mkdir(parents=True,exist_ok=False)
    cfg=json.loads((HERE.parent/'prototype-voxel-double-index-002/target-probe/config.json').read_text());packages=Path.home()/'.platformio/packages'
    framework=packages/cfg['framework_package'];sdk=framework/'tools/sdk/esp32';tool=packages/cfg['toolchain_package']/'bin';cc=tool/'xtensa-esp32-elf-g++.exe';objcopy=tool/'xtensa-esp32-elf-objcopy.exe'
    inc=[HERE/'base/include',HERE/'overlay/src/platform/esp32/async_admission/private/frozen/include',sdk/'qio_qspi/include']
    inc+=sorted(d for d in (sdk/'include').rglob('*') if d.is_dir() and d.name in ('include','platform_include','esp32'))
    for name in ('FreeRTOSConfig.h','portmacro.h'):
        for p in (sdk/'include').rglob(name):inc.extend([p.parent,p.parent.parent])
    flags=['-std=gnu++17','-O3','-mlongcalls','-mtext-section-literals','-fno-exceptions','-fno-rtti','-ffunction-sections','-fdata-sections','-DARDUINO=10819','-DARDUINO_ARCH_ESP32=1','-DESP32=1','-DESP_PLATFORM=1','-DDOUBLE_INDEX_FREERTOS=1','-DVISIONS_ASYNC_ADMISSION_EXPERIMENT=1']+[a for p in dict.fromkeys(inc) for a in ('-I',str(p))]
    records=[];outcome='FAIL';resources={};deps={}
    def run(cmd):
        p=subprocess.run([str(x) for x in cmd],capture_output=True,text=True,encoding='utf-8');records.append({'command':[str(x) for x in cmd],'exit':p.returncode,'stdout':p.stdout,'stderr':p.stderr})
        if p.returncode:raise RuntimeError(p.stdout+'\n'+p.stderr)
    try:
        run([cc,*flags,'-MMD','-MF',out/'resource.d','-c',HERE/'resource_probe.cpp','-o',out/'resource.o'])
        run([objcopy,'--dump-section','.lab_probe_sizes='+str(out/'sizes.dat'),out/'resource.o'])
        resources=dict(zip(FIELDS,struct.unpack('<'+'I'*len(FIELDS),(out/'sizes.dat').read_bytes())))
        data=(out/'resource.o').read_bytes();assert data[:4]==b'\x7fELF' and struct.unpack_from('<H',data,16)[0]==1
        for token in (out/'resource.d').read_text().replace('\\\n',' ').split(': ',1)[1].replace('\\ ','\x00').split():
            p=Path(token.replace('\x00',' ')).resolve();deps[str(p)]=sha(p)
        outcome='PASS';print(json.dumps(resources,indent=2))
    finally:
        (out/'commands.jsonl').write_text(''.join(json.dumps(x)+'\n' for x in records))
        (out/'results.json').write_text(json.dumps({'outcome':outcome,'scope':'classic-LX6 ET_REL type accounting only; RTOS-owned TCB/stack/deferred cleanup and runtime admission unmeasured','resources':resources,'compiler_sha256':sha(cc),'compiler_dependency_sha256':deps,'script_sha256':sha(Path(__file__)),'artifact_sha256':{p.name:sha(p) for p in out.iterdir() if p.is_file()}},indent=2)+'\n')
if __name__=='__main__':main()
