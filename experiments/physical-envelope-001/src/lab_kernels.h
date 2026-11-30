#pragma once

#include <cstddef>
#include <cstdint>

namespace vl {

enum class Scene : uint8_t { Plasma, Interference, Cellular, Feedback };

struct DemoState {
    uint8_t *cell_a = nullptr;
    uint8_t *cell_b = nullptr;
    uint8_t *feedback_a = nullptr;
    uint8_t *feedback_b = nullptr;
    uint32_t cell_seed = 0;
    uint32_t frame = 0;
    bool cellular_packed = true;
    bool allocated = false;
    bool prefetched = false; // Next displayed state already prepared by background simulation.
};

void initTables();
const char *sceneName(Scene scene);
bool parseScene(const char *name, Scene *scene);
bool allocateDemoState(DemoState *state, Scene scene);
void releaseDemoState(DemoState *state);
void resetDemoState(DemoState *state, uint32_t seed);
void advanceDemoState(DemoState *state, Scene scene);
void prepareStateForRender(DemoState *state, Scene scene, bool background);
// Caller must finish the worker writing b before committing; a stays immutable until then.
void commitPrefetchedState(DemoState *state, Scene scene);
void renderRgb565(uint16_t *dst, int x, int y, int w, int h, Scene scene,
                  const DemoState *state, uint32_t frame);
// Pixel-exact reference equivalent; optional output already in LCD byte order.
void renderFast(uint16_t *dst, int x, int y, int w, int h, Scene scene,
                const DemoState *state, uint32_t frame, bool wire_order);
void setFastSimulation(bool enabled);

void renderDirectMath(uint16_t *dst, int x, int y, int w, int h, uint32_t phase);
void renderLutQ15(uint16_t *dst, int x, int y, int w, int h, uint32_t phase);
void renderInterference(uint16_t *dst, int x, int y, int w, int h, uint32_t phase);
void expandIndexed(const uint8_t *src, uint16_t *dst, size_t pixels);
void expandPacked4(const uint8_t *src, uint16_t *dst, size_t pixels);
void blend565(const uint16_t *a, const uint16_t *b, uint16_t *dst,
              size_t pixels, uint8_t weight_0_to_16);
void blendPacked565(const uint16_t *a, const uint16_t *b, uint16_t *dst,
                    size_t pixels, uint8_t weight_0_to_16);
void lifeByteStep(const uint8_t *src, uint8_t *dst, int w, int h);
void lifePackedStep(const uint8_t *src, uint8_t *dst, int w, int h);
void feedbackStep(const uint8_t *src, uint8_t *dst, int w, int h, uint32_t phase);
void feedbackFastStep(const uint8_t *src, uint8_t *dst, int w, int h, uint32_t phase);
void oscillatorFloat(int16_t *dst, size_t n, uint32_t phase);
void oscillatorQ15(int16_t *dst, size_t n, uint32_t phase);
uint32_t checksum32(const void *data, size_t bytes);

} // namespace vl
