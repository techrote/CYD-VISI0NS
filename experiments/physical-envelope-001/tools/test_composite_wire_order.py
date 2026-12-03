"""Execute the production composite submission branch against typed SPI mocks.

The real portable renderers produce tiles; only the native/wire submission
overloads are mocked. This catches double swapping even when kernel hashes
themselves agree, without requiring a serial port or an LCD.
"""
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

HARNESS = r'''
#include "composite_kernels.h"
#include <cstdint>
#include <cstdio>
#include <vector>
namespace lgfx { struct swap565_t { uint8_t bytes[2]; }; }
constexpr int kWidth = 320;
struct MockDisplay {
    std::vector<uint8_t> bytes;
    int native_calls = 0, wire_calls = 0;
    // Model LovyanGFX setSwapBytes(true) with ordinary RGB565 input.
    void pushImageDMA(int, int, int w, int h, const uint16_t* source) {
        ++native_calls;
        for(int i=0;i<w*h;++i) {
            bytes.push_back(static_cast<uint8_t>(source[i] >> 8));
            bytes.push_back(static_cast<uint8_t>(source[i]));
        }
    }
    // The explicit wire type bypasses conversion and submits the bytes as-is.
    void pushImageDMA(int, int, int w, int h, const lgfx::swap565_t* source) {
        ++wire_calls;
        const auto* raw = reinterpret_cast<const uint8_t*>(source);
        bytes.insert(bytes.end(), raw, raw + w*h*2);
    }
};
void productionSubmit(MockDisplay& lcd,int y,int g_rows,uint16_t* tile,int variant) {
#include "production-submission.inc"
}
int main(int argc,char**) {
    const bool inject_regression = argc > 1;
    size_t checks = 0;
    for(unsigned scene=0;scene<vl::kCompositeSceneCount;++scene)
    for(uint32_t tick : {0U,1U,17U,65535U})
    for(int rows : {4,8,16}) {
        const int y = 96;
        std::vector<uint16_t> reference(kWidth*rows), tile(kWidth*rows);
        vl::renderCompositeReference(reference.data(),0,y,kWidth,rows,
                                     static_cast<vl::CompositeScene>(scene),tick);
        std::vector<uint8_t> expected;
        for(uint16_t pixel : reference) {
            expected.push_back(static_cast<uint8_t>(pixel >> 8));
            expected.push_back(static_cast<uint8_t>(pixel));
        }
        for(int variant : {0,1,2}) {
            if(variant == 0) tile = reference;
            else vl::renderCompositeFast(tile.data(),0,y,kWidth,rows,
                    static_cast<vl::CompositeScene>(scene),tick,variant==2);
            MockDisplay lcd;
            if(inject_regression && variant==2)
                lcd.pushImageDMA(0,y,kWidth,rows,tile.data());
            else productionSubmit(lcd,y,rows,tile.data(),variant);
            if(lcd.bytes != expected || lcd.wire_calls != (variant==2) ||
               lcd.native_calls != (variant!=2)) {
                std::fprintf(stderr,"WIRE_SUBMIT_FAIL,scene=%u,tick=%u,rows=%d,variant=%d\n",
                             scene,tick,rows,variant);
                return 1;
            }
            ++checks;
        }
    }
    std::printf("WIRE_SUBMIT_RESULT,PASS,checks=%zu\n",checks);
}
'''


class CompositeWireOrderTests(unittest.TestCase):
    def test_production_submission_preserves_reference_wire_bytes(self):
        compiler = os.environ.get('CXX') or shutil.which('g++') or shutil.which('clang++')
        if not compiler and Path('C:/Program Files/LLVM/bin/clang++.exe').is_file():
            compiler = 'C:/Program Files/LLVM/bin/clang++.exe'
        if not compiler:
            self.skipTest('a C++17 compiler is required for the production submission check')
        source = (ROOT / 'src/main.cpp').read_text(encoding='utf-8')
        begin = source.index('FrameTimes renderCompositeFrame(')
        end = source.index('void runCompositeCheck()', begin)
        branch = re.search(r'if\s*\(variant\s*==\s*2\)\s+lcd\.pushImageDMA[^;]+;\s*'
                           r'else\s+lcd\.pushImageDMA[^;]+;', source[begin:end])
        self.assertIsNotNone(branch, 'production submission branch could not be extracted')
        with tempfile.TemporaryDirectory() as temporary:
            work = Path(temporary)
            (work / 'production-submission.inc').write_text(branch.group(0), encoding='utf-8')
            harness = work / 'wire_check.cpp'
            harness.write_text(HARNESS, encoding='utf-8')
            executable = work / ('wire_check.exe' if os.name == 'nt' else 'wire_check')
            build = subprocess.run([compiler, '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                                    '-I', str(ROOT / 'src'), str(ROOT / 'src/composite_kernels.cpp'),
                                    str(harness), '-o', str(executable)], capture_output=True, text=True)
            self.assertEqual(build.returncode, 0, build.stdout + build.stderr)
            good = subprocess.run([str(executable)], capture_output=True, text=True)
            self.assertEqual(good.returncode, 0, good.stdout + good.stderr)
            self.assertIn('checks=252', good.stdout)
            bad = subprocess.run([str(executable), '--inject-double-swap'], capture_output=True, text=True)
            self.assertEqual(bad.returncode, 1, bad.stdout + bad.stderr)
            self.assertIn('WIRE_SUBMIT_FAIL', bad.stderr)


if __name__ == '__main__':
    unittest.main()
