#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
Scene* makeAmber003Reference();
Scene* makeAmber003(unsigned variant); // 0 cache, 1 cache+math, 2 cache+math+worker
Scene* makeAmber003Cache();
Scene* makeAmber003Math();
Scene* makeAmber003Worker();
struct Amber003Resources {
  size_t arena_bytes=0,object_bytes=0,projection_job_bytes=0,sky_cache_bytes=0;
  bool worker_capable=false,observational_counts_disabled=false;
};
#if !defined(ARDUINO)
bool readAmber003Resources(const Scene*,Amber003Resources&);
#endif
size_t amber003ReferenceObjectBytes();
}}
