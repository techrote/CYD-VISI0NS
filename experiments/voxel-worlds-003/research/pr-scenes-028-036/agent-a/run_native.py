import argparse,subprocess,pathlib,json,hashlib,time
p=argparse.ArgumentParser();p.add_argument("--pr",type=int,required=True);a=p.parse_args()
root=pathlib.Path(r"C:/cyd-diviner/CYD-VISI0NS-pr-review-a");out=pathlib.Path(__file__).parent/"evidence";out.mkdir(exist_ok=True)
cm=pathlib.Path(r"C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin")
build=root/f"build-pr-{a.pr}-001"
targets=["visions","visions_tests","command_tests","population_tests",{28:"atlas_voxel_tests",30:"strata_voxel_tests",31:"volume_voxel_tests"}[a.pr]]
commands=[[str(cm/"cmake.exe"),"--build",str(build),"--config","Release","--target",*targets,"--parallel","2"],[str(cm/"ctest.exe"),"--test-dir",str(build),"-C","Release","--output-on-failure","-R",{28:"^(atlas_voxel_qualification|population_qualification|app_qualification|command_protocol)$",30:"^(strata_voxel_qualification|population_qualification|app_qualification|command_protocol)$",31:"^(volume_voxel_qualification|population_qualification|app_qualification|command_protocol)$"}[a.pr]]]
records=[]
for i,cmd in enumerate(commands):
 start=time.time();r=subprocess.run(cmd,capture_output=True,text=True);log=out/f"pr-{a.pr}-native-001-{i}.log";log.write_text(r.stdout+r.stderr,encoding="utf-8")
 records.append(dict(argv=cmd,exit_code=r.returncode,seconds=time.time()-start,log=log.name,sha256=hashlib.sha256(log.read_bytes()).hexdigest()))
 print(a.pr,i,r.returncode,round(time.time()-start,2),flush=True)
 if r.returncode: break
(out/f"pr-{a.pr}-native-001.json").write_text(json.dumps(records,indent=2)+"\n",encoding="utf-8")
raise SystemExit(records[-1]["exit_code"])
