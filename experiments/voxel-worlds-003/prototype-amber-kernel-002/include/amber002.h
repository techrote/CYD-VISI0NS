#pragma once
#include "visions/scene.h"
namespace visions { namespace population {
Scene* makeAmber002(unsigned variant);
#if !defined(ARDUINO)
struct AmberBaseWork { uint32_t projection_visits=0,accepted_spans=0,row_divisions=0,fog_evaluations=0,stepper_spans=0; };
struct AmberCost { uint32_t sky_pixels=0,shaded_pixels=0,span_count=0,row_clamps=0,sky_divisions=0,sky_sine_calls=0,quotient_lut_bytes=0,scene_object_bytes=0; };
bool readAmber002Work(const Scene*,AmberBaseWork&);
bool readAmber002Cost(const Scene*,AmberCost&);
#endif
}}
