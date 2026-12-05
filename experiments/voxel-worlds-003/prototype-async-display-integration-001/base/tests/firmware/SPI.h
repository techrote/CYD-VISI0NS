#pragma once
#include "model.h"
class SPIClass {
 public:
  explicit SPIClass(int host){firmware_model::state().spi_host=host;}
  void begin(int clock,int miso,int mosi,int select){firmware_model::state().touch_pins={clock,miso,mosi,select};}
};
