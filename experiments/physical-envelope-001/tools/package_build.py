from pathlib import Path
import hashlib,json,zipfile
root=Path('.')
files=[Path('platformio.ini'),*sorted(Path('src').glob('*')),Path('tools/identity.py')]
h=hashlib.sha256()
for p in files: h.update(p.as_posix().encode()+b'\0'+p.read_bytes())
builds=[]
Path('package').mkdir(exist_ok=True)
for env in ['cyd-lab-o2','cyd-lab-o3']:
    b=Path('.pio/build')/env
    image=(b/'firmware.bin').read_bytes()
    builds.append({'environment':env,'firmware_bytes':len(image),'sha256':hashlib.sha256(image).hexdigest(),'md5':hashlib.md5(image).hexdigest()})
    with zipfile.ZipFile(Path('package')/(env+'.zip'),'w',zipfile.ZIP_DEFLATED) as z:
        for name in ['firmware.bin','bootloader.bin','partitions.bin']: z.write(b/name,name)
        z.write(Path('C:/Users/_/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin'),'boot_app0.bin')
        z.writestr('FLASH-OFFSETS.txt','ESP32 4MB DIO 40MHz flash: 0x1000 bootloader.bin; 0x8000 partitions.bin; 0xe000 boot_app0.bin; 0x10000 firmware.bin. COM28 only; manual BOOT/reset required. CPU/LCD writes 240MHz/40MHz.\n')
manifest={'schema':2,'repository':'https://github.com/techrote/CYD-VISI0NS','base_commit':'aaac69c62c14d5f8bf601f9b2dea09ff304b11ad','branch':'lab/visions-physical-envelope-001','source_digest':h.hexdigest(),'digest_inputs':[str(p) for p in files],'builds':builds,'sdk':'Arduino ESP32 2.0.17 / IDF v4.4.7-dirty','toolchain':'Xtensa GCC 8.4.0+2021r2-patch5','platform':'espressif32@7.1.3','library':'LovyanGFX@1.2.32','status':'built; use qualification receipts to establish installed state','optimization':'O2 baseline; O3 application sources with O2 library/framework','source_sha256':{p.as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files}}
Path('evidence/build-manifest.json').write_text(json.dumps(manifest,indent=2))
print(json.dumps(manifest,indent=2))
