// Included inside compare_interference.cpp's private model namespace.
// This is a host-only, bounded quality experiment. It changes no live scene.
constexpr unsigned MotionFrames = 24;
struct ErrorSum {
  uint64_t squared = 0, absolute = 0, count = 0;
  int64_t signed_sum = 0;
  int maximum = 0;
  void add(int error) {
    squared += uint64_t(error * error); absolute += unsigned(std::abs(error));
    signed_sum += error; ++count; maximum = std::max(maximum, std::abs(error));
  }
};
struct Regression {
  uint64_t worse = 0, count = 0;
  int maximum = 0, baseline_error = 0, candidate_error = 0, pixel = 0, neighbor = -1;
  unsigned frame = 0;
  void add(int candidate, int baseline, unsigned f, int p, int adjacent = -1) {
    const int delta = std::abs(candidate) - std::abs(baseline);
    worse += delta > 0; ++count;
    if (delta > maximum) {
      maximum = delta; baseline_error = baseline; candidate_error = candidate;
      pixel = p; neighbor = adjacent; frame = f;
    }
  }
};
struct MotionStats {
  ErrorSum spatial, temporal, boundary;
  Regression spatial_regression, temporal_regression, boundary_regression;
  std::array<uint64_t, MotionFrames> frame_squared{}, temporal_squared{}, boundary_squared{};
  std::array<int, MotionFrames> frame_maximum{}, temporal_maximum{}, boundary_maximum{};
  uint64_t sequence_hash = 14695981039346656037ull;
};
using Edge = std::pair<int, int>;

std::vector<Edge> patchBoundary(const Patches& hard) {
  std::vector<uint8_t> mask(Pixels);
  for (const auto& patch : hard.patches) {
    for (int y = 0; y < patch.width; ++y) for (int x = 0; x < patch.width; ++x) {
      if (patch.weights[y * patch.width + x]) mask[(patch.y + y) * kWidth + patch.x + x] = 1;
    }
  }
  std::vector<Edge> edges;
  for (int y = 0; y < kHeight; ++y) for (int x = 0; x < kWidth; ++x) {
    const int i = y * kWidth + x;
    if (x + 1 < kWidth && mask[i] != mask[i + 1]) edges.emplace_back(i, i + 1);
    if (y + 1 < kHeight && mask[i] != mask[i + kWidth]) edges.emplace_back(i, i + kWidth);
  }
  require(!edges.empty(), "source patch has a bounded perimeter");
  return edges;
}

void observeMotion(MotionStats& stats, unsigned frame, const std::vector<uint8_t>& image,
    const std::vector<uint8_t>& previous, const std::vector<uint8_t>& oracle,
    const std::vector<uint8_t>& previous_oracle, const std::vector<Edge>& edges,
    const std::vector<uint8_t>& baseline, const std::vector<uint8_t>& previous_baseline) {
  ErrorSum spatial, temporal, boundary;
  for (int i = 0; i < Pixels; ++i) {
    const int error = int(image[i]) - oracle[i];
    const int baseline_error = int(baseline[i]) - oracle[i];
    spatial.add(error); stats.spatial.add(error);
    stats.spatial_regression.add(error, baseline_error, frame, i);
    if (frame) {
      const int change_error = error - (int(previous[i]) - previous_oracle[i]);
      temporal.add(change_error); stats.temporal.add(change_error);
      stats.temporal_regression.add(change_error,
        baseline_error - (int(previous_baseline[i]) - previous_oracle[i]), frame, i);
    }
  }
  for (const auto& edge : edges) {
    const int error = (int(image[edge.first]) - image[edge.second]) -
      (int(oracle[edge.first]) - oracle[edge.second]);
    boundary.add(error); stats.boundary.add(error);
    const int baseline_error = (int(baseline[edge.first]) - baseline[edge.second]) -
      (int(oracle[edge.first]) - oracle[edge.second]);
    stats.boundary_regression.add(error, baseline_error, frame, edge.first, edge.second);
  }
  stats.frame_squared[frame] = spatial.squared; stats.frame_maximum[frame] = spatial.maximum;
  stats.temporal_squared[frame] = temporal.squared; stats.temporal_maximum[frame] = temporal.maximum;
  stats.boundary_squared[frame] = boundary.squared; stats.boundary_maximum[frame] = boundary.maximum;
  stats.sequence_hash = hashBytes(image.data(), image.size(), stats.sequence_hash);
}

void printRegression(const char* name, const Regression& value) {
  std::printf(",\"%s\":{\"count\":%llu,\"worsened\":%llu,\"maximum_delta\":%d,\"frame\":%u,\"pixel\":%d,\"neighbor\":%d,\"baseline_signed_error\":%d,\"candidate_signed_error\":%d}",
    name, (unsigned long long)value.count, (unsigned long long)value.worse, value.maximum,
    value.frame, value.pixel, value.neighbor, value.baseline_error, value.candidate_error);
}

// Unquantized distances are invariant during each fixed-seed trajectory. This
// host-only cache preserves the original double oracle's operation order while
// avoiding repeated hypot calls in thousands of reference images.
struct MotionOracle {
  const Geometry& geometry;
  std::vector<double> distances;
  explicit MotionOracle(const Geometry& g) : geometry(g), distances(size_t(g.count) * Pixels) {
    for (int y = 0; y < kHeight; ++y) for (int x = 0; x < kWidth; ++x)
      for (int s = 0; s < g.count; ++s)
        distances[(y * kWidth + x) * g.count + s] = std::hypot(x - g.sources[s].x, y - g.sources[s].y);
  }
  void render(const Phase& phase, std::vector<uint8_t>& output) const {
    for (int i = 0; i < Pixels; ++i) {
      double sum = 0;
      for (int s = 0; s < geometry.count; ++s) {
        const double distance = distances[i * geometry.count + s];
        sum += std::sin((distance * 128 * phase.scale - phase.phase[s]) * (kTau / 4294967296.0)) *
          32767 * phase.amplitude[s];
      }
      const int wave = int(sum) / (geometry.count * 256);
      output[i] = static_cast<uint8_t>(present((wave / 128) * phase.contrast / 256, geometry.preset));
    }
  }
};

void printError(const char* name, const ErrorSum& error) {
  require(error.count > 0, "nonempty motion metric");
  std::printf(",\"%s\":{\"count\":%llu,\"squared\":%llu,\"absolute\":%llu,\"signed\":%lld,\"rms\":%.12g,\"mean_absolute\":%.12g,\"maximum\":%d}",
    name, (unsigned long long)error.count, (unsigned long long)error.squared,
    (unsigned long long)error.absolute, (long long)error.signed_sum,
    std::sqrt(double(error.squared) / double(error.count)), double(error.absolute) / double(error.count), error.maximum);
}

template<class T> void printMotionArray(const char* name, const std::array<T, MotionFrames>& values) {
  std::printf(",\"%s\":[", name);
  for (unsigned i = 0; i < MotionFrames; ++i) std::printf("%s%llu", i ? "," : "", (unsigned long long)values[i]);
  std::printf("]");
}

void liveAnchor(const Geometry& geometry, Parameters controls, const Grid& grid) {
  size_t count = 0; const auto* info = kernelSceneInfo(count);
  require(count > 1, "live anchor metadata");
  std::vector<uint8_t> memory(info[1].state_bytes), expected(Pixels);
  std::vector<uint16_t> actual(Pixels);
  Arena arena(memory.data(), memory.size()); std::unique_ptr<Scene> scene(createKernelScene(1));
  require(scene && scene->init(arena, geometry.seed, geometry.preset), "seed anchor initializes");
  FrameContext frame; frame.params = controls;
  for (unsigned step = 0; step < 180; ++step) scene->update(frame);
  Palette palette; for (unsigned i = 0; i < 256; ++i) palette.colors[i] = i;
  for (int y = 0; y < kHeight; ++y) {
    grid.row(y, expected.data() + y * kWidth);
    scene->renderSpan(0, y, kWidth, actual.data() + y * kWidth, {palette, controls});
  }
  for (int i = 0; i < Pixels; ++i) require(actual[i] == expected[i], "additional seed matches actual live scene");
}

int motionAssessment(const std::filesystem::path& output) {
  constexpr std::array<uint32_t, 6> seeds{{0u, 1u, 0x12345678u, 0x89abcdefu, 0xdeadbeefu, UINT32_MAX}};
  constexpr std::array<Parameters, 5> controls{{{0,0}, {.5f,.5f}, {1,1}, {1,0}, {0,1}}};
  const uint32_t first_increment = phaseFromTurns(double(1.0f / 60.0f) * .18);
  std::printf("{\"kind\":\"motion_identity\",\"scope\":\"HOST_NATIVE_QUALITY\",\"physical\":\"NOT-RUN\",\"frames_per_trajectory\":%u,\"seeds\":[0,1,305419896,2309737967,3735928559,4294967295],\"boundary\":\"horizontal and vertical pairs crossing hard radius4 mask\",\"temporal\":\"difference of consecutive intensity differences versus double\",\"phase\":\"Q32 closed form at fixed float dt1/60\"}\n", MotionFrames);
  std::vector<uint8_t> oracle(Pixels), previous_oracle(Pixels), reference_check(Pixels);
  std::array<std::vector<uint8_t>, 4> images, previous;
  for (auto& image : images) image.resize(Pixels);
  for (auto& image : previous) image.resize(Pixels);
  unsigned trajectories = 0, anchors = 0, phase_checks = 0;
  for (unsigned preset = 0; preset < 3; ++preset) for (uint32_t seed : seeds) {
    Geometry geometry(preset, seed); Grid four(geometry, 4), three(geometry, 3);
    const MotionOracle reference_renderer(geometry);
    Patches hard(geometry, 4, false), feather(geometry, 4, true);
    const auto edges = patchBoundary(hard);
    std::array<Candidate, 4> candidates{{{"grid4-selected", &four, nullptr, {}, {}},
      {"patch4-hard", &four, &hard, {}, {}}, {"patch4-feather", &four, &feather, {}, {}},
      {"grid3-compensated", &three, nullptr, {}, {}}}};
    const uint32_t first_wrap = uint32_t((uint64_t(UINT32_MAX) - seed) / first_increment + 1);
    const std::array<uint32_t, 3> starts{{180u, first_wrap > 12u ? first_wrap - 12u : 0u, 4000000000u}};
    for (const auto parameter : controls) {
      four.prepare(parameter); three.prepare(parameter);
      const Phase anchor(geometry, parameter, 180);
      four.update(anchor); liveAnchor(geometry, parameter, four); ++anchors;
      reference(geometry, anchor, reference_check); reference_renderer.render(anchor, oracle);
      require(reference_check == oracle, "cached double oracle matches original oracle pixel exactly");
      for (unsigned window = 0; window < starts.size(); ++window) {
        ++trajectories; std::array<MotionStats, 4> stats{};
        Phase preceding(geometry, parameter, starts[window]);
        for (unsigned frame = 0; frame < MotionFrames; ++frame) {
          const uint32_t step = starts[window] + frame;
          const Phase phase(geometry, parameter, step);
          if (frame) for (int source = 0; source < geometry.count; ++source) {
            const uint32_t increment = phaseFromTurns(double(1.0f / 60.0f) * (.18 * double(source + 3) / 3.0));
            require(phase.phase[source] - preceding.phase[source] == increment, "consecutive Q32 phases cross wrap continuously");
            ++phase_checks;
          }
          preceding = phase;
          reference_renderer.render(phase, oracle); four.update(phase); three.update(phase);
          hard.update(phase); feather.update(phase);
          const bool demo = preset == 1 && seed == 0xdeadbeefu && parameter.x == 1 && parameter.y == 1;
          const std::string stem = "prism-deadbeef-w" + std::to_string(window) + "-f" + std::to_string(frame);
          if (demo) writePgm(output / (stem + "-reference.pgm"), oracle);
          for (unsigned index = 0; index < candidates.size(); ++index) render(candidates[index], images[index]);
          for (unsigned index = 0; index < candidates.size(); ++index) {
            observeMotion(stats[index], frame, images[index], previous[index], oracle, previous_oracle, edges, images[0], previous[0]);
            if (demo) writePgm(output / (stem + "-" + candidates[index].name + ".pgm"), images[index]);
          }
          for (unsigned index = 0; index < candidates.size(); ++index) previous[index].swap(images[index]);
          previous_oracle.swap(oracle);
        }
        for (unsigned index = 0; index < candidates.size(); ++index) {
          const auto& s = stats[index];
          std::printf("{\"kind\":\"motion_quality\",\"preset\":%u,\"seed\":%u,\"frequency\":%.1f,\"contrast\":%.1f,\"window\":%u,\"first_update\":%u,\"frames\":%u,\"boundary_edges\":%zu,\"candidate\":\"%s\",\"sequence_hash\":\"%016llx\"",
            preset, seed, double(parameter.x), double(parameter.y), window, starts[window], MotionFrames, edges.size(), candidates[index].name.c_str(), (unsigned long long)s.sequence_hash);
          printError("spatial", s.spatial); printError("temporal", s.temporal); printError("boundary", s.boundary);
          printRegression("spatial_regression", s.spatial_regression);
          printRegression("temporal_regression", s.temporal_regression);
          printRegression("boundary_regression", s.boundary_regression);
          printMotionArray("frame_squared", s.frame_squared); printMotionArray("temporal_squared", s.temporal_squared);
          printMotionArray("boundary_squared", s.boundary_squared); printMotionArray("frame_maximum", s.frame_maximum);
          printMotionArray("temporal_maximum", s.temporal_maximum); printMotionArray("boundary_maximum", s.boundary_maximum);
          std::puts("}");
        }
      }
    }
  }
  std::printf("{\"kind\":\"motion_qualification\",\"pass\":true,\"trajectories\":%u,\"unique_reference_frames\":%u,\"candidate_frames\":%u,\"additional_live_anchors\":%u,\"live_pixel_comparisons\":%llu,\"phase_checks\":%u}\n",
    trajectories, trajectories * MotionFrames, trajectories * MotionFrames * 4,
    anchors, (unsigned long long)anchors * Pixels, phase_checks);
  return 0;
}

uint32_t replayUnsigned(const char* text) {
  char* end = nullptr; errno = 0;
  const unsigned long long value = std::strtoull(text, &end, 0);
  require(errno == 0 && end != text && *end == '\0' && value <= UINT32_MAX, "replay unsigned argument");
  return static_cast<uint32_t>(value);
}
float replayControl(const char* text) {
  char* end = nullptr; errno = 0;
  const double value = std::strtod(text, &end);
  require(errno == 0 && end != text && *end == '\0' && std::isfinite(value) && value >= 0 && value <= 1,
    "replay normalized control");
  return static_cast<float>(value);
}
int replayMotionFrame(const std::filesystem::path& output, unsigned preset, uint32_t seed,
    Parameters controls, uint32_t step) {
  require(preset < 3, "replay preset");
  Geometry geometry(preset, seed); Grid four(geometry, 4), three(geometry, 3);
  Patches hard(geometry, 4, false), feather(geometry, 4, true);
  four.prepare(controls); three.prepare(controls);
  std::array<Candidate, 4> candidates{{{"grid4-selected", &four, nullptr, {}, {}},
    {"patch4-hard", &four, &hard, {}, {}}, {"patch4-feather", &four, &feather, {}, {}},
    {"grid3-compensated", &three, nullptr, {}, {}}}};
  std::vector<uint8_t> image(Pixels);
  for (unsigned previous = 0; previous < 2; ++previous) {
    const Phase phase(geometry, controls, previous && step ? step - 1 : step);
    const std::string prefix = previous ? "previous-" : "current-";
    reference(geometry, phase, image); writePgm(output / (prefix + "reference.pgm"), image);
    four.update(phase); three.update(phase); hard.update(phase); feather.update(phase);
    for (const auto& candidate : candidates) { render(candidate, image); writePgm(output / (prefix + candidate.name + ".pgm"), image); }
  }
  std::printf("{\"kind\":\"motion_replay\",\"pass\":true,\"preset\":%u,\"seed\":%u,\"frequency\":%.9g,\"contrast\":%.9g,\"update\":%u}\n",
    preset, seed, double(controls.x), double(controls.y), step);
  return 0;
}
