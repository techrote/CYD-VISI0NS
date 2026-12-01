"""Execute the actual material DMA function against a synthetic async display.

No ESP32, serial port, panel, or physical timing result is involved. The fake
DMA holds the source pointer until waitDMA, exposing premature tile reuse.
"""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


PRELUDE = r'''
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
constexpr int kWidth=320, kHeight=240;
int g_rows=16;
uint16_t storage[2][320*16];
uint16_t* g_tiles[2]={storage[0],storage[1]};
int64_t fake_clock=0;
int64_t esp_timer_get_time() { return fake_clock++; }
unsigned expected_effect=0;
uint32_t expected_tick=0;
bool expected_block2=false;
uint16_t expected_pixel(int x,int y) {
    if(expected_block2) { x&=~1; y&=~1; }
    return static_cast<uint16_t>(expected_effect*211U+(expected_tick&65535U)+x+3*y);
}
struct FakeDisplay {
    const uint16_t* pending=nullptr;
    int pending_y=0,pending_h=0;
    int64_t ready=0;
    unsigned completed_pixels=0;
    std::vector<uint16_t> frame=std::vector<uint16_t>(320*240);
    void startWrite() { assert(!pending); completed_pixels=0; ++fake_clock; }
    void pushImageDMA(int x,int y,int width,int height,const uint16_t* source) {
        assert(!pending && x==0 && width==320);
        pending=source; pending_y=y; pending_h=height;
        fake_clock+=17; ready=fake_clock+height*73;
    }
    void waitDMA() {
        assert(pending);
        fake_clock=std::max(fake_clock,ready)+5;
        for(int y=0;y<pending_h;++y) for(int x=0;x<320;++x) {
            // Validate when DMA consumes the buffer, not at submission.
            const uint16_t value=pending[y*320+x];
            assert(value==expected_pixel(x,pending_y+y));
            frame[(pending_y+y)*320+x]=value; ++completed_pixels;
        }
        pending=nullptr;
    }
    void endWrite() { assert(!pending && completed_pixels==320*240); ++fake_clock; }
} lcd;
namespace vl {
void prepareMaterialFx(uint32_t,unsigned) { fake_clock+=13; }
void renderMaterialFx(uint16_t* dst,int x0,int y0,int width,int rows,uint32_t,unsigned) {
    assert(dst!=lcd.pending);
    for(int y=0;y<rows;++y) for(int x=0;x<width;++x) dst[y*width+x]=expected_pixel(x0+x,y0+y);
    fake_clock+=rows*37;
}
bool renderMaterialBlock2(uint16_t* dst,int x0,int y0,int width,int rows,uint32_t tick,unsigned effect) {
    renderMaterialFx(dst,x0,y0,width,rows,tick,effect); return true;
}
}
'''
POSTLUDE = r'''
int main() {
    for(int rows: {4,8,16}) for(bool block2: {false,true}) {
        g_rows=rows; expected_block2=block2;
        for(unsigned effect: {5U,6U,18U}) for(uint32_t tick: {17U,18U,0xffffffffU}) {
            expected_effect=effect; expected_tick=tick;
            const MaterialFrameTimes t=renderMaterialFrame(effect,tick,block2);
            assert(t.submit_calls==240U/rows);
            assert(t.pre_submit_wait_calls==240U/rows-1U);
            assert(t.reuse_wait_calls==0 && t.reuse_wait_us==0);
            assert(t.final_drain_calls==1 && t.final_drain_us>0);
            assert(t.wait_us==t.submit_api_us+t.pre_submit_wait_us+t.reuse_wait_us+t.final_drain_us);
            assert(t.total_us>=t.prepare_us+t.render_us+t.wait_us);
            assert(lcd.completed_pixels==320U*240U);
            for(int y=0;y<240;++y) for(int x=0;x<320;++x) assert(lcd.frame[y*320+x]==expected_pixel(x,y));
        }
    }
    std::puts("PASS actual material pipeline: deferred DMA consumption, 4/8/16 rows, full/BLOCK2, counters and wall-clock accounting");
}
'''


class MaterialDmaLifetime(unittest.TestCase):
    def test_actual_function_with_deferred_consumption(self):
        compiler = shutil.which('g++')
        self.assertIsNotNone(compiler, 'The material qualification requires a C++ compiler')
        source = (Path(__file__).resolve().parents[1] / 'src/main.cpp').read_text()
        begin = source.index('struct MaterialFrameTimes {')
        end = source.index('uint32_t hashMaterialFrame(', begin)
        extracted = source[begin:end]
        with tempfile.TemporaryDirectory() as tmp:
            cpp = Path(tmp) / 'pipeline.cpp'
            cpp.write_text(PRELUDE + extracted + POSTLUDE)
            # The caller disables LSan only for restricted local tracers;
            # leave normal CI sanitizer defaults and explicit options intact.
            env = dict(os.environ)
            for opt in (2, 3):
                exe = Path(tmp) / f'pipeline-o{opt}'
                subprocess.run([compiler, '-std=c++11', f'-O{opt}', '-Wall', '-Wextra', '-Werror',
                                '-fsanitize=address,undefined', '-fno-omit-frame-pointer', str(cpp), '-o', str(exe)],
                               check=True, capture_output=True, text=True)
                result = subprocess.run([str(exe)], check=True, capture_output=True, text=True, env=env)
                self.assertIn('PASS actual material pipeline', result.stdout)


if __name__ == '__main__':
    unittest.main()
