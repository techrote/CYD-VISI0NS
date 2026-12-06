from pathlib import Path
import subprocess,json,hashlib,struct
root=Path(r"C:/cyd-diviner/CYD-VISI0NS-pr-review-a")
out=Path(__file__).parent/"evidence"/"target-objects-001";out.mkdir(parents=True,exist_ok=True)
bin=Path(r"C:/Users/_/.platformio/packages/toolchain-xtensa-esp32/bin")
cc=bin/"xtensa-esp32-elf-g++.exe";objcopy=bin/"xtensa-esp32-elf-objcopy.exe";size=bin/"xtensa-esp32-elf-size.exe";nm=bin/"xtensa-esp32-elf-nm.exe"
results=[]
for pr,family,cls in [(28,"atlas","Atlas"),(30,"strata","Strata"),(31,"volume","Volume")]:
 src=root/f"pr-{pr}-head";source=src/f"src/population/{family}_voxel.cpp"
 wrapper=out/f"{family}_probe.cpp"
 wrapper.write_text('#include "'+source.as_posix()+'"\nextern "C" __attribute__((used,section(".review_resources"))) const unsigned review_resources[] = {sizeof(visions::population::'+cls+'),alignof(visions::population::'+cls+'),sizeof(visions::FrameContext),101376};\n',encoding="utf-8")
 obj=out/f"{family}.o";argv=[str(cc),"-std=gnu++17","-O3","-fno-exceptions","-fno-rtti","-fstack-usage","-MD","-DARDUINO=10819","-I",str(src/"include"),"-c",str(wrapper),"-o",str(obj)]
 r=subprocess.run(argv,text=True,capture_output=True);(out/f"{family}-compile.log").write_text(r.stdout+r.stderr,encoding="utf-8")
 if r.returncode: raise RuntimeError(r.stderr)
 for tool,args,suffix in [(size,["-A",str(obj)],"size"),(nm,["-C",str(obj)],"symbols")]:
  z=subprocess.run([str(tool),*args],text=True,capture_output=True,check=True);(out/f"{family}-{suffix}.txt").write_text(z.stdout,encoding="utf-8")
 resource=out/f"{family}-resources.bin";subprocess.run([str(objcopy),"--dump-section",f".review_resources={resource}",str(obj)],check=True)
 values=struct.unpack('<4I',resource.read_bytes())
 results.append(dict(pr=pr,family=family,argv=argv,source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),object_sha256=hashlib.sha256(obj.read_bytes()).hexdigest(),object_bytes=values[0],object_alignment=values[1],frame_context_bytes=values[2],arena_bytes=values[3]))
 print(family,values)
(out/"receipt.json").write_text(json.dumps(dict(scope="Classic ESP32 GCC8.4 exact-head O3 translation-unit/ET_REL proof only; no full app link or hardware execution",compiler_sha256=hashlib.sha256(cc.read_bytes()).hexdigest(),compiler_version=subprocess.check_output([str(cc),"--version"],text=True),results=results),indent=2)+"\n",encoding="utf-8")
