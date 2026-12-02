#include "material_cockpit.h"

namespace vl {
namespace {

struct Point { int16_t x; int16_t y; };

constexpr uint16_t rgb565(unsigned r, unsigned g, unsigned b) {
  return static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

constexpr uint16_t kSpace[4] = {
    rgb565(2, 5, 17), rgb565(5, 11, 30),
    rgb565(9, 18, 43), rgb565(14, 28, 59)};
constexpr uint16_t kPlanet = rgb565(50, 48, 101);
constexpr uint16_t kPlanetLit = rgb565(85, 109, 163);
constexpr uint16_t kHorizon = rgb565(23, 51, 81);
constexpr uint16_t kHorizonLit = rgb565(44, 87, 118);
constexpr uint16_t kHull0 = rgb565(8, 14, 27);
constexpr uint16_t kHull1 = rgb565(17, 30, 50);
constexpr uint16_t kHull2 = rgb565(29, 47, 67);
constexpr uint16_t kHull3 = rgb565(48, 68, 84);
constexpr uint16_t kCyan = rgb565(27, 201, 232);
constexpr uint16_t kBlue = rgb565(31, 100, 218);
constexpr uint16_t kGreen = rgb565(56, 206, 118);
constexpr uint16_t kAmber = rgb565(241, 151, 52);
constexpr uint16_t kViolet = rgb565(106, 83, 184);

inline uint32_t hash2(uint32_t x, uint32_t y) {
  uint32_t h = x * 0x9e3779b1u ^ y * 0x85ebca77u;
  h ^= h >> 16;
  h *= 0x7feb352du;
  h ^= h >> 15;
  h *= 0x846ca68bu;
  return h ^ (h >> 16);
}

void drawSpan(uint16_t* dst, int x0, int width, int y, int left, int right,
              uint16_t color) {
  if (left > right) { const int swap = left; left = right; right = swap; }
  const int x1 = x0 + width;
  if (right < x0 || left >= x1) return;
  if (left < x0) left = x0;
  if (right >= x1) right = x1 - 1;
  uint16_t* out = dst + static_cast<size_t>(y) * static_cast<size_t>(width) +
                   static_cast<size_t>(left - x0);
  for (int x = left; x <= right; ++x) *out++ = color;
}

void drawPolygon(uint16_t* dst, int x0, int y0, int width, int rows,
                 const Point* points, int count, uint16_t color) {
  const int yEnd = y0 + rows;
  for (int y = y0; y < yEnd; ++y) {
    int intersections[8];
    int found = 0;
    for (int i = 0; i < count; ++i) {
      const Point& a = points[i];
      const Point& b = points[(i + 1) % count];
      const int ymin = a.y < b.y ? a.y : b.y;
      const int ymax = a.y < b.y ? b.y : a.y;
      if (a.y == b.y || y < ymin || y >= ymax || found >= 8) continue;
      const int dx = static_cast<int>(b.x) - a.x;
      const int dy = static_cast<int>(b.y) - a.y;
      intersections[found++] = static_cast<int>(a.x) +
          (dx * (y - a.y)) / dy;
    }
    if (found < 2) continue;
    for (int i = 1; i < found; ++i) {
      const int v = intersections[i];
      int j = i - 1;
      while (j >= 0 && intersections[j] > v) {
        intersections[j + 1] = intersections[j];
        --j;
      }
      intersections[j + 1] = v;
    }
    drawSpan(dst, x0, width, y - y0, intersections[0],
             intersections[found - 1], color);
  }
}

void drawDisk(uint16_t* dst, int x0, int y0, int width, int rows,
              int cx, int cy, int radius, uint16_t color) {
  const int firstY = cy - radius > y0 ? cy - radius : y0;
  const int lastY = cy + radius < y0 + rows ? cy + radius : y0 + rows - 1;
  const int rr = radius * radius;
  for (int y = firstY; y <= lastY; ++y) {
    const int dy = y - cy;
    const int remain = rr - dy * dy;
    if (remain < 0) continue;
    int dx = 0;
    while ((dx + 1) * (dx + 1) <= remain) ++dx;
    drawSpan(dst, x0, width, y - y0, cx - dx, cx + dx, color);
  }
}

void drawVista(uint16_t* dst, int x0, int y0, int width, int rows,
               uint32_t tick) {
  const int yEnd = y0 + rows;
  for (int y = y0; y < yEnd; ++y) {
    unsigned band = static_cast<unsigned>(y >> 5);
    if (band > 3u) band = 3u;
    uint16_t* out = dst + static_cast<size_t>(y - y0) * width;
    for (int x = 0; x < width; ++x) out[x] = kSpace[band];
  }

  // A single distant body and two overlapping terrain silhouettes give the
  // window a view with scale and parallax, without any HUD-like linework.
  const int planetX = 195 + static_cast<int>((tick >> 3) & 7u) - 3;
  const int planetY = 81 + static_cast<int>((tick >> 4) & 3u) - 1;
  drawDisk(dst, x0, y0, width, rows, planetX, planetY, 31, kPlanet);
  drawDisk(dst, x0, y0, width, rows, planetX - 8, planetY - 6, 22, kPlanetLit);

  static const Point ridgeBack[] = {
      {0, 131}, {22, 125}, {51, 127}, {81, 113}, {105, 119},
      {133, 106}, {159, 116}, {184, 110}, {211, 121}, {242, 111},
      {271, 119}, {298, 106}, {320, 116}, {320, 168}, {0, 168}};
  static const Point ridgeFront[] = {
      {0, 147}, {31, 139}, {62, 144}, {91, 132}, {116, 139},
      {148, 126}, {177, 135}, {206, 126}, {238, 140}, {269, 129},
      {296, 137}, {320, 132}, {320, 172}, {0, 172}};
  drawPolygon(dst, x0, y0, width, rows, ridgeBack,
              static_cast<int>(sizeof(ridgeBack) / sizeof(ridgeBack[0])), kHorizon);
  drawPolygon(dst, x0, y0, width, rows, ridgeFront,
              static_cast<int>(sizeof(ridgeFront) / sizeof(ridgeFront[0])), kHorizonLit);

  // Sparse stellar flecks drift at two speeds to imply depth rather than a
  // repeated patterned backdrop.
  for (uint32_t i = 0; i < 42; ++i) {
    const uint32_t h = hash2(i + 31u, i * 7u + 13u);
    const int baseX = static_cast<int>(h % 320u);
    const int x = (baseX - static_cast<int>((tick >> ((i & 1u) + 4u)) & 63u) + 320) % 320;
    const int y = 10 + static_cast<int>((h >> 9) % 105u);
    if (x >= x0 && x < x0 + width && y >= y0 && y < y0 + rows) {
      const uint16_t c = ((h >> 20) & 3u) == 0u ? kCyan : kHull3;
      dst[static_cast<size_t>(y - y0) * width + static_cast<size_t>(x - x0)] = c;
    }
  }
}

void drawCockpit(uint16_t* dst, int x0, int y0, int width, int rows,
                 uint32_t tick) {
  static const Point leftCanopy[] = {{0, 0}, {28, 0}, {76, 120}, {116, 176}, {0, 207}};
  static const Point leftBevel[] = {{28, 0}, {42, 0}, {87, 123}, {76, 120}};
  static const Point rightCanopy[] = {{292, 0}, {320, 0}, {320, 207}, {204, 176}, {244, 120}};
  static const Point rightBevel[] = {{278, 0}, {292, 0}, {244, 120}, {233, 123}};
  static const Point canopyTop[] = {{0, 0}, {320, 0}, {320, 22}, {0, 22}};
  static const Point lowerHull[] = {{0, 181}, {60, 168}, {111, 177}, {209, 177},
                                    {260, 168}, {320, 181}, {320, 240}, {0, 240}};
  static const Point sill[] = {{54, 168}, {266, 168}, {286, 187}, {34, 187}};
  static const Point console[] = {{105, 179}, {215, 179}, {253, 240}, {67, 240}};
  static const Point consoleTop[] = {{105, 179}, {215, 179}, {226, 195}, {94, 195}};
  static const Point leftConsole[] = {{0, 191}, {83, 177}, {96, 216}, {56, 240}, {0, 240}};
  static const Point rightConsole[] = {{320, 191}, {237, 177}, {224, 216}, {264, 240}, {320, 240}};
  static const Point nose[] = {{138, 192}, {182, 192}, {198, 240}, {122, 240}};
  static const Point leftRail[] = {{54, 154}, {65, 158}, {33, 192}, {24, 188}};
  static const Point rightRail[] = {{266, 154}, {277, 158}, {296, 188}, {287, 192}};

  drawPolygon(dst, x0, y0, width, rows, canopyTop, 4, kHull0);
  drawPolygon(dst, x0, y0, width, rows, leftCanopy, 5, kHull1);
  drawPolygon(dst, x0, y0, width, rows, leftBevel, 4, kHull2);
  drawPolygon(dst, x0, y0, width, rows, rightCanopy, 5, kHull1);
  drawPolygon(dst, x0, y0, width, rows, rightBevel, 4, kHull2);
  drawPolygon(dst, x0, y0, width, rows, lowerHull, 8, kHull0);
  drawPolygon(dst, x0, y0, width, rows, sill, 4, kHull2);
  drawPolygon(dst, x0, y0, width, rows, console, 4, kHull1);
  drawPolygon(dst, x0, y0, width, rows, consoleTop, 4, kHull3);
  drawPolygon(dst, x0, y0, width, rows, leftConsole, 5, kHull2);
  drawPolygon(dst, x0, y0, width, rows, rightConsole, 5, kHull2);
  drawPolygon(dst, x0, y0, width, rows, nose, 4, kHull1);
  drawPolygon(dst, x0, y0, width, rows, leftRail, 4, kCyan);
  drawPolygon(dst, x0, y0, width, rows, rightRail, 4, kBlue);

  // A handful of physical indicator lamps, with no text, labels, reticle, or
  // repeated test-pattern marks.
  const unsigned phase = tick >> 2;
  drawDisk(dst, x0, y0, width, rows, 72, 209, 3,
           (phase & 1u) ? kGreen : kCyan);
  drawDisk(dst, x0, y0, width, rows, 248, 207, 3,
           (phase & 2u) ? kAmber : kGreen);
  drawDisk(dst, x0, y0, width, rows, 160, 220, 4,
           (phase & 4u) ? kViolet : kCyan);

  // Low-energy reflections catch the canopy edges without forming a target
  // marker or a full-screen graphic overlay.
  if ((tick & 15u) < 8u) {
    static const Point reflection[] = {{80, 146}, {93, 153}, {104, 169}, {98, 169}};
    drawPolygon(dst, x0, y0, width, rows, reflection, 4, kBlue);
  }
}

}  // namespace

void renderCockpitScene(uint16_t* dst, int x0, int y0, int width, int rows,
                        uint32_t tick) {
  if (!dst || width <= 0 || rows <= 0 || x0 < 0 || y0 < 0 ||
      x0 > kCockpitSceneWidth - width ||
      y0 > kCockpitSceneHeight - rows) return;
  drawVista(dst, x0, y0, width, rows, tick);
  drawCockpit(dst, x0, y0, width, rows, tick);
}

size_t cockpitSceneStateBytes() { return 0; }

}  // namespace vl
