"""Derive an isolated comparison shell from the retained display transport."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
text = (root / 'src/retro_showcase_main.cpp').read_text(encoding='utf-8')
text = text.replace('#include "retro_showcase_dispatch.h"', '#include "retro_showcase_dispatch.h"\n#include "richer_effects.h"\n#include "richer_lut.h"')
text = text.replace('int g_rows = kTileRows;', 'int g_rows = 16;')
text = text.replace('Transfer g_transfer = Transfer::Legacy;', 'Transfer g_transfer = Transfer::Stream;')
text = text.replace('bool g_pipe = false;', 'bool g_pipe = true;')
text = text.replace('bool g_live = false;', 'bool g_live = false;\nunsigned g_pfx_kernel = 2;\nunsigned g_gallery_seconds = 12;')
begin = text.index('#if defined(VLAB_RETRO_PFX_PHASE_CACHE)', text.index('bool renderTile'))
end = text.index('        return true;', begin)
text = text[:begin] + '''        if (g_pfx_kernel == 0)
            vl::renderRetroParamLab(tile,x,y,w,h,tick,g_pfx_params);
        else if (g_pfx_kernel == 1)
            vl::renderRetroParamLabSpecializedBlend(tile,x,y,w,h,tick,g_pfx_params);
        else vl::renderRetroParamLabRicherOptimized(tile,x,y,w,h,tick,g_pfx_params);
''' + text[end:]
text = text.replace('void handleCommand(char *line) {', '#include "richer_control.inc"\n\nvoid handleCommand(char *line) {')
text = text.replace('    if (strcasecmp(line, "STOP") == 0)', '    if (handleRicherCommand(line)) return;\n    if (strcasecmp(line, "STOP") == 0)', 1)
start = text.index('        if (strcasecmp(token, "gallery24")')
stop = text.index('        unsigned scene = 0;', start)
text = text[:start] + '''        if (strcasecmp(token, "gallery") == 0) {
            startRicherGallery(); return;
        }
''' + text[stop:]
start = text.index('    if (strcasecmp(line, "BENCH24")')
stop = text.index('    Serial.println("ERROR,COMMAND,unknown");', start)
text = text[:start] + text[stop:]
text = text.replace('2500000LL', '(static_cast<int64_t>(g_gallery_seconds) * 1000000LL)')
text = text.replace('    Serial.flush();\n}', '''    Serial.printf("RICHER_ID,mission=RICHER-EFFECTS-001,mac=%s,scenes=36,kernel=%u,quality=%u\\n",
                  missionMacString().c_str(), g_pfx_kernel, vl::richerParams().quality);
    Serial.flush();
}''', 1)
text = text.replace('void printIdentity() {', '''String missionMacString() {
    uint8_t mac[6]{}; esp_read_mac(mac, ESP_MAC_WIFI_STA);
    char value[18]; snprintf(value,sizeof(value),"%02x:%02x:%02x:%02x:%02x:%02x",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
    return String(value);
}
void printIdentity() {''')
pos = text.index('\n}\n\nvoid loop()')
text = text[:pos] + '\n    if (g_tile_count == 2) startRicherGallery();' + text[pos:]
text = text.replace('scenes=36,kernel=', 'scenes=108,kernel=')
text = text.replace('#include <cstdlib>', '#include <cstdlib>\n#include <cerrno>')
text = text.replace('size_t g_line_length = 0;', 'size_t g_line_length = 0;\nbool g_line_overflow = false;')
text = text.replace('    const unsigned long parsed = strtoul(token, &end, 10);',
                    '    errno = 0;\n    const unsigned long parsed = strtoul(token, &end, 10);')
text = text.replace("    if (end == token || *end) return false;", "    if (end == token || *end || errno == ERANGE || *token == '+') return false;")
text = text.replace('        const unsigned long value = strtoul(args, &end, 10);', '        errno = 0;\n        const unsigned long value = strtoul(args, &end, 10);')
text = text.replace('if (end == args || *end || value > UINT32_MAX)', "if (end == args || *end || value > UINT32_MAX || errno == ERANGE || *args == '-' || *args == '+')")
text = text.replace('            handleCommand(g_line);', '            if (!g_line_overflow) handleCommand(g_line);\n            else Serial.println("ERROR,COMMAND,line_too_long");\n            g_line_overflow = false;')
text = text.replace("            g_line[g_line_length++] = c;\n        }", "            g_line[g_line_length++] = c;\n        } else g_line_overflow = true;")
text = text.replace('        renderDisplayedFrame(scene, g_live_tick++);', '        g_live_scene = scene;\n        renderDisplayedFrame(scene, g_live_tick++);')
text = text.replace('    allocateTiles();', '    vl::initializeRicherPolarLut();\n    vl::selectRicherPolarLut(true);\n    allocateTiles();')
(root / 'src/richer_main.cpp').write_text(text, encoding='utf-8')
