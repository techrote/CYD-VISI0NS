"""Generate a separate same-image live-control candidate; preserve base patch."""
from pathlib import Path
import difflib
import hashlib
import json
import runpy

LAB=Path(__file__).resolve().parents[1]
REPO=LAB.parents[2]
OUT=LAB/"runtime-candidate"
base=runpy.run_path(str(LAB/"tools/make_candidate.py"))
sources=dict(base["sources"])
modified=dict(base["modified"])
replace=base["replace"]

def read(name):
    text=(REPO/name).read_text(encoding="utf-8")
    sources[name]=text
    return text

command_h=read("include/visions/command.h")
command_h=replace(command_h,"Transport, Compute, Model, Horizon\n","Transport, Compute, Model, Horizon, Prepare\n")
command_cpp=read("src/app/command.cpp")
command_cpp=replace(command_cpp,'{"pause",CommandKind::Pause,0,1},{"damage",CommandKind::Damage,0,1}',
                    '{"pause",CommandKind::Pause,0,1},{"damage",CommandKind::Damage,0,1},\n  {"prepare",CommandKind::Prepare,0,1}')
modified["include/visions/command.h"]=command_h
modified["src/app/command.cpp"]=command_cpp
main=modified["src/platform/esp32/main.cpp"]
main=replace(main,"display::Config config;config.mode=damage?", "display::Config config=pipeline.config();config.mode=damage?")
main=replace(main, '\\"damage\\":%s,\\"cap_fps\\":%u,\\"touch_ready\\":%s,', '\\"damage\\":%s,\\"cap_fps\\":%u,\\"prepare_before_wait\\":%s,\\"touch_ready\\":%s,')
main=replace(main, 'damage_enabled?"true":"false",cap_fps,touch_ready?"true":"false",', 'damage_enabled?"true":"false",cap_fps,pipeline.config().prepare_before_wait?"true":"false",touch_ready?"true":"false",')
assert main.count("pipeline 1/4/8/16 | parallel")==2
main=main.replace("pipeline 1/4/8/16 | parallel", "pipeline 1/4/8/16 | prepare 0/1 | parallel")
main=replace(main,"    case CommandKind::Cap:cap_fps=value;break;", """    case CommandKind::Cap:cap_fps=value;break;
    case CommandKind::Prepare: {
      // The benchmark gate above rejects this command while a cohort is active.
      // Configuration changes occur between fully drained frames.
      auto config=pipeline.config();config.prepare_before_wait=value!=0;
      if(!pipeline.configure(config,strips[0],strips[1],kWidth*kMaxRows)){
        telemetry.line("{\\"type\\":\\"error\\",\\"request_id\\":%u,\\"message\\":\\"prepare configuration rejected\\"}",request_id);return;
      }
      invalidateDisplay();break;
    }""")
modified["src/platform/esp32/main.cpp"]=main

commands=read("tests/command_tests.cpp")
commands=replace(commands,'"status","stop","reset",','"prepare 0","prepare 1","@19 prepare 1","status","stop","reset",')
commands=replace(commands,'"cap 61","pipeline 2",','"prepare","prepare 2","prepare -1","prepare +1","prepare 1x","prepare 1 extra","prepare 4294967296","cap 61","pipeline 2",')
modified["tests/command_tests.cpp"]=commands
capacity=read("tests/display/check_telemetry_capacity.py")
capacity=replace(capacity,'"parallel", "compute", "damage", "touch_ready",', '"parallel", "compute", "damage", "prepare_before_wait", "touch_ready",')
capacity=replace(capacity,"r'^\\s*\\{", "r'^\\s*,?\\{")
capacity=replace(capacity, '"build_identity": "VISIONS_BUILD:" + "a" * 40 + ":clean",',
                 '"build_identity": "VISIONS_BUILD:" + "a" * 40 + ":clean:" + "b" * 64,')
modified["tests/display/check_telemetry_capacity.py"]=capacity

firmware=read("tests/firmware/test_main.cpp")
firmware=replace(firmware,'  CHECK(field(begin,"model")==model_before);', '  CHECK(field(begin,"model")==model_before);\n  CHECK(field(begin,"prepare_before_wait")== (pipeline.config().prepare_before_wait?"true":"false"));')
live_tests=r'''
void checkPrepareControls(){
  CHECK(!pipeline.config().prepare_before_wait); // Live A/B defaults off.
  CHECK(field(record(issue("status"),"status"),"prepare_before_wait")=="false");
  const auto generation=app->generation();
  for(const char* bad:{"prepare","prepare 2","prepare -1","prepare 1 extra"}) {
    CHECK(countType(issue(bad),"error")==1);CHECK(!pipeline.config().prepare_before_wait);
  }
  CHECK(app->generation()==generation);
  configure("prepare 1");CHECK(pipeline.config().prepare_before_wait);
  CHECK(field(record(issue("status"),"status"),"prepare_before_wait")=="true");
  for(const char* control:{"pipeline 4","pipeline 16","damage 1","damage 0","transport stream","transport window","pipeline 8"}) {
    configure(control);CHECK(pipeline.config().prepare_before_wait);
  }
  configure("scene gate");configure("preset 0");configure("palette 2");
  configure("params 0.5 0.5");configure("hud 0");configure("cap 0");configure("pause 0");
  configure("prepare 0");const Window legacy=runWindow(4);
  configure("prepare 1");const Window prepared=runWindow(4);
  CHECK(legacy.state_hash==prepared.state_hash&&legacy.frame_hash==prepared.frame_hash);
  CHECK(legacy.transmitted==prepared.transmitted&&prepared.transmitted==4u*320u*240u);
  for(unsigned phase=0;phase<3;++phase) {
    const auto begins=issue("bench 3");CHECK(field(record(begins,"bench_begin"),"prepare_before_wait")=="true");
    const unsigned turns=phase==0?5u:phase==1?31u:33u;
    for(unsigned n=0;n<turns;++n)tick();
    CHECK(bench==(phase==0?BenchState::Warmup:phase==1?BenchState::Collect:BenchState::Dump));
    const auto before=bench_external_commands;
    const auto denied=issue("prepare 0");
    CHECK(countType(denied,"busy")==1&&field(record(denied,"busy"),"request_id")==std::to_string(next_request));
    CHECK(pipeline.config().prepare_before_wait&&bench_external_commands==before+1);
    CHECK(countType(issue("stop"),"stopped")==1);CHECK(bench==BenchState::Idle&&pipeline.config().prepare_before_wait);
  }
  configure("prepare 0");CHECK(!pipeline.config().prepare_before_wait);
  passed_cases.push_back("live prepare parser/status, persistent pipeline mode, exact same-image A/B and warmup/collect/dump command isolation");
}
'''
firmware=replace(firmware,"void checkBenchmarks(){",live_tests+"\nvoid checkBenchmarks(){")
firmware=replace(firmware,"checkBoard();checkCommands();checkBenchmarks();", "checkBoard();checkCommands();checkPrepareControls();checkBenchmarks();")
modified["tests/firmware/test_main.cpp"]=firmware

patch=[]
for name,text in modified.items():
    target=OUT/name;target.parent.mkdir(parents=True,exist_ok=True)
    target.write_text(text,encoding="utf-8",newline="\n")
    patch.extend(difflib.unified_diff(sources[name].splitlines(True),text.splitlines(True),fromfile="a/"+name,tofile="b/"+name))
# main.cpp's adjacent target headers retain their production implementation.
for name in ("board.h","telemetry.h","profiler.h"):
    target=OUT/"src/platform/esp32"/name
    target.write_bytes((REPO/"src/platform/esp32"/name).read_bytes())
(LAB/"prepare-live-control.patch").write_text("".join(patch),encoding="utf-8",newline="\n")
(LAB/"evidence/runtime-candidate-inputs.json").write_text(json.dumps({"base_inputs_sha256":{n:hashlib.sha256((REPO/n).read_bytes()).hexdigest() for n in sources},"generated_inputs_sha256":{n:hashlib.sha256((OUT/n).read_bytes()).hexdigest() for n in modified}},indent=2)+"\n",encoding="utf-8")
print("generated separate runtime candidate and combined opt-in patch; shared source unchanged")
