#include "shader_textures.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace optics_full_sine {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_exact_div255 {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_combined {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_phase_narrow {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}
namespace optics_full_sine_phase_narrow {
void renderRows(shader_textures::Effect, uint16_t*, int, int,
                const shader_textures::Controls&, uint32_t);
}

struct Case {
  std::string name;
  shader_textures::Effect effect;
  int first_row;
  int row_count;
  shader_textures::Controls controls;
  uint32_t frame;
  std::string file;
};

static bool parseCase(const std::string& line, Case* result) {
  std::istringstream input(line);
  std::string token;
  std::vector<std::string> fields;
  while (std::getline(input, token, ',')) fields.push_back(token);
  if (fields.size() != 10) return false;
  if (fields[0] == "case") return true;
  result->name = fields[0];
  result->effect = fields[1] == "liquid-crystal"
      ? shader_textures::Effect::LiquidCrystal
      : shader_textures::Effect::ThinFilmMoire;
  result->first_row = std::stoi(fields[2]);
  result->row_count = std::stoi(fields[3]);
  result->controls.amount = static_cast<uint8_t>(std::stoi(fields[4]));
  result->controls.hue = static_cast<uint8_t>(std::stoi(fields[5]));
  result->controls.speed = static_cast<uint8_t>(std::stoi(fields[6]));
  result->frame = static_cast<uint32_t>(std::stoull(fields[7]));
  result->file = fields[0] + ".rgb565le";
  return true;
}

typedef void (*Renderer)(shader_textures::Effect, uint16_t*, int, int,
                         const shader_textures::Controls&, uint32_t);

struct Variant {
  const char* name;
  Renderer render;
};

int main(int argc, char** argv) {
  if (argc != 3) {
    std::cerr << "usage: host_compare <cases.csv> <fixture-dir>\n";
    return 2;
  }
  const Variant variants[] = {
      {"baseline", shader_textures::renderRows},
      {"full_sine", optics_full_sine::renderRows},
      {"exact_div255", optics_exact_div255::renderRows},
      {"combined", optics_combined::renderRows},
      {"phase_narrow", optics_phase_narrow::renderRows},
      {"full_sine_phase_narrow", optics_full_sine_phase_narrow::renderRows},
  };
  std::ifstream csv(argv[1]);
  if (!csv) { std::cerr << "cannot open case list\n"; return 2; }
  std::string line;
  std::size_t case_count = 0;
  std::size_t comparisons = 0;
  while (std::getline(csv, line)) {
    Case test;
    if (!parseCase(line, &test)) {
      std::cerr << "malformed CSV row: " << line << "\n";
      return 2;
    }
    if (test.name.empty()) continue;
    std::ifstream expected(std::string(argv[2]) + "/" + test.file,
                           std::ios::binary);
    if (!expected) { std::cerr << "missing " << test.file << "\n"; return 2; }
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(expected)),
                               std::istreambuf_iterator<char>());
    const std::size_t pixels = static_cast<std::size_t>(
        test.row_count * shader_textures::kWidth);
    if (bytes.size() != pixels * 2U) {
      std::cerr << "wrong fixture size " << test.file << "\n"; return 2;
    }
    std::vector<uint16_t> actual(pixels);
    for (const Variant& variant : variants) {
      variant.render(test.effect, actual.data(), test.first_row,
                     test.row_count, test.controls, test.frame);
      for (std::size_t i = 0; i < pixels; ++i) {
        const uint16_t expected_word = static_cast<uint16_t>(
            bytes[2U * i] | (static_cast<uint16_t>(bytes[2U * i + 1U]) << 8));
        if (actual[i] != expected_word) {
          std::cerr << "MISMATCH " << variant.name << " " << test.name
                    << " pixel=" << i << " expected=" << expected_word
                    << " actual=" << actual[i] << "\n";
          return 1;
        }
      }
      ++comparisons;
    }
    ++case_count;
  }
  std::cout << "PASS cases=" << case_count << " comparisons=" << comparisons
            << " oracle_pixels_per_variant=all\n";
  return 0;
}
