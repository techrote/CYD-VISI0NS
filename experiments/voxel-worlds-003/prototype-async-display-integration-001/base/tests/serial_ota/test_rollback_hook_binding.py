"""Host regression for the pinned Arduino ESP32 OTA rollback startup hook.

This test lives under tests/ and is excluded from firmware source fingerprints.
It validates the pinned core startup rule, then host-links the actual app hook
against the core's weak C fallback. It never accesses a board or serial port.
"""
from __future__ import annotations
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
CORE = Path(os.environ.get("PLATFORMIO_PACKAGES_DIR", Path.home() / ".platformio/packages")) / "framework-arduinoespressif32"
MAIN = (ROOT / "src/platform/esp32/main.cpp").read_text(encoding="utf-8")
PIO = (ROOT / "platformio.ini").read_text(encoding="utf-8")
CORE_MISC = (CORE / "cores/esp32/esp32-hal-misc.c").read_text(encoding="utf-8")
CORE_MAIN = (CORE / "cores/esp32/main.cpp").read_text(encoding="utf-8")
WEAK_RE = r"bool\s+verifyRollbackLater\(\)\s+__attribute__\(\(weak\)\);\s*bool\s+verifyRollbackLater\(\)\s*\{\s*return false;\s*\}"
HOOK_RE = r'extern\s+"C"\s+bool\s+verifyRollbackLater\(void\)\s*\{\s*return\s+true;\s*\}'


def host_compilers():
    cc = os.environ.get("CC") or shutil.which("clang") or shutil.which("gcc")
    cxx = os.environ.get("CXX") or shutil.which("clang++") or shutil.which("g++")
    if not (cc and cxx):
        pf = Path(os.environ.get("ProgramFiles", r"C:\Program Files")) / "LLVM/bin"
        if (pf / "clang.exe").is_file() and (pf / "clang++.exe").is_file():
            cc, cxx = str(pf / "clang.exe"), str(pf / "clang++.exe")
    return (cc, cxx) if cc and cxx else None


class RollbackHookTests(unittest.TestCase):
    def test_pinned_core_calls_weak_hook_before_any_early_confirmation(self):
        pin = re.search(r"platformio/framework-arduinoespressif32\s*@\s*([^\s]+)", PIO)
        self.assertIsNotNone(pin)
        version = json.loads((CORE / "package.json").read_text(encoding="utf-8"))["version"]
        self.assertEqual(version, pin.group(1))
        weak = re.search(WEAK_RE, CORE_MISC)
        self.assertIsNotNone(weak, "pinned core's weak fallback changed")
        init = CORE_MISC.split("void initArduino()", 1)[1]
        self.assertLess(init.index("if(!verifyRollbackLater())"), init.index("esp_ota_mark_app_valid_cancel_rollback()"))
        self.assertLess(CORE_MAIN.index("initArduino();"), CORE_MAIN.index("xTaskCreateUniversal(loopTask"))
        hook = re.search(HOOK_RE, MAIN)
        self.assertIsNotNone(hook, "app override must use C linkage and return true")
        self.assertGreaterEqual(MAIN.rfind("#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)", 0, hook.start()), 0)
        ota_env = re.search(r"\[env:cyd-serial-ota-experimental\](.*?)(?=\n\[env:|\Z)", PIO, re.S)
        self.assertIsNotNone(ota_env)
        self.assertIn("-DVISIONS_SERIAL_OTA_EXPERIMENT=1", ota_env.group(1))

    def test_actual_hook_strongly_overrides_core_weak_c_fallback(self):
        compilers = host_compilers()
        if not compilers:
            self.skipTest("no host C/C++ compiler available")
        cc, cxx = compilers
        weak = re.search(WEAK_RE, CORE_MISC)
        hook = re.search(HOOK_RE, MAIN)
        self.assertIsNotNone(weak)
        self.assertIsNotNone(hook)
        core = "#include <stdbool.h>\n" + weak.group(0) + """
static unsigned marked_valid;
static void mark_valid(void) { ++marked_valid; }
void core_startup_pending(void) {
#ifdef CONFIG_APP_ROLLBACK_ENABLE
  if (!verifyRollbackLater()) mark_valid();
#endif
}
unsigned get_marked_valid(void) { return marked_valid; }
"""
        app = "#include <stdbool.h>\n" + hook.group(0) + """
extern "C" void core_startup_pending(void);
extern "C" unsigned get_marked_valid(void);
int main(void) { core_startup_pending(); return get_marked_valid() == 0 ? 0 : 1; }
"""
        with tempfile.TemporaryDirectory(prefix="visions-rollback-hook-") as tmp:
            d = Path(tmp)
            (d / "core.c").write_text(core, encoding="utf-8")
            (d / "app.cpp").write_text(app, encoding="utf-8")
            subprocess.run([cc, "-DCONFIG_APP_ROLLBACK_ENABLE=1", "-c", str(d / "core.c"), "-o", str(d / "core.o")], check=True)
            exe = d / ("hook-test.exe" if os.name == "nt" else "hook-test")
            subprocess.run([cxx, str(d / "app.cpp"), str(d / "core.o"), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    unittest.main()
