#include "visions/population/fluid.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace visions;
using namespace visions::population;
constexpr int W = 64, H = 48, N = W * H;
constexpr double pi = 3.141592653589793238462643383279502884;
constexpr uint32_t seed = 0x50524f4au;
void require(bool condition, const char* reason) { if (!condition) throw std::runtime_error(reason); }
struct Statistics {
  double divergence_rms = 0, divergence_mean = 0, kinetic_mean = 0;
  double mean_u = 0, mean_v = 0;
};
template<class T> Statistics statistics(const std::vector<T>& u, const std::vector<T>& v) {
  Statistics out;
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    const int at = y * W + x, left = y * W + (x + W - 1) % W;
    const int above = ((y + H - 1) % H) * W + x;
    const double du = double(u[at]) - double(u[left]);
    const double dv = double(v[at]) - double(v[above]);
    const double divergence = du + dv;
    out.divergence_rms += divergence * divergence; out.divergence_mean += divergence;
    out.kinetic_mean += (double(u[at]) * u[at] + double(v[at]) * v[at]) / 2;
    out.mean_u += u[at]; out.mean_v += v[at];
  }
  out.divergence_rms = std::sqrt(out.divergence_rms / N); out.divergence_mean /= N;
  out.kinetic_mean /= N; out.mean_u /= N; out.mean_v /= N;
  return out;
}
// Independent host oracle: double planes, modulo neighbours and explicit
// synchronous copy-back on every sweep. No production row helper is reused.
void doubleProject(std::vector<double>& u, std::vector<double>& v,
                   std::vector<double>& pressure, unsigned iterations) {
  std::vector<double> divergence(N), next(N);
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    const int at = y * W + x;
    divergence[at] = u[at] - u[y * W + (x + W - 1) % W]
                   + v[at] - v[((y + H - 1) % H) * W + x];
  }
  for (unsigned iteration = 0; iteration < iterations; ++iteration) {
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      const int at = y * W + x;
      double sum = 0;
      for (int sign : {-1, 1}) {
        sum += pressure[y * W + (x + W + sign) % W];
        sum += pressure[((y + H + sign) % H) * W + x];
      }
      next[at] = pressure[at] / 3.0 + (sum - divergence[at]) / 6.0;
    }
    pressure = next;
  }
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    const int at = y * W + x;
    u[at] -= pressure[y * W + (x + 1) % W] - pressure[at];
    v[at] -= pressure[((y + 1) % H) * W + x] - pressure[at];
  }
}
struct Fixture {
  const char* name;
  int mode_x = 0, mode_y = 0;
  bool analytic = false, uniform = false, zero = false;
  double warm_fraction = 0, pressure_offset = 0;
};
struct Inputs { std::vector<float> u, v, pressure; std::vector<double> potential; };
Inputs makeInputs(const Fixture& fixture) {
  Inputs in{std::vector<float>(N),std::vector<float>(N),std::vector<float>(N),std::vector<double>(N)};
  if (fixture.analytic) {
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
      in.potential[y * W + x] = std::cos(2 * pi * (double(fixture.mode_x * x) / W + double(fixture.mode_y * y) / H));
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
      const int at = y * W + x;
      in.u[at] = float(in.potential[y * W + (x + 1) % W] - in.potential[at]);
      in.v[at] = float(in.potential[((y + 1) % H) * W + x] - in.potential[at]);
      in.pressure[at] = float(fixture.pressure_offset + fixture.warm_fraction * in.potential[at]);
    }
  } else if (fixture.uniform || fixture.zero) {
    std::fill(in.u.begin(), in.u.end(), fixture.zero ? 0.0f : 0.75f);
    std::fill(in.v.begin(), in.v.end(), fixture.zero ? 0.0f : -0.5f);
    std::fill(in.pressure.begin(), in.pressure.end(), float(fixture.pressure_offset));
  } else {
    uint32_t random = seed;
    for (int i = 0; i < N; ++i) {
      in.u[i] = float(random32(random) & 65535u) / 32768.0f - 1;
      in.v[i] = float(random32(random) & 65535u) / 32768.0f - 1;
    }
  }
  return in;
}
struct Result {
  Statistics initial, projected, double_projected;
  double residual_ratio = 0, energy_ratio = 0, pressure_mean = 0;
  double oracle_velocity_error = 0, oracle_pressure_error = 0;
  double eigenvalue = 0, expected_response = 0, measured_response = 0;
  double analytic_pressure_error = 0;
  uint64_t input_hash = 0, pressure_hash = 0;
};
Result run(const Fixture& fixture, unsigned iterations) {
  const Inputs in = makeInputs(fixture);
  Result out; out.initial = statistics(in.u, in.v);
  out.input_hash = hashBytes(in.v.data(), N * sizeof(float), hashBytes(in.u.data(), N * sizeof(float)));
  std::vector<float> u(N + 1, 8192), v(u), pressure(u), divergence(u), scratch(u);
  std::copy(in.u.begin(), in.u.end(), u.begin()); std::copy(in.v.begin(), in.v.end(), v.begin());
  std::copy(in.pressure.begin(), in.pressure.end(), pressure.begin());
  std::vector<double> du(in.u.begin(), in.u.end()), dv(in.v.begin(), in.v.end()), dp(in.pressure.begin(), in.pressure.end());
  doubleProject(du, dv, dp, iterations);
  out.double_projected = statistics(du, dv);
  fluidProject(u.data(), v.data(), pressure.data(), divergence.data(), scratch.data(), W, H, iterations);
  out.projected = statistics(u, v);
  out.residual_ratio = out.initial.divergence_rms ? out.projected.divergence_rms / out.initial.divergence_rms : 0;
  out.energy_ratio = out.initial.kinetic_mean ? out.projected.kinetic_mean / out.initial.kinetic_mean : 0;
  out.eigenvalue = 1 - (4 - 2 * std::cos(2 * pi * fixture.mode_x / W) - 2 * std::cos(2 * pi * fixture.mode_y / H)) / 6;
  out.expected_response = (1 - fixture.warm_fraction) * std::pow(out.eigenvalue, int(iterations));
  double inner = 0, denominator = 0;
  for (int i = 0; i < N; ++i) {
    require(std::isfinite(u[i]) && std::isfinite(v[i]) && std::isfinite(pressure[i]), "Projection produced nonfinite output");
    out.oracle_velocity_error = std::max({out.oracle_velocity_error, std::abs(double(u[i]) - du[i]), std::abs(double(v[i]) - dv[i])});
    out.oracle_pressure_error = std::max(out.oracle_pressure_error, std::abs(double(pressure[i]) - dp[i]));
    out.pressure_mean += pressure[i];
    inner += double(in.u[i]) * u[i] + double(in.v[i]) * v[i];
    denominator += double(in.u[i]) * in.u[i] + double(in.v[i]) * in.v[i];
    if (fixture.analytic) {
      const double expected = fixture.pressure_offset + (1 - out.expected_response) * in.potential[i];
      out.analytic_pressure_error = std::max(out.analytic_pressure_error, std::abs(double(pressure[i]) - expected));
    }
    if (fixture.uniform || fixture.zero)
      require(u[i] == in.u[i] && v[i] == in.v[i] && pressure[i] == in.pressure[i], "Constant velocity/pressure zero modes changed");
  }
  require(u[N] == 8192 && v[N] == 8192 && pressure[N] == 8192 && divergence[N] == 8192 && scratch[N] == 8192,
          "Projection exceeded an exact payload guard");
  out.pressure_mean /= N; out.measured_response = denominator ? inner / denominator : 0;
  out.pressure_hash = hashBytes(pressure.data(), N * sizeof(float));
  require(out.projected.kinetic_mean <= out.initial.kinetic_mean + 1e-7,
          "Projection increased kinetic energy in a cold or aligned-warm fixture");
  require(out.oracle_velocity_error < 3e-6 && out.oracle_pressure_error < 3e-6,
          "Production projection disagrees with independent double operators or retained pressure");
  if (fixture.analytic) {
    require(std::abs(out.measured_response - out.expected_response) < 4e-6, "Signed Fourier response differs from its analytic eigenvalue");
    require(std::abs(out.residual_ratio - std::abs(out.expected_response)) < 2e-5, "Fourier divergence norm differs from analytic decay");
    require(std::abs(out.energy_ratio - out.expected_response * out.expected_response) < 2e-5, "Fourier kinetic energy differs from analytic decay");
    require(out.analytic_pressure_error < 3e-6, "Retained pressure differs from the analytic warm-start recurrence");
  }
  return out;
}
void emit(const Fixture& fixture, unsigned iterations, const Result& r, std::ostream& csv) {
  std::cout << std::setprecision(17)
    << "{\"fixture\":\"" << fixture.name << "\",\"iterations\":" << iterations
    << ",\"mode_x\":" << fixture.mode_x << ",\"mode_y\":" << fixture.mode_y
    << ",\"analytic\":" << (fixture.analytic ? "true" : "false")
    << ",\"warm_fraction\":" << fixture.warm_fraction << ",\"pressure_offset\":" << fixture.pressure_offset
    << ",\"initial_divergence_rms\":" << r.initial.divergence_rms
    << ",\"final_divergence_rms\":" << r.projected.divergence_rms << ",\"residual_ratio\":" << r.residual_ratio
    << ",\"initial_kinetic_mean\":" << r.initial.kinetic_mean << ",\"final_kinetic_mean\":" << r.projected.kinetic_mean
    << ",\"energy_ratio\":" << r.energy_ratio << ",\"final_divergence_mean\":" << r.projected.divergence_mean
    << ",\"double_divergence_rms\":" << r.double_projected.divergence_rms
    << ",\"double_kinetic_mean\":" << r.double_projected.kinetic_mean
    << ",\"final_pressure_mean\":" << r.pressure_mean
    << ",\"mean_u_change\":" << r.projected.mean_u - r.initial.mean_u << ",\"mean_v_change\":" << r.projected.mean_v - r.initial.mean_v
    << ",\"oracle_velocity_max_error\":" << r.oracle_velocity_error << ",\"oracle_pressure_max_error\":" << r.oracle_pressure_error
    << ",\"analytic_pressure_max_error\":" << r.analytic_pressure_error
    << ",\"jacobi_eigenvalue\":";
  if (fixture.analytic) std::cout << r.eigenvalue; else std::cout << "null";
  std::cout << ",\"expected_signed_response\":";
  if (fixture.analytic) std::cout << r.expected_response; else std::cout << "null";
  std::cout << ",\"measured_signed_response\":" << r.measured_response
    << ",\"input_velocity_hash\":\"" << std::hex << r.input_hash
    << "\",\"retained_pressure_hash\":\"" << r.pressure_hash << std::dec << "\",\"status\":\"PASS\"}\n";
  csv << std::setprecision(17) << fixture.name << ',' << iterations << ',' << fixture.mode_x << ',' << fixture.mode_y << ','
    << fixture.warm_fraction << ',' << fixture.pressure_offset << ',' << r.initial.divergence_rms << ','
    << r.projected.divergence_rms << ',' << r.residual_ratio << ',' << r.initial.kinetic_mean << ',' << r.projected.kinetic_mean << ','
    << r.energy_ratio << ',' << r.pressure_mean << ',' << r.oracle_velocity_error << ',' << r.oracle_pressure_error << ',';
  if (fixture.analytic) csv << r.eigenvalue << ',' << r.expected_response;
  else csv << ',';
  csv << ',' << r.measured_response << ',' << r.double_projected.divergence_rms << ',' << r.double_projected.kinetic_mean << '\n';
}
} // namespace
int main(int argc, char** argv) {
  try {
    require(argc == 1 || (argc == 3 && std::string(argv[1]) == "--csv"), "Usage: population_projection [--csv FILE]");
    std::ofstream csv;
    if (argc == 3) { csv.open(argv[2]); require(bool(csv), "Could not open requested CSV"); }
    csv << "fixture,iterations,mode_x,mode_y,warm_fraction,pressure_offset,initial_divergence_rms,final_divergence_rms,residual_ratio,initial_kinetic_mean,final_kinetic_mean,energy_ratio,final_pressure_mean,oracle_velocity_max_error,oracle_pressure_max_error,jacobi_eigenvalue,expected_signed_response,measured_signed_response,double_divergence_rms,double_kinetic_mean\n";
    const Fixture fixtures[] = {
      {"random-seeded"}, {"checkerboard",32,24,true}, {"lowest-x",1,0,true},
      {"lowest-y",0,1,true}, {"lowest-diagonal",1,1,true},
      {"lowest-x-warm",1,0,true,false,false,0.25,0.375},
      {"uniform-velocity",0,0,false,true,false,0,0.375},
      {"zero-flow-pressure-gauge",0,0,false,false,true,0,0.375}
    };
    std::cout << "{\"configuration\":\"projection-spectrum\",\"width\":64,\"height\":48,\"omega\":0.66666666666666667,\"seed\":" << seed
      << ",\"kinetic_definition\":\"mean((u*u+v*v)/2)\",\"zero_initial_norm_ratios\":\"reported as zero by convention; inspect absolute norms\",\"physical\":\"NOT-RUN\"}\n";
    for (const auto& fixture : fixtures) for (unsigned iterations : {1u,5u,10u,20u,40u}) emit(fixture, iterations, run(fixture, iterations), csv);
    if (argc == 3) { csv.flush(); require(bool(csv), "Could not finish CSV output"); }
    std::cout << "{\"summary\":\"PASS\",\"fixtures\":8,\"iteration_counts\":[1,5,10,20,40],\"cases\":40,\"oracle_tolerance\":0.000003,\"physical\":\"NOT-RUN\"}\n";
    return 0;
  } catch (const std::exception& error) { std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
