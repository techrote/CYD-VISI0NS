#pragma once

// Experimental, compile-gated resident serial updater. Only the explicit
// cyd-serial-ota-experimental environment pairs this receiver with the
// dual-OTA table. The default cyd environment deliberately excludes it.
#if defined(VISIONS_SERIAL_OTA_EXPERIMENT) && defined(ARDUINO_ARCH_ESP32)

#include <Arduino.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <stdint.h>

namespace visions::board {

class SerialOtaReceiver {
 private:
  enum class State : uint8_t { Idle, WaitingStart, Receiving, Verified, RestartReady, Aborted, Error };

 public:
  enum class Result : uint8_t { Idle, Progress, Verified, RestartReady, Aborted, Error };

  // Starts a protocol session and emits HELLO. source_commit must be the
  // running firmware's 40-character lowercase/uppercase Git SHA.
  bool begin(Stream& stream, const char* board_id, const char* source_commit,
             const char* source_tree_sha256);
  Result poll(uint32_t now_ms = millis());
  void stop();
  bool active() const { return state_ == State::WaitingStart || state_ == State::Receiving || state_ == State::Verified; }

 private:
  static constexpr uint8_t kVersion = 2;
  static constexpr uint16_t kMaxData = 1024;
  static constexpr uint16_t kMaxPayload = kMaxData + 4;
  static constexpr size_t kHeaderBytes = 16;
  static constexpr size_t kMaxFrameBytes = kHeaderBytes + kMaxPayload + 4;
  static constexpr size_t kRxBudget = 128;
  static constexpr uint32_t kInactivityTimeoutMs = 10000;
  // END pauses in Verified while the host presents a deliberate COMMIT prompt.
  // Keep that state bounded, but long enough for a human to inspect the target.
  static constexpr uint32_t kVerifiedConfirmationTimeoutMs = 120000;

  void inputByte(uint8_t value);
  void parseFrames();
  void processFrame(const uint8_t* frame, size_t bytes);
  void handleStart(uint32_t sequence, const uint8_t* payload, uint16_t length);
  void handleData(uint32_t sequence, const uint8_t* payload, uint16_t length);
  void handleEnd(uint32_t sequence, const uint8_t* payload, uint16_t length);
  void handleAbort(uint32_t sequence, uint16_t length);
  void handleCommit(uint32_t sequence, uint16_t length);
  void sendHello(const char* board_id, const char* source_commit);
  void sendAck(uint32_t sequence, uint8_t status);
  void sendNak(uint32_t sequence, uint8_t error);
  void sendFrame(uint8_t kind, uint32_t sequence, const uint8_t* payload, uint16_t length);
  void fail(uint32_t sequence, uint8_t error);
  void abortOta();
  void prepareSourceMarker(const uint8_t* source_sha, uint8_t source_dirty,
                           const uint8_t* source_tree_sha256);
  void updateSourceMarker(const uint8_t* data, size_t size);

  Stream* stream_ = nullptr;
  const esp_partition_t* target_ = nullptr;
  uint8_t board_mac_[6]{};
  uint8_t running_tree_sha256_[32]{};
  esp_ota_handle_t ota_handle_ = 0;
  bool ota_open_ = false;
  State state_ = State::Idle;
  uint32_t session_ = 0;
  uint32_t next_sequence_ = 0;
  uint32_t expected_size_ = 0;
  uint32_t received_size_ = 0;
  uint32_t last_rx_ms_ = 0;
  uint8_t expected_sha_[32]{};
  mbedtls_sha256_context sha_{};
  bool sha_started_ = false;
  char source_marker_[104]{};
  uint8_t source_marker_lps_[104]{};
  uint16_t source_marker_size_ = 0;
  uint8_t source_marker_progress_ = 0;
  bool source_marker_found_ = false;
  uint8_t rx_[kMaxFrameBytes]{};
  size_t rx_size_ = 0;
};

} // namespace visions::board

#endif // VISIONS_SERIAL_OTA_EXPERIMENT && ARDUINO_ARCH_ESP32
