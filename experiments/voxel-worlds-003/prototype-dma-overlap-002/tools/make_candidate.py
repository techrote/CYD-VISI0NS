"""Build a reviewable, opt-in candidate without changing shared source files."""
from pathlib import Path
import difflib
import hashlib
import json

LAB = Path(__file__).resolve().parents[1]
REPO = LAB.parents[2]
OUT = LAB / "candidate"
sources = {}

def read(name):
    text = (REPO / name).read_text(encoding="utf-8")
    sources[name] = text
    return text

def replace(text, old, new):
    assert text.count(old) == 1, f"expected exactly one source pattern: {old[:100]}"
    return text.replace(old, new)

header = read("include/visions/display/pipeline.h")
header = replace(header, "  virtual bool submit(Rect rect, uint16_t* pixels) = 0;", """  // Optional conversion of a free peer buffer before the preceding DMA drains.
  // Must not mutate any overlapping outstanding borrow or issue display work.
  // prepare() does not borrow the buffer; endFrame() discards prepared state.
  virtual bool prepare(Rect, uint16_t*) { return true; }
  virtual bool submit(Rect rect, uint16_t* pixels) = 0;""")
header = replace(header, "  unsigned tile_height = 16;", """  unsigned tile_height = 16;
#if defined(VISIONS_PREPARE_BEFORE_WAIT) && VISIONS_PREPARE_BEFORE_WAIT
  bool prepare_before_wait = true;
#else
  bool prepare_before_wait = false;
#endif""")
header = replace(header, "  uint64_t submit_us = 0;      // includes byte-order conversion in target sink.", """  uint64_t prepare_us = 0;     // CPU conversion before prior DMA drain; may overlap it.
  uint64_t submit_us = 0;      // legacy conversion, or prepared DMA submission.""")
pipeline = read("src/display/pipeline.cpp")
pipeline = replace(pipeline, """    if (changed) {
      // Rendering above overlapped the previous DMA.""", """    if (changed) {
      if (config_.prepare_before_wait) {
        // Cache comparison/copy and composition remain in native byte order.
        // Only this free peer is converted while DMA owns the other buffer.
        const uint64_t p = clock.now();
        const bool prepared = sink.prepare(rect, pixels);
        stats.prepare_us += elapsed(p, clock);
        if (!prepared) return false;
      }
      // Rendering above overlapped the previous DMA.""")
espheader = read("include/visions/display/esp32.h")
espheader = espheader.replace("  bool submit(Rect rect, uint16_t* pixels) override;", "  bool prepare(Rect rect, uint16_t* pixels) override;\n  bool submit(Rect rect, uint16_t* pixels) override;")
assert espheader.count("bool prepare(Rect rect") == 2
espheader = espheader.replace("  bool pending_ = false;", """  bool pending_ = false;
  uint16_t* pending_pixels_ = nullptr;
  size_t pending_count_ = 0;
  uint16_t* prepared_pixels_ = nullptr;
  Rect prepared_rect_;""")
esp = read("src/display/esp32.cpp")
esp = replace(esp, "namespace visions::display {", """namespace visions::display {
namespace {
bool sameRect(Rect a, Rect b) {
  return a.x==b.x && a.y==b.y && a.width==b.width && a.height==b.height;
}
bool borrowedOverlap(const uint16_t* a, size_t na, const uint16_t* b, size_t nb) {
  if (!a || !b) return false;
  const uintptr_t aa=reinterpret_cast<uintptr_t>(a), bb=reinterpret_cast<uintptr_t>(b);
  return aa<=bb ? bb-aa<na*sizeof(uint16_t) : aa-bb<nb*sizeof(uint16_t);
}
}
""")
prep = """
bool CLASS::prepare(Rect rect, uint16_t* pixels) {
  const Rect valid=clipped(rect);
  const size_t count=static_cast<size_t>(rect.width>0 ? rect.width : 0)*(rect.height>0 ? rect.height : 0);
  if (!active_ || prepared_pixels_ || !pixels || (reinterpret_cast<uintptr_t>(pixels)&3u) ||
      !lgfx::heap_capable_dma(pixels) || !sameRect(valid,rect) || !count ||
      borrowedOverlap(pixels,count,pending_pixels_,pending_count_)) return false;
STREAM_CHECK
  swapRgb565Scalar(pixels,count);
  prepared_pixels_=pixels; prepared_rect_=rect;
  return true;
}
"""
esp = replace(esp, "bool LovyanSink::submit", prep.replace("CLASS", "LovyanSink").replace("STREAM_CHECK", "")+"\nbool LovyanSink::submit")
esp = replace(esp, "bool LovyanStreamSink::submit", prep.replace("CLASS", "LovyanStreamSink").replace("STREAM_CHECK", "  if (rect.x!=0 || rect.width!=kWidth || rect.y!=next_y_) return false;")+"\nbool LovyanStreamSink::submit")
esp = replace(esp, """  // Native RGB565 -> SPI byte order. Ownership is already transferred to this
  // adapter; the pipeline will render into the other buffer during DMA.
  swapRgb565Scalar(pixels,count);""", """  if (prepared_pixels_ && (prepared_pixels_!=pixels || !sameRect(prepared_rect_,rect))) return false;
  if (!prepared_pixels_) swapRgb565Scalar(pixels,count);
  prepared_pixels_=nullptr;
  pending_pixels_=pixels; pending_count_=count;""")
esp = replace(esp, """  swapRgb565Scalar(pixels,count);
  lcd_.writePixelsDMA""", """  if (prepared_pixels_ && (prepared_pixels_!=pixels || !sameRect(prepared_rect_,rect))) return false;
  if (!prepared_pixels_) swapRgb565Scalar(pixels,count);
  prepared_pixels_=nullptr;
  pending_pixels_=pixels; pending_count_=count;
  lcd_.writePixelsDMA""")
esp = esp.replace("if (pending_) { lcd_.waitDMA(); pending_ = false; }", "if (pending_) { lcd_.waitDMA(); pending_ = false; pending_pixels_=nullptr; pending_count_=0; }")
esp = esp.replace("  wait();\n  if (active_)", "  wait();\n  prepared_pixels_=nullptr;\n  if (active_)")
main = read("src/platform/esp32/main.cpp")
main = replace(main, "  uint32_t generated_pixels,transmitted_pixels,submissions,skipped_tiles;", "  uint32_t generated_pixels,transmitted_pixels,submissions,skipped_tiles,prepare;")
main = replace(main, '\\"submissions\\":%u,\\"skipped_tiles\\":%u}', '\\"submissions\\":%u,\\"skipped_tiles\\":%u,\\"prepare_us\\":%u}')
main = replace(main, "s.generated_pixels,s.transmitted_pixels,s.submissions,s.skipped_tiles))", "s.generated_pixels,s.transmitted_pixels,s.submissions,s.skipped_tiles,s.prepare))")
main = replace(main, "last_stats.generated_pixels,last_stats.transmitted_pixels,last_stats.submissions,last_stats.skipped_tiles};", "last_stats.generated_pixels,last_stats.transmitted_pixels,last_stats.submissions,last_stats.skipped_tiles,static_cast<uint32_t>(last_stats.prepare_us)};")
main = replace(main, '\\"cap_fps\\":%u}",', '\\"cap_fps\\":%u,\\"prepare_before_wait\\":%s}",')
main = replace(main, 'damage_enabled?"true":"false",cap_fps);', 'damage_enabled?"true":"false",cap_fps,pipeline.config().prepare_before_wait?"true":"false");')
modified = dict(zip(sources, [header,pipeline,espheader,esp,main]))
patch = []
for name, text in modified.items():
    target = OUT / name
    target.parent.mkdir(parents=True,exist_ok=True)
    target.write_text(text,encoding="utf-8",newline="\n")
    patch.extend(difflib.unified_diff(sources[name].splitlines(True),text.splitlines(True),fromfile="a/"+name,tofile="b/"+name))
(LAB / "prepare-before-wait.patch").write_text("".join(patch),encoding="utf-8",newline="\n")
(LAB / "evidence" / "candidate-inputs.json").write_text(json.dumps({"base_inputs_sha256":{n:hashlib.sha256((REPO/n).read_bytes()).hexdigest() for n in sources},"generated_inputs_sha256":{n:hashlib.sha256((OUT/n).read_bytes()).hexdigest() for n in modified}},indent=2)+"\n",encoding="utf-8")
print("generated candidate and patch; shared source unchanged")
