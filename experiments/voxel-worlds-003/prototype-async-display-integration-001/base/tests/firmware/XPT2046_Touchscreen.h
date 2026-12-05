#pragma once
#include "SPI.h"
struct TS_Point {int x,y,z;};
class XPT2046_Touchscreen {
 public:
  explicit XPT2046_Touchscreen(int select){firmware_model::state().touch_cs=select;}
  bool begin(SPIClass&){return firmware_model::state().touch_ok;}
  void setRotation(int n){firmware_model::state().touch_rotation=n;}
  bool touched(){return firmware_model::state().touch_down;}
  TS_Point getPoint(){const auto& s=firmware_model::state();return {s.touch_x,s.touch_y,s.touch_z};}
};
