"""Export one built classic-ESP32 image with exact source/toolchain bindings."""
import argparse,hashlib,json,os,re,shutil,subprocess
from pathlib import Path
from elftools.elf.elffile import ELFFile
ROOT=Path(__file__).resolve().parents[1]
ENVIRONMENTS=('cyd-lab-o2','cyd-lab-o3','cyd-oil-o2','cyd-oil-o3','cyd-renaissance-o2','cyd-renaissance-o3')

def source_identity():
 paths=[ROOT/'platformio.ini',*sorted((ROOT/'src').glob('*')),ROOT/'tools/identity.py']
 digest=hashlib.sha256();files={}
 for path in paths:
  data=path.read_bytes();relative=path.relative_to(ROOT).as_posix()
  digest.update(relative.encode()+b'\0'+data);files[relative]=hashlib.sha256(data).hexdigest()
 return digest.hexdigest(),files

def export(environment,output,core):
 build=ROOT/'.pio/build'/environment
 source_digest,source_files=source_identity()
 elf=build/'firmware.elf'
 if source_digest.encode() not in elf.read_bytes():
  raise ValueError('ELF source digest differs from current inputs; rebuild first')
 with elf.open('rb') as stream:
  sections={section.name:section.data_size for section in ELFFile(stream).iter_sections()}
 packages={}
 for name in ('framework-arduinoespressif32','toolchain-xtensa-esp32','tool-esptoolpy'):
  data=json.loads((core/'packages'/name/'package.json').read_text());packages[name]=data['version']
 if packages['toolchain-xtensa-esp32']!='8.4.0+2021r2-patch5':
  raise ValueError('Unexpected target compiler')
 output.mkdir(parents=True,exist_ok=False);files={}
 for name in ('firmware.bin','firmware.elf','firmware.map','bootloader.bin','partitions.bin'):
  source=build/name;shutil.copy2(source,output/name);raw=source.read_bytes()
  files[name]=dict(bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest())
 # Retain actual Xtensa compiler output for code-size/instruction inspection.
 toolbin=core/'packages/toolchain-xtensa-esp32/bin'
 selected=re.compile(r'oilFlow|OilFlow|valueNoise|NoiseRow|renderCompositeFast|raster<')
 symbols=subprocess.check_output([str(toolbin/'xtensa-esp32-elf-nm'),'-S','--size-sort','-C',str(elf)],text=True)
 assembly=subprocess.check_output([str(toolbin/'xtensa-esp32-elf-objdump'),'-d','-C',str(elf)],text=True)
 fragments=[];keep=False
 for line in assembly.splitlines():
  header=re.match(r'^[0-9a-f]+ <(.+)>:
 receipt=dict(schema=1,repository='https://github.com/techrote/CYD-VISI0NS',
  source_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
  source_digest=source_digest,source_sha256=source_files,environment=environment,
  target='classic ESP32 / ESP32-2432S028R',cpu_mhz=240,lcd_write_hz=40000000,
  psram_required=False,app_offset='0x10000',partition_layout='huge_app.csv',packages=packages,
  library='LovyanGFX@1.2.32',application_optimization='O3' if environment.endswith('o3') else 'O2',
  framework_library_optimization='O2',runtime_md5=hashlib.md5(image).hexdigest(),files=files,
  static_dram_bytes=sections.get('.dram0.data',0)+sections.get('.dram0.bss',0),elf_sections=sections,
  status='target build only; physical NOT-RUN')
 (output/'build-manifest.json').write_text(json.dumps(receipt,indent=2)+'\n');return receipt

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--environment',choices=ENVIRONMENTS,required=True);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--platformio-core',type=Path,default=Path(os.environ.get('PLATFORMIO_CORE_DIR',str(Path.home()/'.platformio'))))
 a=p.parse_args();r=export(a.environment,a.output,a.platformio_core)
 print(json.dumps({k:r[k] for k in ('environment','source_commit','source_digest','static_dram_bytes','status')},indent=2))
if __name__=='__main__':main()
,line)
  if header:keep=bool(selected.search(header.group(1)))
  if keep:fragments.append(line)
 texts={'target-kernel-symbols.txt':'\n'.join(line for line in symbols.splitlines() if selected.search(line))+'\n',
        'target-kernel-disassembly.txt':'\n'.join(fragments)+'\n'}
 for name,text in texts.items():
  path=output/name;path.write_text(text);raw=path.read_bytes()
  files[name]=dict(bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest())
 image=(build/'firmware.bin').read_bytes()
 receipt=dict(schema=1,repository='https://github.com/techrote/CYD-VISI0NS',
  source_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
  source_digest=source_digest,source_sha256=source_files,environment=environment,
  target='classic ESP32 / ESP32-2432S028R',cpu_mhz=240,lcd_write_hz=40000000,
  psram_required=False,app_offset='0x10000',partition_layout='huge_app.csv',packages=packages,
  library='LovyanGFX@1.2.32',application_optimization='O3' if environment.endswith('o3') else 'O2',
  framework_library_optimization='O2',runtime_md5=hashlib.md5(image).hexdigest(),files=files,
  static_dram_bytes=sections.get('.dram0.data',0)+sections.get('.dram0.bss',0),elf_sections=sections,
  status='target build only; physical NOT-RUN')
 (output/'build-manifest.json').write_text(json.dumps(receipt,indent=2)+'\n');return receipt

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--environment',choices=ENVIRONMENTS,required=True);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--platformio-core',type=Path,default=Path(os.environ.get('PLATFORMIO_CORE_DIR',str(Path.home()/'.platformio'))))
 a=p.parse_args();r=export(a.environment,a.output,a.platformio_core)
 print(json.dumps({k:r[k] for k in ('environment','source_commit','source_digest','static_dram_bytes','status')},indent=2))
if __name__=='__main__':main()
