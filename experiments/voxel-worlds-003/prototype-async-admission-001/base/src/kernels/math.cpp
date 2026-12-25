#include "visions/kernels/math.h"
#include <algorithm>
#include <cmath>

namespace visions::kernels {
uint32_t phaseFromTurns(double turns) {
  if (!std::isfinite(turns)) return 0;
  const double unit = turns - std::floor(turns);
  if (unit >= 1.0) return UINT32_MAX; // negative sub-ulp turns can round to 1.
  return static_cast<uint32_t>(unit * 4294967296.0);
}
void sineLineReference(int16_t* dst, size_t count, uint32_t phase, uint32_t step) {
  for (size_t i = 0; i < count; ++i, phase += step)
    dst[i] = static_cast<int16_t>(std::lround(std::sin(double(phase) * (kTau / 4294967296.0)) * 32767.0));
}
void sineLineLookup(int16_t* dst, size_t count, uint32_t phase, uint32_t step) {
  for (size_t i = 0; i < count; ++i, phase += step) dst[i] = sineQ15(phase);
}
void sineLineBranchless(int16_t* dst, size_t count, uint32_t phase, uint32_t step) {
  for (size_t i = 0; i < count; ++i, phase += step) dst[i] = sineQ15Branchless(phase);
}
void sineLineUnrolled(int16_t* dst, size_t count, uint32_t phase, uint32_t step) {
  size_t i = 0;
  for (; count - i >= 4; i += 4) {
    dst[i] = sineQ15(phase); phase += step;
    dst[i + 1] = sineQ15(phase); phase += step;
    dst[i + 2] = sineQ15(phase); phase += step;
    dst[i + 3] = sineQ15(phase); phase += step;
  }
  for (; i < count; ++i, phase += step) dst[i] = sineQ15(phase);
}
void Rotation::reset(uint32_t phase, uint32_t increment) {
  const double a = double(phase) * (kTau / 4294967296.0);
  const double d = double(increment) * (kTau / 4294967296.0);
  cosine = static_cast<float>(std::cos(a)); sine = static_cast<float>(std::sin(a));
  cosine_step = static_cast<float>(std::cos(d)); sine_step = static_cast<float>(std::sin(d));
}
float Rotation::next() {
  const float result = sine;
  const float new_cosine = cosine * cosine_step - sine * sine_step;
  sine = sine * cosine_step + cosine * sine_step;
  cosine = new_cosine;
  return result;
}
uint16_t scale565Reference(uint16_t pixel, unsigned gain) {
  const unsigned r = (pixel >> 11) * gain / 256;
  const unsigned g = ((pixel >> 5) & 63u) * gain / 256;
  const unsigned b = (pixel & 31u) * gain / 256;
  return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}
uint16_t blend565(uint16_t a, uint16_t b, unsigned alpha) {
  const unsigned inv = 255 - alpha;
  const unsigned r = ((a >> 11) * inv + (b >> 11) * alpha + 127) / 255;
  const unsigned g = (((a >> 5) & 63u) * inv + ((b >> 5) & 63u) * alpha + 127) / 255;
  const unsigned bl = ((a & 31u) * inv + (b & 31u) * alpha + 127) / 255;
  return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
}
uint16_t blend565Packed(uint16_t a, uint16_t b, unsigned alpha) {
  const unsigned inverse = 255u - alpha;
  const uint32_t a_rb = ((uint32_t(a) & 0xf800u) << 5) | (a & 31u);
  const uint32_t b_rb = ((uint32_t(b) & 0xf800u) << 5) | (b & 31u);
  // Each weighted channel numerator is <=31*255. Bias and correction
  // remain below 2^16 per lane, so they cannot carry into the next channel.
  const uint32_t biased_rb = a_rb * inverse + b_rb * alpha + 0x00800080u;
  const uint32_t rb = (biased_rb + ((biased_rb >> 8) & 0x00ff00ffu)) >> 8;
  const unsigned biased_g = ((a >> 5) & 63u) * inverse + ((b >> 5) & 63u) * alpha + 128u;
  const unsigned green = (biased_g + (biased_g >> 8)) >> 8;
  return static_cast<uint16_t>(((rb >> 5) & 0xf800u) | (green << 5) | (rb & 31u));
}
void decay565Reference(const uint16_t* in, uint16_t* out, size_t n, unsigned gain) {
  for (size_t i = 0; i < n; ++i) out[i] = scale565Reference(in[i], gain);
}
void decay565Packed(const uint16_t* in, uint16_t* out, size_t n, unsigned gain) {
  for (size_t i = 0; i < n; ++i) out[i] = scale565(in[i], gain);
}
uint8_t bilinear8(const uint8_t* field, int w, int h, int xq, int yq) {
  xq = std::max(0, std::min(xq, (w - 1) * 256));
  yq = std::max(0, std::min(yq, (h - 1) * 256));
  const int x = xq / 256, y = yq / 256;
  const int xx = std::min(x + 1, w - 1), yy = std::min(y + 1, h - 1);
  const unsigned u = static_cast<unsigned>(xq & 255), v = static_cast<unsigned>(yq & 255);
  const unsigned a = field[y * w + x] * (256 - u) + field[y * w + xx] * u;
  const unsigned b = field[yy * w + x] * (256 - u) + field[yy * w + xx] * u;
  return static_cast<uint8_t>((a * (256 - v) + b * v + 32768) >> 16);
}
uint8_t bilinear8Reference(const uint8_t* field, int w, int h, int xq, int yq) {
  const double x = std::max(0.0, std::min(double(xq) / 256, double(w - 1)));
  const double y = std::max(0.0, std::min(double(yq) / 256, double(h - 1)));
  const int a = static_cast<int>(x), b = static_cast<int>(y);
  const double u = x - a, v = y - b;
  const int c = std::min(a + 1, w - 1), d = std::min(b + 1, h - 1);
  const double t = field[b * w + a] * (1 - u) + field[b * w + c] * u;
  const double bt = field[d * w + a] * (1 - u) + field[d * w + c] * u;
  return static_cast<uint8_t>(std::floor(t * (1 - v) + bt * v + 0.5));
}
void paletteExpand(const uint8_t* indices, uint16_t* out, size_t n, const uint16_t* palette) {
  for (size_t i = 0; i < n; ++i) out[i] = palette[indices[i]];
}
void diffuse8Reference(const uint8_t* in, uint8_t* out, int w, int h) {
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    unsigned s = 4u * in[y * w + x];
    if (x) s += in[y * w + x - 1];
    if (x + 1 < w) s += in[y * w + x + 1];
    if (y) s += in[(y - 1) * w + x];
    if (y + 1 < h) s += in[(y + 1) * w + x];
    out[y * w + x] = static_cast<uint8_t>(s / 8u);
  }
}
void diffuse8Rows(const uint8_t* in, uint8_t* out, int w, int h) {
  if (w < 3 || h < 3) { diffuse8Reference(in, out, w, h); return; }
  for (int y = 0; y < h; ++y) {
    const uint8_t* row = in + y * w;
    uint8_t* dst = out + y * w;
    const uint8_t* a = y ? row - w : nullptr;
    const uint8_t* b = y + 1 < h ? row + w : nullptr;
    if (a && b) {
      for (int x = 1; x + 1 < w; ++x)
        dst[x] = static_cast<uint8_t>((4u * row[x] + row[x - 1] + row[x + 1] + a[x] + b[x]) / 8u);
    } else {
      for (int x = 1; x + 1 < w; ++x)
        dst[x] = static_cast<uint8_t>((4u * row[x] + row[x - 1] + row[x + 1] + (a ? a[x] : 0) + (b ? b[x] : 0)) / 8u);
    }
    dst[0] = static_cast<uint8_t>((4u * row[0] + row[1] + (a ? a[0] : 0) + (b ? b[0] : 0)) / 8u);
    const int x = w - 1;
    dst[x] = static_cast<uint8_t>((4u * row[x] + row[x - 1] + (a ? a[x] : 0) + (b ? b[x] : 0)) / 8u);
  }
}
static unsigned neighbours(const uint8_t* in, int w, int h, int x, int y) {
  unsigned s = 0;
  for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
    const int xx = x + dx, yy = y + dy;
    if ((dx || dy) && xx >= 0 && xx < w && yy >= 0 && yy < h) s += in[yy * w + xx];
  }
  return s;
}
void life8Reference(const uint8_t* in, uint8_t* out, int w, int h) {
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const unsigned s = neighbours(in, w, h, x, y);
    out[y * w + x] = static_cast<uint8_t>(s == 3 || (s == 2 && in[y * w + x]));
  }
}
void life8Rows(const uint8_t* in, uint8_t* out, int w, int h) {
  if (w < 3 || h < 3) { life8Reference(in, out, w, h); return; }
  for (int y = 0; y < h; ++y) {
    const uint8_t* row = in + y * w;
    uint8_t* dst = out + y * w;
    if (y && y + 1 < h) {
      const uint8_t* a = row - w;
      const uint8_t* b = row + w;
      unsigned left = a[0] + row[0] + b[0];
      unsigned middle = a[1] + row[1] + b[1];
      for (int x = 1; x + 1 < w; ++x) {
        const unsigned right = a[x + 1] + row[x + 1] + b[x + 1];
        const unsigned s = left + middle + right - row[x];
        dst[x] = static_cast<uint8_t>(s == 3 || (s == 2 && row[x]));
        left = middle; middle = right;
      }
    } else {
      for (int x = 1; x + 1 < w; ++x) {
        const unsigned s = neighbours(in, w, h, x, y);
        dst[x] = static_cast<uint8_t>(s == 3 || (s == 2 && row[x]));
      }
    }
    for (const int x : {0, w - 1}) {
      const unsigned s = neighbours(in, w, h, x, y);
      dst[x] = static_cast<uint8_t>(s == 3 || (s == 2 && row[x]));
    }
  }
}
void lifePacked32(const uint32_t* in, uint32_t* out, int words, int h) {
  for (int y = 0; y < h; ++y) for (int word = 0; word < words; ++word) {
    uint32_t b0 = 0, b1 = 0, b2 = 0, b3 = 0;
    const auto add = [&](uint32_t mask) {
      const uint32_t c0 = b0 & mask; b0 ^= mask;
      const uint32_t c1 = b1 & c0; b1 ^= c0;
      const uint32_t c2 = b2 & c1; b2 ^= c1;
      b3 ^= c2;
    };
    for (int dy = -1; dy <= 1; ++dy) {
      const int yy = y + dy;
      if (yy < 0 || yy >= h) continue;
      const uint32_t* row = in + yy * words;
      const uint32_t c = row[word];
      add((c << 1) | (word ? row[word - 1] >> 31 : 0u));
      add((c >> 1) | (word + 1 < words ? row[word + 1] << 31 : 0u));
      if (dy) add(c);
    }
    const uint32_t two_or_three = b1 & ~b2 & ~b3;
    out[y * words + word] = two_or_three & (b0 | in[y * words + word]);
  }
}
void packLife32(const uint8_t* in, uint32_t* out, int w, int h) {
  const int words = w / 32;
  for (int y = 0; y < h; ++y) for (int x = 0; x < words; ++x) {
    uint32_t v = 0;
    for (int bit = 0; bit < 32; ++bit) v |= uint32_t(in[y * w + x * 32 + bit] != 0) << bit;
    out[y * words + x] = v;
  }
}
void unpackLife32(const uint32_t* in, uint8_t* out, int w, int h) {
  const int words = w / 32;
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
    out[y * w + x] = static_cast<uint8_t>((in[y * words + x / 32] >> (x & 31)) & 1u);
}
void advectAoS(Particle* p, size_t n, float dt) {
  for (size_t i = 0; i < n; ++i) { p[i].x += dt * p[i].vx; p[i].y += dt * p[i].vy; }
}
void advectSoA(float* x, float* y, const float* vx, const float* vy, size_t n, float dt) {
  for (size_t i = 0; i < n; ++i) { x[i] += dt * vx[i]; y[i] += dt * vy[i]; }
}
} // namespace visions::kernels
