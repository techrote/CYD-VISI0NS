#include "../src/material_trench.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace {

void require(bool okay, const char* message) {
  if (!okay) {
    std::fprintf(stderr, "FAIL %s\n", message);
    std::exit(1);
  }
}

uint32_t hashFrame(const std::vector<uint16_t>& pixels) {
  uint32_t hash = 2166136261U;
  for (size_t i = 0; i < pixels.size(); ++i) {
    const uint16_t pixel = pixels[i];
    hash = (hash ^ static_cast<uint8_t>(pixel & 255U)) * 16777619U;
    hash = (hash ^ static_cast<uint8_t>(pixel >> 8)) * 16777619U;
  }
  return hash;
}

unsigned differences(const std::vector<uint16_t>& a,
                     const std::vector<uint16_t>& b) {
  unsigned count = 0;
  for (size_t i = 0; i < a.size(); ++i) count += a[i] != b[i];
  return count;
}

void writePpm(const std::string& path, const std::vector<uint16_t>& frame) {
  std::ofstream ppm(path.c_str(), std::ios::binary);
  require(ppm.good(), "open PPM output");
  ppm << "P6\n" << vl::kTrenchFlightWidth << " " << vl::kTrenchFlightHeight
      << "\n255\n";
  for (size_t i = 0; i < frame.size(); ++i) {
    const uint16_t pixel = frame[i];
    const unsigned char rgb[3] = {
      static_cast<unsigned char>(((pixel >> 11) & 31U) * 255U / 31U),
      static_cast<unsigned char>(((pixel >> 5) & 63U) * 255U / 63U),
      static_cast<unsigned char>((pixel & 31U) * 255U / 31U)
    };
    ppm.write(reinterpret_cast<const char*>(rgb), 3);
  }
  require(ppm.good(), "write PPM output");
}

}  // namespace

int main(int argc, char** argv) {
  const std::string previewPrefix = argc > 1 ? argv[1] : "";
  const std::string sequencePrefix = argc > 2 ? argv[2] : "";
  const uint32_t ticks[] = {17U, 83U, 211U};
  const uint32_t expected[] = {0x984eb165U, 0x21a0c0a8U, 0x80955602U};
  const size_t pixels = static_cast<size_t>(vl::kTrenchFlightWidth) *
                        vl::kTrenchFlightHeight;
  std::printf("TRENCHCHECK begin width=%d height=%d persistent_state=%lu\n",
              vl::kTrenchFlightWidth, vl::kTrenchFlightHeight,
              static_cast<unsigned long>(vl::trenchFlightStateBytes()));
  require(vl::kTrenchFlightWidth == 320 && vl::kTrenchFlightHeight == 240,
          "native CYD resolution");
  require(vl::trenchFlightStateBytes() == vl::kTrenchFlightPatchCacheBytes,
          "only the accounted packed 2bpp patch cache persists");

  vl::TrenchFlightPose encounterPose = {0, 17U << 8};
  vl::TrenchFlightObstacle encounters[vl::kTrenchFlightObstacleCount] = {};
  vl::TrenchFlightObstacle encounterReplay[vl::kTrenchFlightObstacleCount] = {};
  vl::queryTrenchFlightObstacles(17U, encounterPose, encounters);
  vl::queryTrenchFlightObstacles(17U, encounterPose, encounterReplay);
  require(encounters[0].type == vl::kTrenchFlightGate &&
              encounters[1].type == vl::kTrenchFlightCraft &&
              encounters[2].type == vl::kTrenchFlightWallBlock &&
              encounters[3].type == vl::kTrenchFlightOverhang,
          "obstacle query order and types");
  require(encounters[0].openingWidthQ8 > 0U &&
              encounters[1].openingWidthQ8 == 0U,
          "gate opening and solid craft distinction");
  require(encounters[0].depthQ8 >= 80U * 256U &&
              encounters[0].depthQ8 <= 320U * 256U &&
              encounters[1].depthQ8 >= 70U * 256U &&
              encounters[1].depthQ8 <= 430U * 256U &&
              encounters[2].depthQ8 >= 80U * 256U &&
              encounters[2].depthQ8 <= 360U * 256U &&
              encounters[3].depthQ8 >= 80U * 256U &&
              encounters[3].depthQ8 <= 420U * 256U,
          "obstacle depth bounds");
  for (size_t i = 0; i < vl::kTrenchFlightObstacleCount; ++i) {
    std::printf("ENCOUNTER type=%u lateral_q8=%d vertical_q8=%d depth_q8=%lu opening_q8=%u\n",
                static_cast<unsigned>(encounters[i].type),
                static_cast<int>(encounters[i].lateralCenterQ8),
                static_cast<int>(encounters[i].verticalCenterQ8),
                static_cast<unsigned long>(encounters[i].depthQ8),
                static_cast<unsigned>(encounters[i].openingWidthQ8));
    require(encounters[i].lateralCenterQ8 == encounterReplay[i].lateralCenterQ8 &&
                encounters[i].verticalCenterQ8 == encounterReplay[i].verticalCenterQ8 &&
                encounters[i].depthQ8 == encounterReplay[i].depthQ8,
            "obstacle query deterministic replay");
  }
  vl::TrenchFlightPose advancedEncounterPose = {0, 18U << 8};
  vl::queryTrenchFlightObstacles(18U, advancedEncounterPose, encounterReplay);
  bool allProgressed = true;
  for (size_t i = 0; i < vl::kTrenchFlightObstacleCount; ++i) {
    allProgressed = allProgressed &&
                    encounters[i].depthQ8 != encounterReplay[i].depthQ8;
  }
  require(allProgressed,
          "forward progress advances queried encounters");
  vl::TrenchFlightPose fractionalEncounterPose = {0, (17U << 8) + 128U};
  vl::queryTrenchFlightObstacles(17U, fractionalEncounterPose, encounterReplay);
  allProgressed = true;
  for (size_t i = 0; i < vl::kTrenchFlightObstacleCount; ++i) {
    allProgressed = allProgressed &&
                    encounters[i].depthQ8 != encounterReplay[i].depthQ8;
  }
  require(allProgressed,
          "fractional Q8 progress advances projected encounters");
  vl::queryTrenchFlightObstacles(17U, encounterPose, nullptr);

  std::vector<uint16_t> full(pixels), replay(pixels), later(pixels);
  std::vector<uint16_t> poseFrame(pixels), poseReplay(pixels);
  for (unsigned sample = 0; sample < sizeof(ticks) / sizeof(ticks[0]); ++sample) {
    const uint32_t tick = ticks[sample];
    vl::renderTrenchFlight(&full[0], 0, 0, vl::kTrenchFlightWidth,
                           vl::kTrenchFlightHeight, tick);
    vl::renderTrenchFlight(&replay[0], 0, 0, vl::kTrenchFlightWidth,
                           vl::kTrenchFlightHeight, tick);
    require(full == replay, "deterministic same-tick replay");
    vl::TrenchFlightPose basePose = {
        0, (tick & 0x07ffU) << 8};
    vl::renderTrenchFlight(&poseFrame[0], 0, 0, vl::kTrenchFlightWidth,
                           vl::kTrenchFlightHeight, tick, basePose);
    require(full == poseFrame, "legacy wrapper matches explicit neutral pose");

    vl::TrenchFlightPose rightPose = {256, (tick & 0x07ffU) << 8};
    vl::renderTrenchFlight(&poseFrame[0], 0, 0, vl::kTrenchFlightWidth,
                           vl::kTrenchFlightHeight, tick, rightPose);
    const unsigned steerPixels = differences(full, poseFrame);
    std::printf("TRENCHSTEER tick=%u changed=%u/%lu\n",
                static_cast<unsigned>(tick), steerPixels,
                static_cast<unsigned long>(pixels));
    require(steerPixels > 4000U, "steering changes projected world view");
    vl::TrenchFlightPose clampedPose = {1024, (tick & 0x07ffU) << 8};
    vl::renderTrenchFlight(&poseReplay[0], 0, 0, vl::kTrenchFlightWidth,
                           vl::kTrenchFlightHeight, tick, clampedPose);
    require(poseReplay == poseFrame, "steering input clamps deterministically");

    vl::TrenchFlightPose advancedPose = {0, ((tick + 8U) & 0x07ffU) << 8};
    vl::renderTrenchFlight(&poseReplay[0], 0, 0, vl::kTrenchFlightWidth,
                           vl::kTrenchFlightHeight, tick, advancedPose);
    const unsigned progressPixels = differences(full, poseReplay);
    std::printf("TRENCHPROGRESS tick=%u changed=%u/%lu\n",
                static_cast<unsigned>(tick), progressPixels,
                static_cast<unsigned long>(pixels));
    require(progressPixels > 300U, "forward progress moves world independently");
    const uint32_t hash = hashFrame(full);
    std::printf("TRENCHHASH tick=%u fnv1a=%08x rgb565_bytes=%lu\n",
                static_cast<unsigned>(tick), hash,
                static_cast<unsigned long>(pixels * sizeof(uint16_t)));
    if (expected[sample] != 0U) require(hash == expected[sample], "frozen frame hash");

    vl::renderTrenchFlight(&later[0], 0, 0, vl::kTrenchFlightWidth,
                           vl::kTrenchFlightHeight, tick + 31U);
    const unsigned changed = differences(full, later);
    std::printf("TRENCHMOTION tick=%u changed=%u/%lu\n",
                static_cast<unsigned>(tick), changed,
                static_cast<unsigned long>(pixels));
    require(changed > 2000U, "scene visibly changes over time");

    std::vector<uint16_t> strips(pixels, 0xdeadU);
    for (int y = 0; y < vl::kTrenchFlightHeight; y += 13) {
      const int rows = std::min(13, vl::kTrenchFlightHeight - y);
      vl::renderTrenchFlight(&strips[static_cast<size_t>(y) * vl::kTrenchFlightWidth],
                             0, y, vl::kTrenchFlightWidth, rows, tick);
    }
    require(strips == full, "13-row strips equal full-frame output");

    const int cropX = 67, cropY = 39, cropW = 143, cropH = 97;
    std::vector<uint16_t> crop(static_cast<size_t>(cropW) * cropH, 0xbeefU);
    vl::renderTrenchFlight(&crop[0], cropX, cropY, cropW, cropH, tick);
    for (int y = 0; y < cropH; ++y) {
      for (int x = 0; x < cropW; ++x) {
        require(crop[static_cast<size_t>(y) * static_cast<size_t>(cropW) +
                     static_cast<size_t>(x)] ==
                    full[static_cast<size_t>(cropY + y) * vl::kTrenchFlightWidth +
                         static_cast<size_t>(cropX + x)],
                "crop equals full-frame pixels");
      }
    }
    if (!previewPrefix.empty()) {
      char suffix[32];
      const int length = std::snprintf(suffix, sizeof(suffix), "-t%03u.ppm",
                                       static_cast<unsigned>(tick));
      require(length > 0 && static_cast<size_t>(length) < sizeof(suffix),
              "sample filename is bounded");
      writePpm(previewPrefix + suffix, full);
    }
  }

  vl::TrenchFlightPose untouchedPose = {128, 0};
  vl::renderTrenchFlight(&poseFrame[0], 0, 0, vl::kTrenchFlightWidth,
                         vl::kTrenchFlightHeight, 17U, untouchedPose);
  vl::renderTrenchFlight(&poseReplay[0], 0, 0, vl::kTrenchFlightWidth,
                         vl::kTrenchFlightHeight, 17U, untouchedPose);
  require(poseFrame == poseReplay, "same-pose replay is deterministic");

  uint16_t guard[6] = {0x1234U, 0x1234U, 0x1234U,
                       0x1234U, 0x1234U, 0x1234U};
  vl::renderTrenchFlight(&guard[1], 0, 0, 0, 1, 17U);
  vl::renderTrenchFlight(&guard[1], -1, 0, 2, 2, 17U);
  vl::renderTrenchFlight(&guard[1], 319, 239, 2, 2, 17U);
  vl::renderTrenchFlight(&guard[1], 0, 0, 321, 2, 17U);
  vl::renderTrenchFlight(&guard[1], 0, 0, 2, 241, 17U);
  vl::renderTrenchFlight(nullptr, 0, 0, 2, 2, 17U);
  for (unsigned i = 0; i < 6; ++i) require(guard[i] == 0x1234U,
                                             "invalid args preserve guards");

  if (!sequencePrefix.empty()) {
    for (unsigned sample = 0; sample < 24U; ++sample) {
      const uint32_t tick = 17U + sample * 4U;
      vl::renderTrenchFlight(&full[0], 0, 0, vl::kTrenchFlightWidth,
                             vl::kTrenchFlightHeight, tick);
      char suffix[64];
      const int length = std::snprintf(suffix, sizeof(suffix), "-t%03u.ppm",
                                       static_cast<unsigned>(tick));
      require(length > 0 && static_cast<size_t>(length) < sizeof(suffix),
              "sequence filename is bounded");
      writePpm(sequencePrefix + suffix, full);
    }
    std::printf("TRENCHSEQUENCE frames=24 ticks=17..109 step=4 prefix=%s\n",
                sequencePrefix.c_str());
  }
  std::puts("TRENCHCHECK PASS");
  return 0;
}
