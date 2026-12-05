"""Generate exact-output batching candidate; never change shared source."""
from pathlib import Path
import difflib
import hashlib
import importlib.util
import json
import subprocess
LAB = Path(__file__).resolve().parents[1]
ROOT = LAB.parents[2]
OUT = LAB / "candidate"
spec = importlib.util.spec_from_file_location("source_tree_fingerprint", ROOT / "tools/source_tree_fingerprint.py")
fingerprint = importlib.util.module_from_spec(spec); spec.loader.exec_module(fingerprint)
base_fingerprint = fingerprint.source_tree_sha256(ROOT)
base, changed = {}, {}
def read(path):
    text = (ROOT / path).read_text(encoding="utf8")
    base[path] = text
    return text
def replace(text, old, new):
    assert text.count(old) == 1, old[:120]
    return text.replace(old, new)
def write(path, text):
    changed[path] = text
    dest = OUT / path
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_text(text, encoding="utf8", newline="\n")
path = "include/visions/scene.h"
write(path, replace(read(path), "  virtual void update(const FrameContext& frame) = 0;", """  virtual void update(const FrameContext& frame) = 0;
  // Synchronous fixed-step group: preserve every supplied simulation context.
  // Overrides may skip intermediate cache reprojection when simulation never
  // reads it. No render/state/input observation may occur inside the group.
  virtual void updateBatch(const FrameContext* frames,unsigned count) {
    for(unsigned i=0;i<count;++i) update(frames[i]);
  }"""))
path = "include/visions/app.h"
write(path, replace(read(path), "  void step();", "  void step();\n  unsigned stepBatch(unsigned count); // 0..4 fixed steps; invalid counts do not advance."))
path = "src/app/app.cpp"
write(path, replace(read(path), "void App::setParameters(float x,float y) {", """unsigned App::stepBatch(unsigned count) {
  if(!scene_ || paused_ || !count || count>4u) return 0;
  FrameContext frames[4];
  for(unsigned i=0;i<count;++i) {
    const uint32_t step=frame_+i;
    frames[i].frame=step;
    frames[i].time_ms=static_cast<uint32_t>((static_cast<uint64_t>(step)*1000u)/60u);
    frames[i].dt=1.0f/60.0f;frames[i].params=params_;
    frames[i].horizon_row=horizon_row_;frames[i].compute=compute_;
  }
  if(count)scene_->updateBatch(frames,count);
  frame_+=count;
  return count;
}
void App::setParameters(float x,float y) {"""))
path = "src/population/stormglass_lmn/named_scene.h"
write(path, replace(read(path), "  void update(const FrameContext& frame) override { inner_->update(frame); }", """  void update(const FrameContext& frame) override { inner_->update(frame); }
  void updateBatch(const FrameContext* frames,unsigned count) override { inner_->updateBatch(frames,count); }"""))
for letter, variable, tail, method in (
    ("l", "f", "    resetStats();\n    buildSky();\n    project(f.compute);", "  void project(ComputeExecutor* compute) {"),
    ("m", "f", "    project(f.params.y);", "  void project(float altitude) {"),
    ("n", "frame", "    project(frame.params.y, frame.horizon_row, frame.compute);", "  void project(float altitude, int16_t horizon_row, ComputeExecutor* compute) {")):
    path = f"src/population/stormglass_lmn/v2{letter}.inc"
    text = read(path)
    start = text.index("  void update(const FrameContext&")
    end = text.index("\n  }", start) + len("\n  }")
    original = text[start:end]
    body = original[original.index("{") + 1:-1]
    assert body.count(tail) == 1
    advance = body.replace(tail, "").strip("\n")
    override = "\n\n  void updateBatch(const FrameContext* frames,unsigned count) override {\n    if(!count)return;\n    for(unsigned i=0;i<count;++i) {\n      const auto& " + variable + "=frames[i];\n" + "\n".join("  " + line for line in advance.splitlines()) + "\n    }\n    const auto& " + variable + "=frames[count-1];\n" + tail + "\n  }"
    text = text[:end] + override + text[end:]
    symbol = f"gBatchProjectionCalls{letter.upper()}"
    namespace = "namespace visions { namespace population {"
    text = replace(text, namespace, namespace + f"\n#if defined(VISIONS_BATCH_INSTRUMENT)\nextern uint64_t {symbol};\n#endif")
    text = replace(text, method, method + f"\n#if defined(VISIONS_BATCH_INSTRUMENT)\n    ++{symbol};\n#endif")
    write(path, text)
path = "src/platform/esp32/main.cpp"
write(path, replace(read(path), "    while(accumulator_us>=16667&&steps<4){app->step();accumulator_us-=16667;++steps;}", """#if defined(VISIONS_VOXEL_UPDATE_BATCH) && VISIONS_VOXEL_UPDATE_BATCH
    while(accumulator_us>=16667&&steps<4){accumulator_us-=16667;++steps;}
    app->stepBatch(steps);
#else
    while(accumulator_us>=16667&&steps<4){app->step();accumulator_us-=16667;++steps;}
#endif"""))
for file in ("stormglass_lmn_l.cpp", "stormglass_lmn_m.cpp", "stormglass_lmn_n.cpp",
             "stormglass_lmn.h", "stormglass_lmn/stormglass_v2l.h", "stormglass_lmn/stormglass_v2m.h"):
    name = "src/population/" + file
    dest = OUT / name; dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_text(read(name), encoding="utf8", newline="\n")
patch = "".join("".join(difflib.unified_diff(base[p].splitlines(True), t.splitlines(True),
    fromfile="a/" + p, tofile="b/" + p)) for p,t in changed.items())
(LAB / "update-batch.patch").write_text(patch, encoding="utf8", newline="\n")
hash_text = lambda value: hashlib.sha256(value.encode()).hexdigest()
(LAB / "evidence/candidate-inputs.json").write_text(json.dumps({
    "base_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
    "base_firmware_source_tree_sha256": base_fingerprint,
    "base_firmware_source_dirty": fingerprint.source_tree_dirty(ROOT),
    "base_normalized_lf_sha256": {p: hash_text(t) for p,t in base.items()},
    "candidate_normalized_lf_sha256": {p: hash_text(t) for p,t in changed.items()}}, indent=2) + "\n", encoding="utf8")
print(f"generated {len(changed)} modified inputs and patch; shared source unchanged")
