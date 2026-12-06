#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace visions {
// Parse a complete, bounded ASCII line without allocation or partial commands.
// UART framing is deliberately separate so the same parser is host-qualified.
enum class CommandKind : uint8_t {
  Status, Stop, Scene, Preset, Palette, Parameters, Cap, Pipeline, Parallel,
  Bench, Kernels, Hud, Pause, Reset, Next, Previous, Help, Damage, Transport, Compute, Model, Horizon, Prepare,
  Batch, BenchSteps, Trace
};
struct Command {
  CommandKind kind = CommandKind::Status;
  uint32_t request_id = 0;
  uint32_t value = 0;
  float x = 0, y = 0;
  char scene[48]{};
};
// Request ids are optional: "@123 scene gate". Unsigned values are decimal,
// parameters are finite decimal values in [0,1]. No signs, hex or trailing data
// are accepted for integer fields. The output is changed only on success.
bool parseCommand(std::string_view text, Command& output, const char*& error);
} // namespace visions
