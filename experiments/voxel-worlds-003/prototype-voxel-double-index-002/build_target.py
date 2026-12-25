"""Classic LX6 ET_REL object probe only; never creates or uploads firmware."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess

HERE=Path(__file__).resolve().parent
FIELDS=('engine_object_bytes','impl_control_bytes','slot_snapshot_job_bytes','frame_context_bytes',
 'copied_four_context_bytes','palette_bytes','mutex_bytes','condition_bytes','worker_bytes',
 'map_front_span_bytes','back_span_bytes','producer_stack_request_bytes','static_tcb_api_bytes',
 'waiter_slots','producer_core','display_owner_core','producer_priority','tick_hz',
 'static_allocation_enabled','static_semaphore_bytes','semaphore_handle_bytes','stats_bytes',
 'impl_alignment','slot_alignment','frame_context_alignment')
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--packages',type=Path,default=Path.home()/'.platformio/packages')
    args=p.parse_args();args.output=args.output.resolve();args.output.mkdir(parents=True,exist_ok=False)
    cfg=json.loads((HERE/'target-probe/config.json').read_text());packages=args.packages.resolve()
    framework=packages/cfg['framework_package'];sdk=framework/'tools/sdk/esp32'
    tool=packages/cfg['toolchain_package']/'bin';prefix=tool/'xtensa-esp32-elf-'
    compiler=Path(str(prefix)+'g++.exe');nm=Path(str(prefix)+'nm.exe');size=Path(str(prefix)+'size.exe')
    objcopy=Path(str(prefix)+'objcopy.exe');objdump=Path(str(prefix)+'objdump.exe')
    include=[HERE/'frozen/include',HERE,sdk/'qio_qspi/include']
    include+=sorted(d for d in (sdk/'include').rglob('*') if d.is_dir() and d.name in ('include','platform_include','esp32'))
    for name in ('FreeRTOSConfig.h','portmacro.h'):
        for header in (sdk/'include').rglob(name):include.extend((header.parent,header.parent.parent))
    include=list(dict.fromkeys(include))
    flags=['-std=gnu++17','-O3','-mlongcalls','-mtext-section-literals','-fno-exceptions','-fno-rtti',
        '-fno-lto','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-ffunction-sections','-fdata-sections',
        '-DARDUINO=10819','-DARDUINO_ARCH_ESP32=1','-DESP32=1','-DESP_PLATFORM=1','-DDOUBLE_INDEX_FREERTOS=1']
    flags += [arg for directory in include for arg in ('-I',str(directory))]
    local={str(path.resolve()):sha(path) for path in HERE.rglob('*') if path.is_file() and
        not any(part in ('build','evidence','__pycache__') for part in path.relative_to(HERE).parts) and
        (path.suffix in ('.h','.cpp','.inc','.py','.json') or path.name=='CMakeLists.txt')}
    dependency_hashes={};logs=[];outcome='FAIL';resources={}
    def run(command):
        result=subprocess.run([str(a) for a in command],capture_output=True,text=True,encoding='utf-8')
        logs.append(dict(command=[str(a) for a in command],exit=result.returncode,stdout=result.stdout,stderr=result.stderr))
        if result.returncode:raise RuntimeError(result.stdout+'\n'+result.stderr)
        return result.stdout
    try:
        version=run([compiler,'--version'])
        objects=[]
        for source,name in ((HERE/'target-probe/probe.cpp','probe.o'),(HERE/'frozen/pipeline.cpp','pipeline.o'),(HERE/'frozen/sine.cpp','sine.o')):
            output=args.output/name;dep=args.output/(name+'.d')
            run([compiler,*flags,'-MMD','-MF',dep,'-c',source,'-o',output]);objects.append(output)
            text=dep.read_text(encoding='utf-8').replace('\\\n',' ')
            body=text.split(': ',1)[1].replace('\\ ','\x00')
            for token in body.split():
                path=Path(token.replace('\x00',' ')).resolve()
                if not path.is_file():raise ValueError('unresolved compiler dependency: '+str(path))
                dependency_hashes[str(path)]=sha(path)
        linked=args.output/'combined-probe.o';run([compiler,'-nostdlib','-r',*objects,'-o',linked])
        data=linked.read_bytes()
        assert data[:4]==b'\x7fELF' and struct.unpack_from('<H',data,16)[0]==1 and struct.unpack_from('<I',data,24)[0]==0,'not noninstallable ET_REL'
        run([objcopy,'--dump-section','.lab_sizes='+str(args.output/'sizes.dat'),linked])
        values=struct.unpack('<'+'I'*len(FIELDS),(args.output/'sizes.dat').read_bytes());resources=dict(zip(FIELDS,values))
        symbols=run([nm,'--defined-only','--demangle',linked]);undefined=run([nm,'--undefined-only',linked])
        (args.output/'symbols.txt').write_text(symbols,encoding='utf-8');(args.output/'undefined.txt').write_text(undefined,encoding='utf-8')
        required=['Engine::'+name+'(' for name in ('beginSplit','submit','waitReady','promote','present','cancel','drain','reset','stop')]
        required+=['Engine::Impl::loop(','platform::Worker::start(','platform::Worker::join(','platform::Worker::trampoline(']
        for name in required:assert name in symbols,'method not retained: '+name
        for name in ('xTaskCreatePinnedToCore','vTaskDelete','vTaskDelay','uxTaskGetStackHighWaterMark',
            'xQueueCreateMutexStatic','xQueueGenericCreateStatic','xQueueSemaphoreTake','xQueueGenericSend','vQueueDelete','heap_caps_aligned_alloc','heap_caps_free'):
            assert name in undefined,'real target API not retained: '+name
        assert 'pthread' not in undefined and 'thread_start' not in undefined,'host threading leaked into target'
        (args.output/'disassembly.txt').write_text(run([objdump,'-dr','--demangle',linked]),encoding='utf-8')
        object_sizes=run([size,*objects,linked]);(args.output/'sizes.txt').write_text(object_sizes,encoding='utf-8')
        assert resources['producer_stack_request_bytes']==8192 and resources['producer_core']==0 and resources['display_owner_core']==1
        assert resources['map_front_span_bytes']==101376 and resources['back_span_bytes']==76800
        for name,value in {**local,**dependency_hashes}.items():assert sha(Path(name))==value,'source/header changed during target probe: '+name
        outcome='PASS';print(json.dumps(resources,indent=2));print('PASS: actual classic-LX6 methods and FreeRTOS calls retained; ET_REL only, no board or allocation/FPS result')
    finally:
        (args.output/'commands.jsonl').write_text(''.join(json.dumps(row)+'\n' for row in logs),encoding='utf-8')
        inputs=[HERE/'target-probe/config.json',HERE/'target-probe/probe.cpp',HERE/'double_index.cpp',HERE/'double_index.h',HERE/'platform_freertos.h',HERE/'platform.h',sdk/'qio_qspi/include/sdkconfig.h']
        (args.output/'results.json').write_text(json.dumps(dict(outcome=outcome,
            scope='NONINSTALLABLE CLASSIC-LX6 RELOCATABLE RETENTION/RESOURCE PROBE; no RTOS execution, heap admission or physical performance result',
            resources=resources,inputs_sha256={str(path):sha(path) for path in inputs},local_specimen_sha256=local,
            compiler_dependency_sha256=dependency_hashes,compiler_executable_sha256=sha(compiler),
            package_metadata={name:dict(sha256=sha(packages/name/'package.json'),data=json.loads((packages/name/'package.json').read_text())) for name in (cfg['framework_package'],cfg['toolchain_package'])},
            nominal_extra_heap_bytes=(resources.get('impl_control_bytes',0)+76800+8192+resources.get('static_tcb_api_bytes',0)) if resources else None,
            allocation_note='Nominal arithmetic excludes allocator overhead/fragmentation. StaticTask_t is API control storage size; RTOS-owned task reclamation may be deferred. No allocation was exercised.',
            artifact_sha256={path.name:sha(path) for path in args.output.iterdir() if path.is_file()}),indent=2)+'\n',encoding='utf-8')
if __name__=='__main__':main()
