#include "serial_ota.h"

#if defined(VISIONS_SERIAL_OTA_EXPERIMENT) && defined(ARDUINO_ARCH_ESP32)

#include <esp_mac.h>
#include <esp_system.h>
#include <algorithm>
#include <cstring>

namespace visions::board {
namespace {

constexpr uint8_t kKindStart = 1;
constexpr uint8_t kKindData = 2;
constexpr uint8_t kKindEnd = 3;
constexpr uint8_t kKindAbort = 4;
constexpr uint8_t kKindCommit = 5;
constexpr uint8_t kKindHello = 0x81;
constexpr uint8_t kKindAck = 0x82;
constexpr uint8_t kKindNak = 0x83;
constexpr uint8_t kAckAccepted = 0;
constexpr uint8_t kAckImageVerified = 1;
constexpr uint8_t kAckCommitSelected = 2;
constexpr uint8_t kAckAborted = 3;
constexpr uint8_t kErrorBadFrame = 1;
constexpr uint8_t kErrorBadCrc = 2;
constexpr uint8_t kErrorBadSession = 3;
constexpr uint8_t kErrorBadSequence = 4;
constexpr uint8_t kErrorBadState = 5;
constexpr uint8_t kErrorWrongMac = 6;
constexpr uint8_t kErrorNoSlot = 7;
constexpr uint8_t kErrorImageTooLarge = 8;
constexpr uint8_t kErrorBadOffset = 9;
constexpr uint8_t kErrorBadSource = 10;
constexpr uint8_t kErrorFlash = 11;
constexpr uint8_t kErrorDigest = 12;
constexpr uint8_t kErrorBadImage = 13;
constexpr uint8_t kErrorTimeout = 14;
constexpr uint8_t kErrorSourceMarker = 15;
constexpr uint8_t kAckPayloadBytes = 5;
constexpr uint16_t kStartPayloadBytes = 95;
constexpr uint16_t kHelloPayloadBytes = 82;
constexpr uint8_t kEndPayloadBytes = 36;

constexpr uint8_t kMagic[4] = {'C', 'Y', 'D', 'O'};
constexpr char kHex[] = "0123456789abcdef";

uint16_t read16(const uint8_t* p) {
  return uint16_t(p[0]) | uint16_t(uint16_t(p[1]) << 8);
}

uint32_t read32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
         (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

void write16(uint8_t* p, uint16_t value) {
  p[0] = uint8_t(value);
  p[1] = uint8_t(value >> 8);
}

void write32(uint8_t* p, uint32_t value) {
  p[0] = uint8_t(value);
  p[1] = uint8_t(value >> 8);
  p[2] = uint8_t(value >> 16);
  p[3] = uint8_t(value >> 24);
}

int hexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool parseSha(const char* text, uint8_t out[20]) {
  if (!text || std::strlen(text) != 40) return false;
  for (size_t i = 0; i < 20; ++i) {
    const int high = hexNibble(text[i * 2]);
    const int low = hexNibble(text[i * 2 + 1]);
    if (high < 0 || low < 0) return false;
    out[i] = uint8_t((high << 4) | low);
  }
  return true;
}

bool parseSha256(const char* text, uint8_t out[32]) {
  if (!text || std::strlen(text) != 64) return false;
  for (size_t i = 0; i < 32; ++i) {
    const int high = hexNibble(text[i * 2]);
    const int low = hexNibble(text[i * 2 + 1]);
    if (high < 0 || low < 0) return false;
    out[i] = uint8_t((high << 4) | low);
  }
  return true;
}

uint32_t crc32(const uint8_t* bytes, size_t length) {
  uint32_t crc = 0xffffffffu;
  for (size_t i = 0; i < length; ++i) {
    crc ^= bytes[i];
    for (unsigned bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ (0xedb88320u & (uint32_t(0) - (crc & 1u)));
  }
  return ~crc;
}

} // namespace

bool SerialOtaReceiver::begin(Stream& stream, const char* board_id, const char* source_commit,
                              const char* source_tree_sha256) {
  stop();
  uint8_t running_source[20]{};
  if (!board_id || std::strlen(board_id) > 15 || !parseSha(source_commit, running_source) ||
      !parseSha256(source_tree_sha256, running_tree_sha256_)) return false;
  if (esp_read_mac(board_mac_, ESP_MAC_WIFI_STA) != ESP_OK) return false;

  stream_ = &stream;
  session_ = esp_random();
  if (!session_) session_ = 1;
  next_sequence_ = 0;
  expected_size_ = received_size_ = 0;
  rx_size_ = 0;
  last_rx_ms_ = millis();
  target_ = esp_ota_get_next_update_partition(nullptr);
  if (target_ && (target_->type != ESP_PARTITION_TYPE_APP ||
                  target_->subtype < ESP_PARTITION_SUBTYPE_APP_OTA_MIN ||
                  target_->subtype >= ESP_PARTITION_SUBTYPE_APP_OTA_MAX ||
                  target_ == esp_ota_get_running_partition())) {
    target_ = nullptr;
  }
  state_ = State::WaitingStart;
  sendHello(board_id, source_commit);
  return true;
}

SerialOtaReceiver::Result SerialOtaReceiver::poll(uint32_t now_ms) {
  if (state_ == State::Error) return Result::Error;
  if (state_ == State::Aborted) return Result::Aborted;
  if (state_ == State::RestartReady) return Result::RestartReady;
  if (!stream_) return Result::Idle;
  const uint32_t inactivity_limit = state_ == State::Verified
      ? kVerifiedConfirmationTimeoutMs : kInactivityTimeoutMs;
  if ((state_ == State::WaitingStart || state_ == State::Receiving || state_ == State::Verified) &&
      uint32_t(now_ms - last_rx_ms_) > inactivity_limit) {
    fail(next_sequence_, kErrorTimeout);
    return Result::Error;
  }

  unsigned budget = kRxBudget;
  while (budget-- && stream_->available() > 0) {
    const int value = stream_->read();
    if (value < 0) break;
    last_rx_ms_ = now_ms;
    const State previous_state = state_;
    inputByte(uint8_t(value));
    if (state_ == State::RestartReady) return Result::RestartReady;
    if (state_ == State::Verified && previous_state != State::Verified) return Result::Verified;
    if (state_ == State::Aborted) return Result::Aborted;
    if (state_ == State::Error) return Result::Error;
  }
  return state_ == State::Receiving ? Result::Progress : Result::Idle;
}

void SerialOtaReceiver::stop() {
  abortOta();
  stream_ = nullptr;
  target_ = nullptr;
  state_ = State::Idle;
  rx_size_ = 0;
  session_ = next_sequence_ = 0;
  expected_size_ = received_size_ = 0;
  source_marker_size_ = source_marker_progress_ = 0;
  source_marker_found_ = false;
}

void SerialOtaReceiver::inputByte(uint8_t value) {
  if (rx_size_ >= sizeof(rx_)) {
    // A legal full frame is parsed before another byte is admitted.
    rx_size_ = 0;
    fail(next_sequence_, kErrorBadFrame);
    return;
  }
  rx_[rx_size_++] = value;
  parseFrames();
}

void SerialOtaReceiver::parseFrames() {
  for (;;) {
    size_t magic_at = 0;
    while (magic_at + sizeof(kMagic) <= rx_size_ &&
           std::memcmp(rx_ + magic_at, kMagic, sizeof(kMagic)) != 0) ++magic_at;
    if (magic_at) {
      if (magic_at + sizeof(kMagic) > rx_size_) {
        const size_t keep = std::min(sizeof(kMagic) - 1, rx_size_);
        std::memmove(rx_, rx_ + rx_size_ - keep, keep);
        rx_size_ = keep;
        return;
      }
      std::memmove(rx_, rx_ + magic_at, rx_size_ - magic_at);
      rx_size_ -= magic_at;
    }
    if (rx_size_ < kHeaderBytes) return;
    if (rx_[4] != kVersion) {
      fail(read32(rx_ + 8), kErrorBadFrame);
      return;
    }
    const uint16_t payload_size = read16(rx_ + 6);
    if (payload_size > kMaxPayload) {
      fail(read32(rx_ + 8), kErrorBadFrame);
      return;
    }
    const size_t frame_size = kHeaderBytes + payload_size + 4;
    if (rx_size_ < frame_size) return;
    processFrame(rx_, frame_size);
    // The frame has been consumed even when handling it changes the receiver
    // state. In particular, END enters Verified and returns control to the
    // host for a human COMMIT/ABORT decision. Leave no copy of END in rx_ or
    // the next poll will parse it again instead of accepting sequence N+1.
    std::memmove(rx_, rx_ + frame_size, rx_size_ - frame_size);
    rx_size_ -= frame_size;
    if (state_ == State::Error || state_ == State::Verified ||
        state_ == State::RestartReady || state_ == State::Aborted) return;
  }
}

void SerialOtaReceiver::processFrame(const uint8_t* frame, size_t bytes) {
  if (bytes < kHeaderBytes + 4 || std::memcmp(frame, kMagic, sizeof(kMagic)) != 0 || frame[4] != kVersion) {
    fail(0, kErrorBadFrame);
    return;
  }
  const uint8_t kind = frame[5];
  const uint16_t payload_size = read16(frame + 6);
  const uint32_t sequence = read32(frame + 8);
  const uint32_t session = read32(frame + 12);
  if (bytes != kHeaderBytes + payload_size + 4 || payload_size > kMaxPayload) {
    fail(sequence, kErrorBadFrame);
    return;
  }
  if (read32(frame + bytes - 4) != crc32(frame, bytes - 4)) {
    fail(sequence, kErrorBadCrc);
    return;
  }
  if (session != session_) {
    fail(sequence, kErrorBadSession);
    return;
  }
  if (sequence != next_sequence_) {
    fail(sequence, kErrorBadSequence);
    return;
  }
  const uint8_t* payload = frame + kHeaderBytes;
  switch (kind) {
    case kKindStart: handleStart(sequence, payload, payload_size); break;
    case kKindData: handleData(sequence, payload, payload_size); break;
    case kKindEnd: handleEnd(sequence, payload, payload_size); break;
    case kKindAbort: handleAbort(sequence, payload_size); break;
    case kKindCommit: handleCommit(sequence, payload_size); break;
    default: fail(sequence, kErrorBadFrame); break;
  }
}

void SerialOtaReceiver::handleStart(uint32_t sequence, const uint8_t* payload, uint16_t length) {
  if (state_ != State::WaitingStart || length != kStartPayloadBytes) {
    fail(sequence, kErrorBadState);
    return;
  }
  if (!target_) {
    fail(sequence, kErrorNoSlot);
    return;
  }
  if (std::memcmp(payload, board_mac_, sizeof(board_mac_)) != 0) {
    fail(sequence, kErrorWrongMac);
    return;
  }
  const uint32_t image_size = read32(payload + 6);
  if (!image_size || image_size > target_->size) {
    fail(sequence, kErrorImageTooLarge);
    return;
  }
  std::memcpy(expected_sha_, payload + 10, sizeof(expected_sha_));
  if (payload[62] > 1) {
    fail(sequence, kErrorBadSource);
    return;
  }
  prepareSourceMarker(payload + 42, payload[62], payload + 63);
  if (!source_marker_size_) {
    fail(sequence, kErrorBadSource);
    return;
  }
  if (esp_ota_begin(target_, image_size, &ota_handle_) != ESP_OK) {
    fail(sequence, kErrorFlash);
    return;
  }
  ota_open_ = true;
  expected_size_ = image_size;
  received_size_ = 0;
  mbedtls_sha256_init(&sha_);
  if (mbedtls_sha256_starts_ret(&sha_, 0) != 0) {
    fail(sequence, kErrorFlash);
    return;
  }
  sha_started_ = true;
  state_ = State::Receiving;
  ++next_sequence_;
  sendAck(sequence, kAckAccepted);
}

void SerialOtaReceiver::handleData(uint32_t sequence, const uint8_t* payload, uint16_t length) {
  if (state_ != State::Receiving || length <= 4 || length > kMaxPayload) {
    fail(sequence, kErrorBadState);
    return;
  }
  const uint32_t offset = read32(payload);
  const size_t data_size = length - 4;
  if (offset != received_size_ || data_size > expected_size_ - received_size_) {
    fail(sequence, kErrorBadOffset);
    return;
  }
  const uint8_t* data = payload + 4;
  if (esp_ota_write(ota_handle_, data, data_size) != ESP_OK ||
      mbedtls_sha256_update_ret(&sha_, data, data_size) != 0) {
    fail(sequence, kErrorFlash);
    return;
  }
  updateSourceMarker(data, data_size);
  received_size_ += static_cast<uint32_t>(data_size);
  ++next_sequence_;
  sendAck(sequence, kAckAccepted);
}

void SerialOtaReceiver::handleEnd(uint32_t sequence, const uint8_t* payload, uint16_t length) {
  if (state_ != State::Receiving || length != kEndPayloadBytes) {
    fail(sequence, kErrorBadState);
    return;
  }
  uint8_t actual_sha[32]{};
  const uint32_t declared_size = read32(payload);
  if (declared_size != expected_size_ || received_size_ != expected_size_ ||
      std::memcmp(payload + 4, expected_sha_, sizeof(expected_sha_)) != 0 ||
      mbedtls_sha256_finish_ret(&sha_, actual_sha) != 0 ||
      std::memcmp(actual_sha, expected_sha_, sizeof(actual_sha)) != 0) {
    fail(sequence, kErrorDigest);
    return;
  }
  if (!source_marker_found_) {
    fail(sequence, kErrorSourceMarker);
    return;
  }
  mbedtls_sha256_free(&sha_);
  sha_started_ = false;
  const esp_err_t result = esp_ota_end(ota_handle_);
  ota_open_ = false; // esp_ota_end releases the handle on success or failure.
  if (result != ESP_OK) {
    fail(sequence, kErrorBadImage);
    return;
  }
  state_ = State::Verified;
  ++next_sequence_;
  // Do not select or reboot into the new image yet. The host must receive this
  // final verified ACK and explicitly send COMMIT in a later frame.
  sendAck(sequence, kAckImageVerified);
}

void SerialOtaReceiver::handleAbort(uint32_t sequence, uint16_t length) {
  if (length != 0 || (state_ != State::WaitingStart && state_ != State::Receiving && state_ != State::Verified)) {
    fail(sequence, kErrorBadState);
    return;
  }
  abortOta();
  state_ = State::Aborted;
  ++next_sequence_;
  sendAck(sequence, kAckAborted);
}

void SerialOtaReceiver::handleCommit(uint32_t sequence, uint16_t length) {
  if (state_ != State::Verified || length != 0 || !target_) {
    fail(sequence, kErrorBadState);
    return;
  }
  if (esp_ota_set_boot_partition(target_) != ESP_OK) {
    fail(sequence, kErrorBadImage);
    return;
  }
  state_ = State::RestartReady;
  ++next_sequence_;
  sendAck(sequence, kAckCommitSelected);
}

void SerialOtaReceiver::sendHello(const char* board_id, const char* source_commit) {
  uint8_t payload[kHelloPayloadBytes]{};
  std::memcpy(payload, board_mac_, sizeof(board_mac_));
  std::strncpy(reinterpret_cast<char*>(payload + 6), board_id, 16);
  uint8_t source[20]{};
  if (parseSha(source_commit, source)) std::memcpy(payload + 22, source, sizeof(source));
  const uint32_t capacity = target_ ? target_->size : 0;
  const uint32_t offset = target_ ? target_->address : 0;
  write32(payload + 42, capacity);
  write32(payload + 46, offset);
  std::memcpy(payload + 50, running_tree_sha256_, sizeof(running_tree_sha256_));
  sendFrame(kKindHello, 0, payload, sizeof(payload));
}

void SerialOtaReceiver::sendAck(uint32_t sequence, uint8_t status) {
  uint8_t payload[kAckPayloadBytes]{};
  write32(payload, sequence);
  payload[4] = status;
  sendFrame(kKindAck, sequence, payload, sizeof(payload));
}

void SerialOtaReceiver::sendNak(uint32_t sequence, uint8_t error) {
  uint8_t payload[kAckPayloadBytes]{};
  write32(payload, sequence);
  payload[4] = error;
  sendFrame(kKindNak, sequence, payload, sizeof(payload));
}

void SerialOtaReceiver::sendFrame(uint8_t kind, uint32_t sequence, const uint8_t* payload, uint16_t length) {
  if (!stream_ || length > kMaxPayload) return;
  uint8_t frame[kHeaderBytes + kMaxPayload + 4]{};
  std::memcpy(frame, kMagic, sizeof(kMagic));
  frame[4] = kVersion;
  frame[5] = kind;
  write16(frame + 6, length);
  write32(frame + 8, sequence);
  write32(frame + 12, session_);
  if (length && payload) std::memcpy(frame + kHeaderBytes, payload, length);
  const size_t body_size = kHeaderBytes + length;
  write32(frame + body_size, crc32(frame, body_size));
  stream_->write(frame, body_size + 4);
}

void SerialOtaReceiver::fail(uint32_t sequence, uint8_t error) {
  abortOta();
  state_ = State::Error;
  sendNak(sequence, error);
}

void SerialOtaReceiver::abortOta() {
  if (ota_open_) {
    esp_ota_abort(ota_handle_);
    ota_open_ = false;
  }
  if (sha_started_) {
    mbedtls_sha256_free(&sha_);
    sha_started_ = false;
  }
}

void SerialOtaReceiver::prepareSourceMarker(const uint8_t* source_sha, uint8_t source_dirty,
                                           const uint8_t* source_tree_sha256) {
  source_marker_size_ = source_marker_progress_ = 0;
  source_marker_found_ = false;
  static constexpr char prefix[] = "VISIONS_BUILD:";
  std::memcpy(source_marker_, prefix, sizeof(prefix) - 1);
  for (unsigned i = 0; i < 6; ++i) {
    source_marker_[14 + i * 2] = kHex[source_sha[i] >> 4];
    source_marker_[15 + i * 2] = kHex[source_sha[i] & 15u];
  }
  source_marker_[26] = ':';
  const char* state = source_dirty ? "dirty:" : "clean:";
  std::memcpy(source_marker_ + 27, state, 6);
  for (unsigned i = 0; i < 32; ++i) {
    source_marker_[33 + i * 2] = kHex[source_tree_sha256[i] >> 4];
    source_marker_[34 + i * 2] = kHex[source_tree_sha256[i] & 15u];
  }
  source_marker_size_ = 97;
  source_marker_[source_marker_size_] = '\0';
  source_marker_lps_[0] = 0;
  for (uint8_t i = 1, prefix = 0; i < source_marker_size_; ++i) {
    while (prefix && source_marker_[i] != source_marker_[prefix]) prefix = source_marker_lps_[prefix - 1];
    if (source_marker_[i] == source_marker_[prefix]) ++prefix;
    source_marker_lps_[i] = prefix;
  }
}

void SerialOtaReceiver::updateSourceMarker(const uint8_t* data, size_t size) {
  for (size_t i = 0; i < size && !source_marker_found_; ++i) {
    const char value = char(data[i]);
    while (source_marker_progress_ && value != source_marker_[source_marker_progress_])
      source_marker_progress_ = source_marker_lps_[source_marker_progress_ - 1];
    if (value == source_marker_[source_marker_progress_]) ++source_marker_progress_;
    if (source_marker_progress_ == source_marker_size_) source_marker_found_ = true;
  }
}

} // namespace visions::board

#endif // VISIONS_SERIAL_OTA_EXPERIMENT && ARDUINO_ARCH_ESP32
