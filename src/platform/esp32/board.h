#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
#include "visions/app.h"
#if defined(VISIONS_LCD_CLOCK_TRIAL)
#include "lcd_clock_trial.h"
static_assert(VISIONS_LCD_HZ == visions::board::lcd_trial::kReferenceHz);
#endif

namespace visions::board {
// Factual pin/orientation configuration follows the MIT-licensed Diviner HAL;
// see docs/PROVENANCE.md. This firmware does not initialize audio or radio.
class Display final : public lgfx::LGFX_Device {
 public:
  Display() {
    auto b=bus_.config();
    b.spi_host=SPI2_HOST;b.spi_mode=0;b.freq_write=VISIONS_LCD_HZ;b.freq_read=8000000;
#if defined(VISIONS_LCD_CLOCK_TRIAL)
    b.freq_read=lcd_trial::kReadHz;
#endif
    b.spi_3wire=false;b.use_lock=true;b.dma_channel=SPI_DMA_CH_AUTO;
    b.pin_sclk=14;b.pin_mosi=13;b.pin_miso=12;b.pin_dc=2;
    bus_.config(b);panel_.setBus(&bus_);
    auto p=panel_.config();p.pin_cs=15;p.pin_rst=-1;p.pin_busy=-1;
    p.invert=true;p.bus_shared=false;
    panel_.config(p);setPanel(&panel_);
  }
#if defined(VISIONS_LCD_CLOCK_TRIAL)
  unsigned writeClock() const { return bus_.getClock(); }
  void setWriteClock(unsigned hz) { waitDMA();bus_.setClock(hz); }
#endif
 private:
  lgfx::Bus_SPI bus_;
  lgfx::Panel_ILI9341_2 panel_;
};
class Touch {
 public:
  Touch():spi_(VSPI),touch_(33){}
  bool begin() {spi_.begin(25,39,32,33);ready_=touch_.begin(spi_);touch_.setRotation(0);return ready_;}
  InputSample sample() {
    InputSample result;result.time_ms=millis();result.valid=ready_;
    if(!ready_)return result;
    result.down=touch_.touched();
    if(result.down) {
      const TS_Point p=touch_.getPoint();
      if(p.x<0||p.y<0||p.x>4095||p.y>4095||p.z<0){result.valid=false;return result;}
      result.x=scale(p.y,kWidth);result.y=scale(4100-p.x,kHeight);
    }
    return result;
  }
 private:
  static int scale(int raw,int extent){return constrain(raw-200,0,3700)*(extent-1)/3700;}
  SPIClass spi_;XPT2046_Touchscreen touch_;bool ready_=false;
};
} // namespace visions::board
