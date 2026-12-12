#!/usr/bin/env python3
"""Build inputs for the opt-in authenticated Retro Catalog LCD comparator."""
from __future__ import annotations
import argparse
import hashlib
from pathlib import Path, PurePosixPath
import subprocess
import zipfile
from source_tree_fingerprint import source_tree_dirty, source_tree_sha256

ROOT = Path(__file__).resolve().parents[1]
ARCHIVE_ID = "d6c37e81c0a0f9366bf5825d2dad8bec467aed72b650a7812f89fc86f0b3c864"
ARCHIVE = ROOT / ("experiments/physical-envelope-001/evidence/"
                  "retro-catalog-candidate-002/source-snapshot.zip")
EXTRA = ROOT / "src/platform/esp32"
PROFILE = """
[env:cyd-retro-lcd-trial]
extends = env:cyd-retro-catalog-o3
board_build.f_cpu = 240000000L
board_build.f_flash = 40000000L
board_build.flash_mode = dio
board_build.partitions = default.csv
board_upload.flash_size = 4MB
platform_packages =
  platformio/framework-arduinoespressif32 @ 4.20017.260907+sha.dcc1105b
  espressif/toolchain-xtensa-esp32 @ 8.4.0+2021r2-patch5
  platformio/tool-esptoolpy @ 2.41100.260830
  platformio/tool-scons @ 4.40801.0
extra_scripts = pre:tools/identity.py, pre:tools/retro_comparator_identity.py
"""
def source_prepare(output: Path, allow_dirty: bool) -> None:
    if output.exists() or ROOT in output.parents:
        raise ValueError("output must be a new directory outside the checkout")
    if hashlib.sha256(ARCHIVE.read_bytes()).hexdigest() != ARCHIVE_ID:
        raise ValueError("archive identity mismatch")
    dirty = source_tree_dirty(ROOT)
    if dirty and not allow_dirty:
        raise ValueError("clean tracked VISI0NS source checkout required")
    sha = subprocess.check_output(["git","-C",str(ROOT),"rev-parse","HEAD"],text=True).strip()
    epoch = subprocess.check_output(["git","-C",str(ROOT),"show","-s","--format=%ct","HEAD"],text=True).strip()
    build_source = source_tree_sha256(ROOT)
    with zipfile.ZipFile(ARCHIVE) as z:
        for name in z.namelist():
            p = PurePosixPath(name)
            if p.is_absolute() or ".." in p.parts or "\\" in name:
                raise ValueError("invalid snapshot member")
            if name.endswith("/") or name != "platformio.ini" and p.parts[0] not in ("src","tools"):
                continue
            target=output / Path(*p.parts)
            target.parent.mkdir(parents=True,exist_ok=True)
            target.write_bytes(z.read(name))
    project=output / "platformio.ini"
    project.write_text(project.read_text().replace("default_envs = cyd-lab-o2","default_envs = cyd-retro-lcd-trial")+PROFILE, encoding="utf-8")
    for name in ("lcd_clock_trial.h","retro_lcd_trial.inc"):
        (output/"src"/name).write_bytes((EXTRA/name).read_bytes())
    state = "dirty" if dirty else "clean"
    witness = (
        '#pragma once\n'
        '#include <atomic>\n#include <esp_ota_ops.h>\n#include <mbedtls/sha256.h>\n'
        '#if !defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) || !CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE\n'
        '#error "Requires the qualified rollback-capable resident bootloader"\n#endif\n'
        '#include "lcd_clock_trial.h"\n'
        'extern "C" bool verifyRollbackLater() { return true; }\n'
        f'constexpr char kRetroBuild[] = "VISIONS_BUILD:{sha[:12]}:{state}:{build_source}";\n'
        f'constexpr char kRetroFullSha[] = "{sha}";\n'
    )
    (output/"src"/"retro_comparator_identity.h").write_text(witness,encoding="utf-8")
    pre = f"""Import("env")
from pathlib import Path
env['ENV']['SOURCE_DATE_EPOCH'] = "{epoch}"
for path,clean in ((Path(env.subst("$PROJECT_DIR")).resolve(), "/retrotrial"),
                   (Path(env.subst("$PROJECT_CORE_DIR")).resolve(), "/platformio")):
    env.Append(CCFLAGS=["-ffile-prefix-map="+str(path)+"="+clean,
                         "-fdebug-prefix-map="+str(path)+"="+clean])
"""
    (output/"tools"/"retro_comparator_identity.py").write_text(pre,encoding="utf-8")
    root=output/"src"/"retro_showcase_main.cpp"
    s=root.read_text()
    def change(before: str, after: str) -> None:
        nonlocal s
        if s.count(before)!=1:
            raise ValueError("archived patch anchor mismatch: "+before)
        s=s.replace(before,after,1)
    change('#include "retro_showcase_dispatch.h"', '#include "retro_showcase_dispatch.h"\n#include "retro_comparator_identity.h"')
    change("        setPanel(&panel_);\n    }\n};","""        setPanel(&panel_);
    }
    uint32_t writeClock() const { return bus_.getClock(); }
    void setWriteClock(uint32_t hz) { waitDMA(); bus_.setClock(hz); }
};""")
    change("bool renderDisplayedFrameLegacy(unsigned scene, uint32_t tick) {",
           "void renderTrialTile(uint16_t*,int,int,int,int,uint32_t,unsigned);\nbool retroClockExpired();\n\nbool renderDisplayedFrameLegacy(unsigned scene, uint32_t tick) {")
    change("vl::renderRetroShowcase(g_tiles[index], 0, y, kWidth, g_rows, tick, scene);",
           "renderTrialTile(g_tiles[index], 0, y, kWidth, g_rows, tick, scene);")
    change("vl::renderRetroShowcase(tile, 0, y, kWidth, g_rows, tick, scene);",
           "renderTrialTile(tile, 0, y, kWidth, g_rows, tick, scene);")
    change("if (scene >= vl::kRetroShowcaseCount || g_tile_count != 2) return false;",
           "if (retroClockExpired() || scene >= vl::kRetroShowcaseCount || g_tile_count != 2) return false;")
    change("for (int warm = 0; warm < 3; ++warm) renderDisplayedFrame(scene, frame++);",
           'for (int warm = 0; warm < 3; ++warm) if (!renderDisplayedFrame(scene, frame++)) { flushPipeline(); Serial.println("ERROR,BENCH,discarded");return; }')
    change("                renderDisplayedFrame(scene, frame++);",
           '                if (!renderDisplayedFrame(scene, frame++)) {flushPipeline();Serial.println("ERROR,BENCH,discarded");return;}')
    change('    Serial.printf("END,BENCH%u\\n", target);', '''    if (scene_count==1) Serial.printf("BENCH_ORACLE,scene=%u,frame17=%08lx\\n",first_scene,static_cast<unsigned long>(hashScene(first_scene,17)));
    Serial.printf("END,BENCH%u\\n", target);''')
    change("void handleCommand(char *line) {", '#include "retro_lcd_trial.inc"\n\nvoid handleCommand(char *line) {')
    change('    if (strcasecmp(line, "STOP") == 0) {', '    if (retroTrialCommand(line)) return;\n    if (strcasecmp(line, "STOP") == 0) {')
    change("    lcd.init();\n    lcd.initDMA();","    const bool lcd_ready = lcd.init();\n    if (lcd_ready) lcd.initDMA();")
    change('    Serial.println("READY");', '''    Serial.printf("RETRO_BUILD,%s,commit=%s\\n",kRetroBuild,kRetroFullSha);
    retroStartupWitness(lcd_ready);
    if (lcd_ready&&g_tile_count==2) {g_live_scene=133;g_live=true;g_rows=16;g_transfer=Transfer::Stream;g_pipe=true;}
    Serial.println("READY");''')
    change("void loop() {\n    readSerialCommands();","void loop() {\n    retroClockExpired();\n    readSerialCommands();")
    root.write_text(s,encoding="utf-8")
    print(f"{sha} {state} {build_source}; authenticated donor {ARCHIVE_ID}")

if __name__ == "__main__":
    a=argparse.ArgumentParser()
    a.add_argument("output",type=Path)
    a.add_argument("--allow-dirty",action="store_true")
    args=a.parse_args()
    source_prepare(args.output.resolve(),args.allow_dirty)
