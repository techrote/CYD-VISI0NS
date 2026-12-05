// Compile/link probe only. Never upload this incomplete application to the CYD.
#include "../candidate/src/display/pipeline.cpp"
#include "../candidate/src/display/esp32.cpp"
#include "../../../../src/display/byte_order.cpp"

void setup() {
  // Constructors/vtables retain the methods in the Xtensa link. No init,
  // display submission, DMA allocation or hardware initialization is called.
  lgfx::LGFX_Device lcd;
  visions::display::LovyanSink sink(lcd);
  visions::display::LovyanStreamSink stream(lcd);
  visions::display::Esp32Rows rows;
  visions::display::Pipeline pipeline;
  (void)sink;(void)stream;(void)rows;(void)pipeline;
}
void loop() {}
