#include "serial_ota.h"

#include "esp_mac.h"
#include "esp_ota_ops.h"
#include "mbedtls/sha256.h"

#include <algorithm>
#include <array>
#ifdef NDEBUG
#undef NDEBUG // Assertions below intentionally contain the test operations.
#endif
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <string>
#include <vector>

using visions::board::SerialOtaReceiver;

namespace serial_ota_test {
uint32_t fake_millis = 0;
}

namespace {

constexpr uint8_t kMagic[] = {'C', 'Y', 'D', 'O'};
constexpr uint8_t kVersion = 2;
constexpr uint8_t kStart = 1;
constexpr uint8_t kData = 2;
constexpr uint8_t kEnd = 3;
constexpr uint8_t kAbort = 4;
constexpr uint8_t kCommit = 5;
constexpr uint8_t kHello = 0x81;
constexpr uint8_t kAck = 0x82;
constexpr uint8_t kNak = 0x83;
constexpr uint8_t kAccepted = 0;
constexpr uint8_t kImageVerified = 1;
constexpr uint8_t kCommitSelected = 2;
constexpr uint8_t kAborted = 3;
constexpr uint8_t kErrorTimeout = 14;
constexpr uint32_t kSession = 0x7a31c205u;
constexpr std::array<uint8_t, 6> kMac = {0xb8, 0xbb, 0x11, 0x82, 0xb2, 0x24};
constexpr char kSourceCommit[] = "0123456789abcdef0123456789abcdef01234567";
constexpr char kSourceTree[] = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

esp_partition_t g_target{ESP_PARTITION_TYPE_APP, 0x11, 0x190000, 0x180000};
esp_partition_t g_running{ESP_PARTITION_TYPE_APP, 0x10, 0x10000, 0x180000};
bool g_ota_open = false;
bool g_boot_selected = false;
unsigned g_begin_count = 0;
unsigned g_end_count = 0;
unsigned g_abort_count = 0;
std::vector<uint8_t> g_written;

void resetFakeEsp() {
  g_ota_open = false;
  g_boot_selected = false;
  g_begin_count = g_end_count = g_abort_count = 0;
  g_written.clear();
  serial_ota_test::fake_millis = 0;
}

uint16_t read16(const uint8_t* p) {
  return uint16_t(p[0]) | uint16_t(uint16_t(p[1]) << 8);
}

uint32_t read32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
         (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

void append16(std::vector<uint8_t>& out, uint16_t value) {
  out.push_back(uint8_t(value));
  out.push_back(uint8_t(value >> 8));
}

void append32(std::vector<uint8_t>& out, uint32_t value) {
  for (unsigned i = 0; i < 4; ++i) out.push_back(uint8_t(value >> (8 * i)));
}

uint32_t crc32(const uint8_t* bytes, size_t size) {
  uint32_t crc = 0xffffffffu;
  for (size_t i = 0; i < size; ++i) {
    crc ^= bytes[i];
    for (unsigned bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ (0xedb88320u & (uint32_t(0) - (crc & 1u)));
  }
  return ~crc;
}

int hexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

std::vector<uint8_t> fromHex(const char* text, size_t byte_count) {
  std::vector<uint8_t> out(byte_count);
  for (size_t i = 0; i < byte_count; ++i) {
    const int hi = hexNibble(text[2 * i]);
    const int lo = hexNibble(text[2 * i + 1]);
    assert(hi >= 0 && lo >= 0);
    out[i] = uint8_t((hi << 4) | lo);
  }
  return out;
}

std::vector<uint8_t> encodeFrame(uint8_t kind, uint32_t sequence, uint32_t session,
                                 const std::vector<uint8_t>& payload = {}) {
  std::vector<uint8_t> out(kMagic, kMagic + sizeof(kMagic));
  out.push_back(kVersion);
  out.push_back(kind);
  append16(out, static_cast<uint16_t>(payload.size()));
  append32(out, sequence);
  append32(out, session);
  out.insert(out.end(), payload.begin(), payload.end());
  append32(out, crc32(out.data(), out.size()));
  return out;
}

struct WireFrame {
  uint8_t kind;
  uint32_t sequence;
  uint32_t session;
  std::vector<uint8_t> payload;
};

std::vector<WireFrame> decodeWritten(const std::vector<uint8_t>& wire) {
  std::vector<WireFrame> frames;
  size_t offset = 0;
  while (offset < wire.size()) {
    assert(offset + 20 <= wire.size());
    assert(std::memcmp(wire.data() + offset, kMagic, sizeof(kMagic)) == 0);
    const uint16_t payload_size = read16(wire.data() + offset + 6);
    const size_t size = 16 + payload_size + 4;
    assert(offset + size <= wire.size());
    assert(read32(wire.data() + offset + size - 4) ==
           crc32(wire.data() + offset, size - 4));
    WireFrame frame{};
    frame.kind = wire[offset + 5];
    frame.sequence = read32(wire.data() + offset + 8);
    frame.session = read32(wire.data() + offset + 12);
    frame.payload.assign(wire.begin() + static_cast<ptrdiff_t>(offset + 16),
                         wire.begin() + static_cast<ptrdiff_t>(offset + size - 4));
    frames.push_back(std::move(frame));
    offset += size;
  }
  return frames;
}

class MockStream final : public Stream {
 public:
  int available() override { return static_cast<int>(input_.size()); }
  int read() override {
    if (input_.empty()) return -1;
    const int result = input_.front();
    input_.pop_front();
    return result;
  }
  size_t write(const uint8_t* data, size_t size) override {
    output_.insert(output_.end(), data, data + size);
    return size;
  }
  void feed(const std::vector<uint8_t>& bytes, size_t begin = 0,
            size_t end = static_cast<size_t>(-1)) {
    end = std::min(end, bytes.size());
    for (size_t i = begin; i < end; ++i) input_.push_back(bytes[i]);
  }
  std::vector<uint8_t> takeOutput() {
    std::vector<uint8_t> result;
    result.swap(output_);
    return result;
  }
  size_t pendingInput() const { return input_.size(); }

 private:
  std::deque<uint8_t> input_;
  std::vector<uint8_t> output_;
};

struct SessionData {
  std::vector<uint8_t> image;
  std::array<uint8_t, 32> digest{};
  std::vector<uint8_t> start_payload;
  std::vector<uint8_t> data_payload;
  std::vector<uint8_t> end_payload;
  uint32_t session = 0;
};

SessionData buildSession(const std::vector<uint8_t>& hello_wire) {
  const auto hello_frames = decodeWritten(hello_wire);
  assert(hello_frames.size() == 1 && hello_frames[0].kind == kHello);
  assert(hello_frames[0].payload.size() == 82);

  SessionData data;
  data.session = hello_frames[0].session;
  const std::string marker = std::string("VISIONS_BUILD:") +
      std::string(kSourceCommit, 12) + ":clean:" + kSourceTree;
  data.image.assign(marker.begin(), marker.end());

  mbedtls_sha256_context hash{};
  mbedtls_sha256_init(&hash);
  assert(mbedtls_sha256_starts_ret(&hash, 0) == 0);
  assert(mbedtls_sha256_update_ret(&hash, data.image.data(), data.image.size()) == 0);
  assert(mbedtls_sha256_finish_ret(&hash, data.digest.data()) == 0);
  mbedtls_sha256_free(&hash);

  data.start_payload.insert(data.start_payload.end(), kMac.begin(), kMac.end());
  append32(data.start_payload, static_cast<uint32_t>(data.image.size()));
  data.start_payload.insert(data.start_payload.end(), data.digest.begin(), data.digest.end());
  const auto source = fromHex(kSourceCommit, 20);
  const auto tree = fromHex(kSourceTree, 32);
  data.start_payload.insert(data.start_payload.end(), source.begin(), source.end());
  data.start_payload.push_back(0);
  data.start_payload.insert(data.start_payload.end(), tree.begin(), tree.end());
  assert(data.start_payload.size() == 95);

  append32(data.data_payload, 0);
  data.data_payload.insert(data.data_payload.end(), data.image.begin(), data.image.end());
  append32(data.end_payload, static_cast<uint32_t>(data.image.size()));
  data.end_payload.insert(data.end_payload.end(), data.digest.begin(), data.digest.end());
  return data;
}

void expectAck(const std::vector<uint8_t>& output, uint8_t expected_kind,
               uint32_t expected_sequence, uint8_t expected_status) {
  const auto frames = decodeWritten(output);
  if (frames.empty())
    std::fprintf(stderr, "missing receiver frame kind=%u seq=%u status=%u bytes=%zu\n",
                 expected_kind, expected_sequence, expected_status, output.size());
  assert(!frames.empty());
  const auto& frame = frames.back();
  assert(frame.kind == expected_kind);
  assert(frame.sequence == expected_sequence);
  assert(frame.payload.size() == 5);
  assert(read32(frame.payload.data()) == expected_sequence);
  assert(frame.payload[4] == expected_status);
}

void startAndSendData(SerialOtaReceiver& receiver, MockStream& stream,
                      const SessionData& data, uint32_t& now_ms) {
  stream.feed(encodeFrame(kStart, 0, data.session, data.start_payload));
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Progress);
  expectAck(stream.takeOutput(), kAck, 0, kAccepted);
  stream.feed(encodeFrame(kData, 1, data.session, data.data_payload));
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Progress);
  expectAck(stream.takeOutput(), kAck, 1, kAccepted);
}

void testEndConsumesFrameBeforeCommit() {
  resetFakeEsp();
  SerialOtaReceiver receiver;
  MockStream stream;
  assert(receiver.begin(stream, "ESP32-2432S028R", kSourceCommit, kSourceTree));
  SessionData data = buildSession(stream.takeOutput());
  uint32_t now_ms = 10;
  startAndSendData(receiver, stream, data, now_ms);

  // Queue both frames at once. The poll that consumes END must return Verified
  // while leaving COMMIT in the Stream; the next poll must accept sequence 3.
  stream.feed(encodeFrame(kEnd, 2, data.session, data.end_payload));
  stream.feed(encodeFrame(kCommit, 3, data.session));
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Verified);
  expectAck(stream.takeOutput(), kAck, 2, kImageVerified);
  assert(stream.pendingInput() != 0);
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::RestartReady);
  expectAck(stream.takeOutput(), kAck, 3, kCommitSelected);
  assert(g_begin_count == 1);
  assert(g_end_count == 1);
  assert(g_boot_selected);
  assert(g_written == data.image);
}

void testEndConsumesFrameBeforeAbort() {
  resetFakeEsp();
  SerialOtaReceiver receiver;
  MockStream stream;
  assert(receiver.begin(stream, "ESP32-2432S028R", kSourceCommit, kSourceTree));
  SessionData data = buildSession(stream.takeOutput());
  uint32_t now_ms = 20;
  startAndSendData(receiver, stream, data, now_ms);

  stream.feed(encodeFrame(kEnd, 2, data.session, data.end_payload));
  stream.feed(encodeFrame(kAbort, 3, data.session));
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Verified);
  expectAck(stream.takeOutput(), kAck, 2, kImageVerified);
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Aborted);
  expectAck(stream.takeOutput(), kAck, 3, kAborted);
  assert(g_begin_count == 1);
  assert(g_end_count == 1);
  assert(!g_boot_selected);
  assert(g_abort_count == 0); // END already closed the OTA handle.
}

void testFragmentedFramesAndVerifiedTimeout() {
  resetFakeEsp();
  SerialOtaReceiver receiver;
  MockStream stream;
  assert(receiver.begin(stream, "ESP32-2432S028R", kSourceCommit, kSourceTree));
  SessionData data = buildSession(stream.takeOutput());
  const auto start = encodeFrame(kStart, 0, data.session, data.start_payload);
  const auto data_frame = encodeFrame(kData, 1, data.session, data.data_payload);
  const auto end = encodeFrame(kEnd, 2, data.session, data.end_payload);

  uint32_t now_ms = 100;
  stream.feed(start, 0, 7);
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Idle);
  stream.feed(start, 7);
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Progress);
  expectAck(stream.takeOutput(), kAck, 0, kAccepted);

  stream.feed(data_frame, 0, 5);
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Progress);
  stream.feed(data_frame, 5);
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Progress);
  expectAck(stream.takeOutput(), kAck, 1, kAccepted);

  stream.feed(end, 0, 13);
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Progress);
  stream.feed(end, 13);
  assert(receiver.poll(++now_ms) == SerialOtaReceiver::Result::Verified);
  expectAck(stream.takeOutput(), kAck, 2, kImageVerified);
  const uint32_t verified_at = now_ms;
  assert(receiver.poll(verified_at + 120000) == SerialOtaReceiver::Result::Idle);
  assert(receiver.poll(verified_at + 120001) == SerialOtaReceiver::Result::Error);
  expectAck(stream.takeOutput(), kNak, 3, kErrorTimeout);
  assert(!g_boot_selected);
}

void testWaitingStartTimeout() {
  resetFakeEsp();
  SerialOtaReceiver receiver;
  MockStream stream;
  assert(receiver.begin(stream, "ESP32-2432S028R", kSourceCommit, kSourceTree));
  stream.takeOutput();
  assert(receiver.poll(10000) == SerialOtaReceiver::Result::Idle);
  assert(receiver.poll(10001) == SerialOtaReceiver::Result::Error);
  expectAck(stream.takeOutput(), kNak, 0, kErrorTimeout);
}

} // namespace

esp_err_t esp_read_mac(uint8_t* mac, esp_mac_type_t type) {
  if (!mac || type != ESP_MAC_WIFI_STA) return ESP_FAIL;
  std::copy(kMac.begin(), kMac.end(), mac);
  return ESP_OK;
}

uint32_t esp_random() { return kSession; }

const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*) {
  return &g_target;
}

const esp_partition_t* esp_ota_get_running_partition() { return &g_running; }

esp_err_t esp_ota_begin(const esp_partition_t* partition, size_t image_size,
                        esp_ota_handle_t* out_handle) {
  if (partition != &g_target || !image_size || !out_handle || g_ota_open) return ESP_FAIL;
  ++g_begin_count;
  g_ota_open = true;
  g_written.clear();
  *out_handle = 1;
  return ESP_OK;
}

esp_err_t esp_ota_write(esp_ota_handle_t handle, const void* data, size_t size) {
  if (!g_ota_open || handle != 1 || (!data && size)) return ESP_FAIL;
  const auto* bytes = static_cast<const uint8_t*>(data);
  g_written.insert(g_written.end(), bytes, bytes + size);
  return ESP_OK;
}

esp_err_t esp_ota_end(esp_ota_handle_t handle) {
  if (!g_ota_open || handle != 1) return ESP_FAIL;
  ++g_end_count;
  g_ota_open = false;
  return ESP_OK;
}

esp_err_t esp_ota_abort(esp_ota_handle_t handle) {
  if (!g_ota_open || handle != 1) return ESP_FAIL;
  ++g_abort_count;
  g_ota_open = false;
  return ESP_OK;
}

esp_err_t esp_ota_set_boot_partition(const esp_partition_t* partition) {
  if (partition != &g_target || g_ota_open) return ESP_FAIL;
  g_boot_selected = true;
  return ESP_OK;
}

void mbedtls_sha256_init(mbedtls_sha256_context* context) {
  context->state = 2166136261u;
  context->size = 0;
}

int mbedtls_sha256_starts_ret(mbedtls_sha256_context* context, int is224) {
  if (!context || is224) return -1;
  context->state = 2166136261u;
  context->size = 0;
  return 0;
}

int mbedtls_sha256_update_ret(mbedtls_sha256_context* context,
                              const unsigned char* input, size_t size) {
  if (!context || (!input && size)) return -1;
  for (size_t i = 0; i < size; ++i) {
    context->state ^= input[i];
    context->state *= 16777619u;
  }
  context->size += size;
  return 0;
}

int mbedtls_sha256_finish_ret(mbedtls_sha256_context* context,
                              unsigned char output[32]) {
  if (!context || !output) return -1;
  uint32_t state = context->state ^ static_cast<uint32_t>(context->size);
  for (unsigned i = 0; i < 32; ++i) {
    state = state * 1664525u + 1013904223u + i;
    output[i] = static_cast<unsigned char>(state >> 24);
  }
  return 0;
}

void mbedtls_sha256_free(mbedtls_sha256_context* context) {
  if (context) std::memset(context, 0, sizeof(*context));
}

int main() {
  testEndConsumesFrameBeforeCommit();
  testEndConsumesFrameBeforeAbort();
  testFragmentedFramesAndVerifiedTimeout();
  testWaitingStartTimeout();
  std::puts("PASS: serial OTA receiver END/COMMIT/ABORT, fragments and timeouts");
  return 0;
}
