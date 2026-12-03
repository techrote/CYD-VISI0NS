#include "lab_kernels.h"
#include "life_bits.h"

#include <math.h>
#ifdef VLAB_HOST
#include <cstdlib>
constexpr int MALLOC_CAP_INTERNAL = 0, MALLOC_CAP_8BIT = 0;
static void *heap_caps_malloc(size_t n, int) { return std::malloc(n); }
static void heap_caps_free(void *p) { std::free(p); }
#else
#include <esp_heap_caps.h>
#endif
#include <string.h>
#include <strings.h>

namespace vl {
namespace {
constexpr int kCellW = 160;
constexpr int kCellH = 120;
constexpr int kCellBytes = (kCellW * kCellH + 7) / 8;
constexpr int kFeedbackW = 160;
constexpr int kFeedbackH = 120;
constexpr size_t kFeedbackBytes = kFeedbackW * kFeedbackH;
constexpr float kTau = 6.28318530717958647692f;

int16_t g_sin_q15[256];
uint16_t g_palette[256];
uint16_t g_wire_palette[256];
uint16_t g_palette16[16];
bool g_tables_ready = false;
bool g_fast_simulation = false;

inline uint8_t sat8(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return static_cast<uint8_t>(v);
}

inline uint8_t packedGet(const uint8_t *bits, int stride, int x, int y) {
    const uint8_t value = bits[y * stride + (x >> 3)];
    return static_cast<uint8_t>((value >> (x & 7)) & 1);
}

inline void packedSet(uint8_t *bits, int stride, int x, int y, uint8_t value) {
    uint8_t &cell = bits[y * stride + (x >> 3)];
    const uint8_t mask = static_cast<uint8_t>(1U << (x & 7));
    cell = value ? static_cast<uint8_t>(cell | mask)
                 : static_cast<uint8_t>(cell & static_cast<uint8_t>(~mask));
}

inline uint8_t cellAt(const uint8_t *bits, int stride, int w, int h, int x, int y) {
    if (x < 0) x += w;
    if (x >= w) x -= w;
    if (y < 0) y += h;
    if (y >= h) y -= h;
    return packedGet(bits, stride, x, y);
}

inline uint16_t lerp565(uint16_t a, uint16_t b, uint8_t t) {
    const uint16_t inv = static_cast<uint16_t>(255U - t);
    const uint32_t ar = (a >> 11) & 31U;
    const uint32_t ag = (a >> 5) & 63U;
    const uint32_t ab = a & 31U;
    const uint32_t br = (b >> 11) & 31U;
    const uint32_t bg = (b >> 5) & 63U;
    const uint32_t bb = b & 31U;
    const uint32_t r = (ar * inv + br * t + 127U) / 255U;
    const uint32_t g = (ag * inv + bg * t + 127U) / 255U;
    const uint32_t blue = (ab * inv + bb * t + 127U) / 255U;
    return static_cast<uint16_t>((r << 11) | (g << 5) | blue);
}

inline uint16_t paletteAt(uint8_t index) {
    return g_palette[index];
}

void renderCellular(uint16_t *dst, int x, int y, int w, int h,
                    const DemoState *state) {
    for (int row = 0; row < h; ++row) {
        const int cy = (y + row) * kCellH / 240;
        for (int col = 0; col < w; ++col) {
            const int cx = (x + col) * kCellW / 320;
            const uint8_t alive = packedGet(state->cell_a, (kCellW + 7) / 8, cx, cy);
            dst[row * w + col] = alive ? g_palette[220] : g_palette[3];
        }
    }
}

void renderFeedback(uint16_t *dst, int x, int y, int w, int h,
                    const DemoState *state) {
    for (int row = 0; row < h; ++row) {
        const int fy = (y + row) >> 1;
        const int fy1 = ((y + row) | 1) >> 1;
        const uint8_t *line0 = state->feedback_a + fy * kFeedbackW;
        const uint8_t *line1 = state->feedback_a + fy1 * kFeedbackW;
        for (int col = 0; col < w; ++col) {
            const int fx = (x + col) >> 1;
            const uint8_t a = line0[fx];
            const uint8_t b = line1[fx];
            const uint8_t value = static_cast<uint8_t>((static_cast<uint16_t>(a) + b + 1U) >> 1);
            dst[row * w + col] = g_palette[value];
        }
    }
}

} // namespace

void initTables() {
    if (g_tables_ready) return;
    for (int i = 0; i < 256; ++i) {
        const float v = sinf(kTau * static_cast<float>(i) / 256.0f);
        const int q = static_cast<int>(lrintf(v * 32767.0f));
        g_sin_q15[i] = static_cast<int16_t>(q);

        const uint8_t r = static_cast<uint8_t>((i * 7U + 17U) & 255U);
        const uint8_t g = static_cast<uint8_t>((i * 3U + 61U) & 255U);
        const uint8_t b = static_cast<uint8_t>((i * 11U + 113U) & 255U);
        g_palette[i] = static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        g_wire_palette[i] = static_cast<uint16_t>((g_palette[i] >> 8) | (g_palette[i] << 8));
    }
    for (int i = 0; i < 16; ++i) {
        const uint8_t q = static_cast<uint8_t>(i * 17);
        g_palette16[i] = g_palette[q];
    }
    g_tables_ready = true;
}

const char *sceneName(Scene scene) {
    switch (scene) {
    case Scene::Plasma: return "plasma";
    case Scene::Interference: return "interference";
    case Scene::Cellular: return "cellular";
    case Scene::Feedback: return "feedback";
    }
    return "unknown";
}

bool parseScene(const char *name, Scene *scene) {
    if (!name || !scene) return false;
    if (strcasecmp(name, "plasma") == 0) *scene = Scene::Plasma;
    else if (strcasecmp(name, "interference") == 0) *scene = Scene::Interference;
    else if (strcasecmp(name, "cellular") == 0 || strcasecmp(name, "life") == 0) *scene = Scene::Cellular;
    else if (strcasecmp(name, "feedback") == 0) *scene = Scene::Feedback;
    else return false;
    return true;
}

bool allocateDemoState(DemoState *state, Scene scene) {
    if (!state) return false;
    releaseDemoState(state);
    state->cell_a = static_cast<uint8_t *>(heap_caps_malloc(kCellBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    state->cell_b = static_cast<uint8_t *>(heap_caps_malloc(kCellBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if (scene == Scene::Feedback) {
        state->feedback_a = static_cast<uint8_t *>(heap_caps_malloc(kFeedbackBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
        state->feedback_b = static_cast<uint8_t *>(heap_caps_malloc(kFeedbackBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    }
    if (!state->cell_a || !state->cell_b ||
        (scene == Scene::Feedback && (!state->feedback_a || !state->feedback_b))) {
        releaseDemoState(state);
        return false;
    }
    state->allocated = true;
    resetDemoState(state, 0x51a7e123U);
    return true;
}

void releaseDemoState(DemoState *state) {
    if (!state) return;
    if (state->cell_a) heap_caps_free(state->cell_a);
    if (state->cell_b) heap_caps_free(state->cell_b);
    if (state->feedback_a) heap_caps_free(state->feedback_a);
    if (state->feedback_b) heap_caps_free(state->feedback_b);
    memset(state, 0, sizeof(*state));
}

void resetDemoState(DemoState *state, uint32_t seed) {
    if (!state || !state->allocated) return;
    state->cell_seed = seed ? seed : 0x6d2b79f5U;
    memset(state->cell_a, 0, kCellBytes);
    memset(state->cell_b, 0, kCellBytes);
    if (state->feedback_a) memset(state->feedback_a, 0, kFeedbackBytes);
    if (state->feedback_b) memset(state->feedback_b, 0, kFeedbackBytes);
    for (int y = 0; y < kCellH; ++y) {
        for (int x = 0; x < kCellW; ++x) {
            state->cell_seed ^= state->cell_seed << 13;
            state->cell_seed ^= state->cell_seed >> 17;
            state->cell_seed ^= state->cell_seed << 5;
            packedSet(state->cell_a, (kCellW + 7) / 8, x, y,
                      static_cast<uint8_t>((state->cell_seed >> 28) == 0));
        }
    }
    if (state->feedback_a) {
        for (int y = 0; y < kFeedbackH; ++y) {
            for (int x = 0; x < kFeedbackW; ++x) {
                const int dx = x - kFeedbackW / 2;
                const int dy = y - kFeedbackH / 2;
                const int radius2 = dx * dx + dy * dy;
                const int ring = (radius2 / 16 + ((x * 13 + y * 7) & 31)) & 255;
                state->feedback_a[y * kFeedbackW + x] = static_cast<uint8_t>(ring);
            }
        }
    }
    state->frame = 0;
    state->prefetched = false;
}

void advanceDemoState(DemoState *state, Scene scene) {
    if (!state || !state->allocated) return;
    if (scene == Scene::Cellular) {
        if (g_fast_simulation) lifeBitsStep(state->cell_a, state->cell_b, kCellW, kCellH);
        else lifePackedStep(state->cell_a, state->cell_b, kCellW, kCellH);
        uint8_t *tmp = state->cell_a;
        state->cell_a = state->cell_b;
        state->cell_b = tmp;
    } else if (scene == Scene::Feedback && state->feedback_a && state->feedback_b) {
        if(g_fast_simulation) feedbackFastStep(state->feedback_a, state->feedback_b, kFeedbackW, kFeedbackH, state->frame);
        else feedbackStep(state->feedback_a, state->feedback_b, kFeedbackW, kFeedbackH, state->frame);
        uint8_t *tmp = state->feedback_a;
        state->feedback_a = state->feedback_b;
        state->feedback_b = tmp;
    }
    ++state->frame;
}

void prepareStateForRender(DemoState *state, Scene scene, bool background) {
    if(!background || !state->prefetched) advanceDemoState(state,scene);
}

void commitPrefetchedState(DemoState *state, Scene scene) {
    if(scene==Scene::Cellular) { uint8_t *t=state->cell_a;state->cell_a=state->cell_b;state->cell_b=t; }
    else { uint8_t *t=state->feedback_a;state->feedback_a=state->feedback_b;state->feedback_b=t; }
    ++state->frame;
    state->prefetched=true;
}

void renderDirectMath(uint16_t *dst, int x, int y, int w, int h, uint32_t phase) {
    initTables();
    for (int row = 0; row < h; ++row) {
        const float fy = kTau * static_cast<float>((y + row + phase) & 255) / 256.0f;
        for (int col = 0; col < w; ++col) {
            const float fx = kTau * static_cast<float>((x + col + phase * 3U) & 255) / 256.0f;
            const float s = sinf(fx) + sinf(fy) + sinf((fx + fy) * 0.5f);
            const uint8_t index = static_cast<uint8_t>(128 + static_cast<int>(s * 40.0f));
            dst[row * w + col] = paletteAt(index);
        }
    }
}

void renderLutQ15(uint16_t *dst, int x, int y, int w, int h, uint32_t phase) {
    initTables();
    for (int row = 0; row < h; ++row) {
        const int py = (y + row + static_cast<int>(phase)) & 255;
        for (int col = 0; col < w; ++col) {
            const int px = (x + col + static_cast<int>(phase * 3U)) & 255;
            const int pxy = (px + py) >> 1;
            const int32_t sum = static_cast<int32_t>(g_sin_q15[px]) +
                                static_cast<int32_t>(g_sin_q15[py]) +
                                static_cast<int32_t>(g_sin_q15[pxy]);
            const uint8_t index = static_cast<uint8_t>(128 + (sum >> 10));
            dst[row * w + col] = paletteAt(index);
        }
    }
}

void renderInterference(uint16_t *dst, int x, int y, int w, int h, uint32_t phase) {
    initTables();
    for (int row = 0; row < h; ++row) {
        const int py = (y + row + static_cast<int>(phase)) & 255;
        for (int col = 0; col < w; ++col) {
            const int px = (x + col - static_cast<int>(phase * 2U)) & 255;
            const int diag = (px * 3 + py * 5 + static_cast<int>(phase)) & 255;
            const int waves = static_cast<int>(g_sin_q15[px]) +
                              static_cast<int>(g_sin_q15[py]) +
                              (static_cast<int>(g_sin_q15[diag]) >> 1);
            const uint8_t index = static_cast<uint8_t>(128 + (waves >> 9));
            dst[row * w + col] = paletteAt(index);
        }
    }
}

void renderRgb565(uint16_t *dst, int x, int y, int w, int h, Scene scene,
                  const DemoState *state, uint32_t frame) {
    initTables();
    switch (scene) {
    case Scene::Plasma:
        renderLutQ15(dst, x, y, w, h, frame);
        break;
    case Scene::Interference:
        renderInterference(dst, x, y, w, h, frame);
        break;
    case Scene::Cellular:
        renderCellular(dst, x, y, w, h, state);
        break;
    case Scene::Feedback:
        renderFeedback(dst, x, y, w, h, state);
        break;
    }
}

void expandIndexed(const uint8_t *src, uint16_t *dst, size_t pixels) {
    initTables();
    for (size_t i = 0; i < pixels; ++i) dst[i] = g_palette[src[i]];
}

void setFastSimulation(bool enabled) { g_fast_simulation = enabled; }

void renderFast(uint16_t *dst, int x, int y, int w, int h, Scene scene,
                const DemoState *state, uint32_t frame, bool wire_order) {
    const uint16_t *palette = wire_order ? g_wire_palette : g_palette;
    const uint32_t phase = frame & 255U;
    for (int row = 0; row < h; ++row) {
        uint16_t *out = dst + row * w;
        const int yy = y + row;
        if (scene == Scene::Cellular || scene == Scene::Feedback) {
            if ((yy & 1) && row > 0) { memcpy(out, out - w, w * sizeof(uint16_t)); continue; }
            const uint8_t *field = scene == Scene::Cellular
                ? state->cell_a + (yy >> 1) * 20
                : state->feedback_a + (yy >> 1) * 160;
            int col = 0;
            if(scene == Scene::Cellular) {
                while(col < w) {
                    const int cx = (x + col) >> 1;
                    const uint16_t color = palette[((field[cx >> 3] >> (cx & 7)) & 1U) ? 220 : 3];
                    out[col] = color;
                    if(((x+col)&1)==0 && col+1<w) out[++col] = color;
                    ++col;
                }
            } else {
                while(col < w) {
                    const uint16_t color = palette[field[(x+col)>>1]];
                    out[col] = color;
                    if(((x+col)&1)==0 && col+1<w) out[++col] = color;
                    ++col;
                }
            }
        } else {
            const int py = (yy + phase) & 255;
            const int sy = g_sin_q15[py];
            if(scene == Scene::Plasma) {
                uint8_t px = static_cast<uint8_t>(x + phase * 3U);
                for(int col=0;col<w;++col,++px) {
                    const int value = 128 + ((int(g_sin_q15[px]) + sy + int(g_sin_q15[(int(px)+py)>>1])) >> 10);
                    out[col] = palette[static_cast<uint8_t>(value)];
                }
            } else {
                uint8_t px = static_cast<uint8_t>(x - phase * 2U);
                uint8_t diag = static_cast<uint8_t>(px * 3 + py * 5 + phase);
                for(int col=0;col<w;++col,++px,diag=static_cast<uint8_t>(diag+3)) {
                    const int value = 128 + ((int(g_sin_q15[px]) + sy + (int(g_sin_q15[diag]) >> 1)) >> 9);
                    out[col] = palette[static_cast<uint8_t>(value)];
                }
            }
        }
    }
}

void expandPacked4(const uint8_t *src, uint16_t *dst, size_t pixels) {
    initTables();
    for (size_t i = 0; i < pixels; ++i) {
        const uint8_t packed = src[i >> 1];
        const uint8_t index = (i & 1U) ? static_cast<uint8_t>(packed & 15U)
                                       : static_cast<uint8_t>(packed >> 4);
        const uint16_t a = g_palette16[index];
        const uint16_t b = g_palette16[(index + 1U) & 15U];
        dst[i] = lerp565(a, b, static_cast<uint8_t>((i * 73U + 19U) & 255U));
    }
}

void blend565(const uint16_t *a, const uint16_t *b, uint16_t *dst,
              size_t pixels, uint8_t weight_0_to_16) {
    const uint32_t wb = weight_0_to_16 > 16 ? 16 : weight_0_to_16;
    const uint32_t wa = 16U - wb;
    for (size_t i = 0; i < pixels; ++i) {
        const uint32_t ca = a[i], cb = b[i];
        const uint32_t r = ((((ca >> 11) & 31U) * wa + ((cb >> 11) & 31U) * wb) >> 4) & 31U;
        const uint32_t g = ((((ca >> 5) & 63U) * wa + ((cb >> 5) & 63U) * wb) >> 4) & 63U;
        const uint32_t blue = (( (ca & 31U) * wa + (cb & 31U) * wb) >> 4) & 31U;
        dst[i] = static_cast<uint16_t>((r << 11) | (g << 5) | blue);
    }
}

void blendPacked565(const uint16_t *a, const uint16_t *b, uint16_t *dst,
                    size_t pixels, uint8_t weight_0_to_16) {
    const uint32_t wb = weight_0_to_16 > 16 ? 16 : weight_0_to_16;
    const uint32_t wa = 16U - wb;
    for(size_t i=0;i<pixels;++i) {
        const uint32_t ca=a[i], cb=b[i];
        const uint32_t rb=(((ca&0xf81fU)*wa+(cb&0xf81fU)*wb)>>4)&0xf81fU;
        const uint32_t g=(((ca&0x07e0U)*wa+(cb&0x07e0U)*wb)>>4)&0x07e0U;
        dst[i]=static_cast<uint16_t>(rb|g);
    }
}

void lifeByteStep(const uint8_t *src, uint8_t *dst, int w, int h) {
    for (int y = 0; y < h; ++y) {
        const int ym = (y == 0) ? h - 1 : y - 1;
        const int yp = (y + 1 == h) ? 0 : y + 1;
        for (int x = 0; x < w; ++x) {
            const int xm = (x == 0) ? w - 1 : x - 1;
            const int xp = (x + 1 == w) ? 0 : x + 1;
            const int neighbors = src[ym * w + xm] + src[ym * w + x] + src[ym * w + xp] +
                                  src[y * w + xm] + src[y * w + xp] +
                                  src[yp * w + xm] + src[yp * w + x] + src[yp * w + xp];
            const uint8_t alive = src[y * w + x];
            dst[y * w + x] = static_cast<uint8_t>((neighbors == 3) || (alive && neighbors == 2));
        }
    }
}

void lifePackedStep(const uint8_t *src, uint8_t *dst, int w, int h) {
    const int stride = (w + 7) / 8;
    memset(dst, 0, static_cast<size_t>(stride) * h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int neighbors = cellAt(src, stride, w, h, x - 1, y - 1) +
                                  cellAt(src, stride, w, h, x, y - 1) +
                                  cellAt(src, stride, w, h, x + 1, y - 1) +
                                  cellAt(src, stride, w, h, x - 1, y) +
                                  cellAt(src, stride, w, h, x + 1, y) +
                                  cellAt(src, stride, w, h, x - 1, y + 1) +
                                  cellAt(src, stride, w, h, x, y + 1) +
                                  cellAt(src, stride, w, h, x + 1, y + 1);
            const uint8_t alive = cellAt(src, stride, w, h, x, y);
            packedSet(dst, stride, x, y,
                      static_cast<uint8_t>((neighbors == 3) || (alive && neighbors == 2)));
        }
    }
}

void feedbackStep(const uint8_t *src, uint8_t *dst, int w, int h, uint32_t phase) {
    for (int y = 0; y < h; ++y) {
        const int ym = (y == 0) ? h - 1 : y - 1;
        const int yp = (y + 1 == h) ? 0 : y + 1;
        for (int x = 0; x < w; ++x) {
            const int xm = (x == 0) ? w - 1 : x - 1;
            const int xp = (x + 1 == w) ? 0 : x + 1;
            const int center = src[y * w + x];
            const int sum = center * 4 + src[ym * w + x] + src[yp * w + x] +
                            src[y * w + xm] + src[y * w + xp];
            int value = sum >> 3;
            if (((static_cast<uint32_t>(x * 17 + y * 31) + phase * 13U) & 4095U) < 5U) value += 128;
            dst[y * w + x] = sat8(value - 1);
        }
    }
}

void feedbackFastStep(const uint8_t *src, uint8_t *dst, int w, int h, uint32_t phase) {
    if(w<3) { feedbackStep(src,dst,w,h,phase); return; }
    for(int y=0;y<h;++y) {
        const uint8_t *up=src+(y==0 ? h-1 : y-1)*w;
        const uint8_t *mid=src+y*w;
        const uint8_t *down=src+(y+1==h ? 0 : y+1)*w;
        uint8_t *out=dst+y*w;
        auto edge = [&](int x,int left,int right) {
            const int sum=mid[x]*4+up[x]+down[x]+mid[left]+mid[right];
            int value=(sum>>3)-1;
            if(((static_cast<uint32_t>(x*17+y*31)+phase*13U)&4095U)<5U) value+=128;
            out[x]=sat8(value);
        };
        edge(0,w-1,1);
        uint32_t noise=static_cast<uint32_t>(y*31+17)+phase*13U;
        int left=mid[0],center=mid[1];
        for(int x=1;x<w-1;++x,noise+=17U) {
            const int right=mid[x+1];
            const int sum=center*4+up[x]+down[x]+left+right;
            int value=(sum>>3)-1;
            if((noise&4095U)<5U) value+=128;
            out[x]=sat8(value);
            left=center;center=right;
        }
        edge(w-1,w-2,0);
    }
}

void oscillatorFloat(int16_t *dst, size_t n, uint32_t phase) {
    initTables();
    for (size_t i = 0; i < n; ++i) {
        const float angle = kTau * static_cast<float>((phase + static_cast<uint32_t>(i * 3U)) & 4095U) / 4096.0f;
        const float sample = sinf(angle);
        dst[i] = static_cast<int16_t>(lrintf(sample * 32767.0f));
    }
}

void oscillatorQ15(int16_t *dst, size_t n, uint32_t phase) {
    initTables();
    uint32_t p = (phase & 4095U) << 20;
    constexpr uint32_t step = (3U << 20);
    for (size_t i = 0; i < n; ++i) {
        const uint8_t index = static_cast<uint8_t>(p >> 24);
        const uint32_t fraction = (p >> 16) & 255U;
        const int32_t a = g_sin_q15[index];
        const int32_t b = g_sin_q15[static_cast<uint8_t>(index + 1U)];
        dst[i] = static_cast<int16_t>(a + (((b - a) * static_cast<int32_t>(fraction) + 128) >> 8));
        p += step;
    }
}

uint32_t checksum32(const void *data, size_t bytes) {
    const uint8_t *p = static_cast<const uint8_t *>(data);
    uint32_t hash = 2166136261U;
    for (size_t i = 0; i < bytes; ++i) hash = (hash ^ p[i]) * 16777619U;
    return hash;
}

} // namespace vl
