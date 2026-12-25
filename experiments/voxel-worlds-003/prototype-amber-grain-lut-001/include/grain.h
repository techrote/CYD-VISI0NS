#pragma once
#include "visions/scene.h"
#include <cstddef>
#include <cstdint>

namespace visions::grain {
enum class Mode:unsigned {Direct=0,Lut16=1,Lut32=2,Lut64=3,Masks=4};
inline const char* modeName(Mode mode) {
  switch(mode){case Mode::Direct:return "direct-control";case Mode::Lut16:return "lut16";
    case Mode::Lut32:return "lut32";case Mode::Lut64:return "lut64";case Mode::Masks:return "masks";}
  return "invalid";
}
// Same original math/worker kernel, independently selectable selector strategy.
Scene* make(Mode,bool worker=false);
Scene* reference(bool worker=false);
struct Resources {
  size_t arena_bytes=0,object_bytes=0,projection_job_bytes=0;
  size_t maximum_local_color_lut_bytes=32,local_modifier_mask_bytes=8;
  Mode mode=Mode::Direct;
  bool worker_capable=false;
};
#if !defined(ARDUINO)
bool resources(const Scene*,Resources&);
#endif

#if defined(GRAIN_WORK_AUDIT)
// Host-only diagnostic executable admits serial factories only. Counts are
// source work, never target cycles; normal/target builds contain no counters.
struct Work {
  uint64_t spans=0,ordinary_pixels=0,rim_pixels=0,lut_spans=0,lut_build_entries=0;
  uint64_t lut_reads=0,mask_spans=0,mask_rotations=0,mask_pixel_reads=0;
  uint64_t direct_ordinary_predicates=0,rim_predicates=0;
  uint64_t ordinary_span_histogram[241]{};
};
extern thread_local Work* currentWork;
inline void recordSpan(unsigned rows,bool use_lut,bool use_masks) {
  if(!currentWork)return;
  Work& w=*currentWork;++w.spans;w.ordinary_pixels+=rows;++w.rim_pixels;
  ++w.ordinary_span_histogram[rows];w.rim_predicates+=2;
  if(use_lut){++w.lut_spans;w.lut_build_entries+=32;w.lut_reads+=rows;}
  else if(use_masks){++w.mask_spans;w.mask_rotations+=2;w.mask_pixel_reads+=2u*rows;}
  else w.direct_ordinary_predicates+=2u*rows;
}
#endif
} // namespace visions::grain
