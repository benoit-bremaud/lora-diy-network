#pragma once

#include <cstdint>
#include <vector>

namespace core::lora {

enum class FrameType : std::uint8_t {
  Ping = 0x01,
  Data = 0x02,
};

struct Frame {
  std::uint8_t version;
  FrameType type;
  std::vector<std::uint8_t> payload;
};

enum class FrameDecodeStatus {
  Ok,
  TooShort,
  UnsupportedVersion,
  LengthMismatch,
  CrcMismatch,
};

struct FrameDecodeResult {
  FrameDecodeStatus status;
  Frame frame;
};

// Encodes a frame using a small, explicit binary format:
// [0]   version (u8)
// [1]   type (u8)
// [2-3] payload length in bytes (u16, little-endian)
// [4-5] CRC16-CCITT over version, type, length, and payload (u16, little-endian)
// [6..] payload
std::vector<std::uint8_t> encode_frame(const Frame& frame);

// Decodes a frame encoded by encode_frame.
FrameDecodeResult decode_frame(const std::vector<std::uint8_t>& bytes);

// Exposes the CRC used by the framing layer for test visibility.
std::uint16_t crc16_ccitt(const std::vector<std::uint8_t>& bytes);

// Converts a decode status to a stable string for logging.
const char* frame_decode_status_to_string(FrameDecodeStatus status);

}  // namespace core::lora
