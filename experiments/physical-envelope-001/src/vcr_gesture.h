#pragma once
#include <cstdint>
namespace vl { namespace vcr {
enum class Gesture {None,NextVariant,NextPreset};
// Calibration-free release gestures, with unsigned millis rollover handling.
class TouchGesture {
 bool armed_=false,down_=false,releasing_=false;uint32_t down_at_=0,release_at_=0;
public:
 void reset(){armed_=down_=releasing_=false;}
 Gesture update(bool pressed,uint32_t now) {
  if(!armed_){if(!pressed)armed_=true;return Gesture::None;}
  if(pressed){if(!down_){down_=true;down_at_=now;}releasing_=false;return Gesture::None;}
  if(!down_)return Gesture::None;
  if(!releasing_){releasing_=true;release_at_=now;return Gesture::None;}
  if(now-release_at_<30U)return Gesture::None;
  const uint32_t held=release_at_-down_at_;down_=releasing_=false;
  if(held<40U||held>6000U)return Gesture::None;
  return held>=800U?Gesture::NextPreset:Gesture::NextVariant;
 }
};
}}
