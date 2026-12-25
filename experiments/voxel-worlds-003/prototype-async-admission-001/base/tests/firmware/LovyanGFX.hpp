#pragma once
#include "model.h"
// Reuse the existing borrowed-buffer/pixel-memory double and add only the
// initialization surface required by the actual board.h constructor/setup.
#define LGFX_Device FirmwarePixelDevice
#include "../display/esp32_mock/LovyanGFX.hpp"
#undef LGFX_Device
namespace lgfx {
class Bus_SPI {
 public:
  struct Config {
    int spi_host=0,spi_mode=0,freq_write=0,freq_read=0;
    bool spi_3wire=false,use_lock=false;
    int dma_channel=0,pin_sclk=-1,pin_mosi=-1,pin_miso=-1,pin_dc=-1;
  } values;
  Config config()const{return values;}
  void config(const Config& c){values=c;}
};
class Panel_ILI9341_2 {
 public:
  struct Config {int pin_cs=-1,pin_rst=-1,pin_busy=-1;bool invert=false,bus_shared=false;} values;
  Bus_SPI* bus=nullptr;
  Config config()const{return values;}
  void config(const Config& c){values=c;}
  void setBus(Bus_SPI* p){bus=p;}
};
class LGFX_Device:public FirmwarePixelDevice {
 public:
  Panel_ILI9341_2* panel=nullptr;
  int rotation=0;bool swap_bytes=false;
  std::string messages;
  void setPanel(Panel_ILI9341_2* p){panel=p;}
  bool init(){++firmware_model::state().lcd_initializations;return firmware_model::state().lcd_ok;}
  void initDMA(){++firmware_model::state().dma_initializations;}
  void setRotation(int n){rotation=n;}
  void setColorDepth(int n){depth_value=n;}
  void setSwapBytes(bool enabled){swap_bytes=enabled;}
  void fillScreen(uint16_t color){check(!active&&!pending);image.fill(color);}
  void setTextColor(uint16_t){}
  void setCursor(int,int){}
  void setTextSize(int){}
  void println(const char* text){messages+=text;messages+='\n';}
};
}
