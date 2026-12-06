#include "visions/population/fluid.h"
#include <algorithm>
#include <cstring>

namespace visions { namespace population {
namespace {
// The closure and every referenced plane stay alive until the synchronous
// executor returns. Pointer swaps occur only after that barrier. No heap state
// is created, and every callback writes exclusively to its destination rows.
template<class Function> void dispatch(ComputeExecutor* compute, int rows, Function function) {
  if (compute) compute->forRows(unsigned(rows), [](void* context, unsigned begin, unsigned end) {
    (*static_cast<Function*>(context))(begin, end);
  }, &function);
  else function(0, unsigned(rows));
}
int wrap(int index, int size) {
  while (index < 0) index += size;
  while (index >= size) index -= size;
  return index;
}
template<class T> float sample(const T* field, int width, int height, float x, float y) {
  int ix = int(x), iy = int(y);
  if (float(ix) > x) --ix;
  if (float(iy) > y) --iy;
  const float fx = x - float(ix), fy = y - float(iy);
  ix = wrap(ix, width); iy = wrap(iy, height);
  const int nx = ix + 1 < width ? ix + 1 : 0, ny = iy + 1 < height ? iy + 1 : 0;
  const float a = float(field[iy * width + ix]), b = float(field[iy * width + nx]);
  const float c = float(field[ny * width + ix]), d = float(field[ny * width + nx]);
  const float top = a + (b - a) * fx, bottom = c + (d - c) * fx;
  return top + (bottom - top) * fy;
}
} // namespace
void fluidAdvectVelocity(const float* u, const float* v, float* next_u, float* next_v,
                         int width, int height, float dt, float retention, ComputeExecutor* compute) {
  dispatch(compute, height, [&](unsigned begin, unsigned end) {
    for (int y = int(begin); y < int(end); ++y) {
      const int row = y * width, above = (y ? y - 1 : height - 1) * width;
      const int below = (y + 1 < height ? y + 1 : 0) * width;
      for (int x = 0; x < width; ++x) {
        const int xm = x ? x - 1 : width - 1, xp = x + 1 < width ? x + 1 : 0;
        const int at = row + x;
        const float vy_at_u = (v[at] + v[row + xp] + v[above + x] + v[above + xp]) * 0.25f;
        const float ux_at_v = (u[at] + u[row + xm] + u[below + x] + u[below + xm]) * 0.25f;
        next_u[at] = sample(u, width, height, float(x) - dt * u[at], float(y) - dt * vy_at_u) * retention;
        next_v[at] = sample(v, width, height, float(x) - dt * ux_at_v, float(y) - dt * v[at]) * retention;
      }
    }
  });
}
void fluidAdvectDye(const uint8_t* dye, const float* u, const float* v, uint8_t* next,
                    int width, int height, float dt, float retention, ComputeExecutor* compute) {
  dispatch(compute, height, [&](unsigned begin, unsigned end) {
    for (int y = int(begin); y < int(end); ++y) {
      const int row = y * width, above = (y ? y - 1 : height - 1) * width;
      for (int x = 0; x < width; ++x) {
        const int at = row + x, xm = x ? x - 1 : width - 1;
        const float ux = (u[at] + u[row + xm]) * 0.5f;
        const float vy = (v[at] + v[above + x]) * 0.5f;
        const float value = sample(dye, width, height, float(x) - dt * ux, float(y) - dt * vy) * retention;
        next[at] = uint8_t(std::max(0, std::min(255, int(value))));
      }
    }
  });
}
void fluidAdvectDyeCorrected(const uint8_t* dye, const float* u, const float* v,
                             uint8_t* next, float* predictor, int width, int height,
                             float dt, float retention, ComputeExecutor* compute) {
  dispatch(compute, height, [&](unsigned begin, unsigned end) {
    for (int y = int(begin); y < int(end); ++y) {
      const int row = y * width, above = (y ? y - 1 : height - 1) * width;
      for (int x = 0; x < width; ++x) {
        const int at = row + x, xm = x ? x - 1 : width - 1;
        const float ux = (u[at] + u[row + xm]) * 0.5f, vy = (v[at] + v[above + x]) * 0.5f;
        predictor[at] = sample(dye, width, height, float(x) - dt * ux, float(y) - dt * vy);
      }
    }
  });
  dispatch(compute, height, [&](unsigned begin, unsigned end) {
    for (int y = int(begin); y < int(end); ++y) {
      const int row = y * width, above = (y ? y - 1 : height - 1) * width;
      for (int x = 0; x < width; ++x) {
        const int at = row + x, xm = x ? x - 1 : width - 1;
        const float ux = (u[at] + u[row + xm]) * 0.5f, vy = (v[at] + v[above + x]) * 0.5f;
        const float back = sample(predictor, width, height, float(x) + dt * ux, float(y) + dt * vy);
        const float departure_x = float(x) - dt * ux, departure_y = float(y) - dt * vy;
        int sx = int(departure_x), sy = int(departure_y);
        if (float(sx) > departure_x) --sx;
        if (float(sy) > departure_y) --sy;
        sx = wrap(sx, width); sy = wrap(sy, height);
        const int nx = sx + 1 < width ? sx + 1 : 0, ny = sy + 1 < height ? sy + 1 : 0;
        const unsigned a = dye[sy * width + sx], b = dye[sy * width + nx], c = dye[ny * width + sx], d = dye[ny * width + nx];
        const float minimum = float(std::min(std::min(a, b), std::min(c, d)));
        const float maximum = float(std::max(std::max(a, b), std::max(c, d)));
        const float corrected = std::max(minimum, std::min(maximum, predictor[at] + (float(dye[at]) - back) * 0.5f));
        next[at] = uint8_t(std::max(0, std::min(255, int(corrected * retention))));
      }
    }
  });
}
void fluidDivergence(const float* u, const float* v, float* divergence, int width, int height, ComputeExecutor* compute) {
  dispatch(compute, height, [&](unsigned begin, unsigned end) {
    for (int y = int(begin); y < int(end); ++y) {
      const int row = y * width, above = (y ? y - 1 : height - 1) * width;
      for (int x = 0; x < width; ++x) {
        const int at = row + x, left = row + (x ? x - 1 : width - 1);
        divergence[at] = u[at] - u[left] + v[at] - v[above + x];
      }
    }
  });
}
void fluidProject(float* u, float* v, float* pressure, float* divergence, float* scratch,
                  int width, int height, unsigned iterations, ComputeExecutor* compute) {
  fluidDivergence(u, v, divergence, width, height, compute);
  float* current = pressure; float* next = scratch;
  for (unsigned iteration = 0; iteration < iterations; ++iteration) {
    dispatch(compute, height, [&](unsigned begin, unsigned end) {
      for (int y = int(begin); y < int(end); ++y) {
        const int row = y * width, above = (y ? y - 1 : height - 1) * width;
        const int below = (y + 1 < height ? y + 1 : 0) * width;
        for (int x = 0; x < width; ++x) {
          const int at = row + x, left = row + (x ? x - 1 : width - 1), right = row + (x + 1 < width ? x + 1 : 0);
          const float candidate = (current[left] + current[right] + current[above + x] + current[below + x] - divergence[at]) * 0.25f;
          next[at] = current[at] + (candidate - current[at]) * (2.0f / 3.0f);
        }
      }
    });
    std::swap(current, next);
  }
  dispatch(compute, height, [&](unsigned begin, unsigned end) {
    for (int y = int(begin); y < int(end); ++y) {
      const int row = y * width, below = (y + 1 < height ? y + 1 : 0) * width;
      for (int x = 0; x < width; ++x) {
        const int at = row + x, right = row + (x + 1 < width ? x + 1 : 0);
        u[at] -= current[right] - current[at]; v[at] -= current[below + x] - current[at];
      }
    }
  });
  if (current != pressure) std::memcpy(pressure, current, size_t(width * height) * sizeof(float));
}
}} // namespace visions::population
