#include "core/lora/frame.hpp"

#include <cstddef>
#include <limits>
#include <utility>

namespace core::lora {
namespace {

constexpr std::uint8_t k_supported_version = 1U;
constexpr std::size_t k_header_size_without_crc = 4U;
constexpr std::size_t k_crc_size = 2U;
constexpr std::size_t k_min_frame_size = k_header_size_without_crc + k_crc_size;

std::uint16_t crc16_ccitt_update(std::uint16_t crc, const std::uint8_t* data,
                                 std::size_t length) {
  for (std::size_t i = 0; i < length; ++i) {
    crc ^= static_cast<std::uint16_t>(data[i]) << 8U;
    for (int bit = 0; bit < 8; ++bit) {
      const bool msb_set = (crc & 0x8000U) != 0U;
      crc = static_cast<std::uint16_t>(crc << 1U);
      if (msb_set) {
        crc ^= 0x1021U;
      }
    }
  }
  return crc;
}

void write_u16_le(std::vector<std::uint8_t>& out, std::uint16_t value) {
  out.push_back(static_cast<std::uint8_t>(value & 0xFFU));
  out.push_back(static_cast<std::uint8_t>((value >> 8U) & 0xFFU));
}

std::uint16_t read_u16_le(const std::vector<std::uint8_t>& bytes,
                          std::size_t offset) {
  const std::uint16_t lo = bytes[offset];
  const std::uint16_t hi = bytes[offset + 1U];
  return static_cast<std::uint16_t>(lo | (hi << 8U));
}

Frame make_frame(std::uint8_t version, FrameType type,
                 std::vector<std::uint8_t> payload) {
  return Frame{version, type, std::move(payload)};
}

FrameDecodeResult make_result(FrameDecodeStatus status, std::uint8_t version,
                              FrameType type,
                              std::vector<std::uint8_t> payload) {
  return FrameDecodeResult{status,
                           make_frame(version, type, std::move(payload))};
}

}  // namespace

std::uint16_t crc16_ccitt(const std::vector<std::uint8_t>& bytes) {
  std::uint16_t crc = 0xFFFFU;
  if (!bytes.empty()) {
    crc = crc16_ccitt_update(crc, bytes.data(), bytes.size());
  }
  return crc;
}

std::vector<std::uint8_t> encode_frame(const Frame& frame) {
  if (frame.payload.size() >
      static_cast<std::size_t>(std::numeric_limits<std::uint16_t>::max())) {
    return {};
  }

  const std::uint16_t payload_length =
      static_cast<std::uint16_t>(frame.payload.size());

  std::vector<std::uint8_t> bytes;
  bytes.reserve(k_min_frame_size + payload_length);

  const std::uint8_t version =
      frame.version == 0U ? k_supported_version : frame.version;

  bytes.push_back(version);
  bytes.push_back(static_cast<std::uint8_t>(frame.type));
  write_u16_le(bytes, payload_length);

  const std::size_t crc_offset = bytes.size();
  write_u16_le(bytes, 0U);

  bytes.insert(bytes.end(), frame.payload.begin(), frame.payload.end());

  std::uint16_t crc = 0xFFFFU;
  crc = crc16_ccitt_update(crc, bytes.data(), k_header_size_without_crc);
  if (!frame.payload.empty()) {
    crc = crc16_ccitt_update(crc, frame.payload.data(), frame.payload.size());
  }

  bytes[crc_offset] = static_cast<std::uint8_t>(crc & 0xFFU);
  bytes[crc_offset + 1U] = static_cast<std::uint8_t>((crc >> 8U) & 0xFFU);

  return bytes;
}

FrameDecodeResult decode_frame(const std::vector<std::uint8_t>& bytes) {
  if (bytes.size() < k_min_frame_size) {
    return make_result(FrameDecodeStatus::TooShort, 0U, FrameType::Data, {});
  }

  const std::uint8_t version = bytes[0];
  if (version != k_supported_version) {
    return make_result(FrameDecodeStatus::UnsupportedVersion, version,
                       FrameType::Data, {});
  }

  const auto type = static_cast<FrameType>(bytes[1]);
  const std::uint16_t payload_length = read_u16_le(bytes, 2U);
  const std::uint16_t expected_crc = read_u16_le(bytes, 4U);

  const std::size_t expected_size = k_min_frame_size + payload_length;
  if (bytes.size() != expected_size) {
    return make_result(FrameDecodeStatus::LengthMismatch, version, type, {});
  }

  std::uint16_t actual_crc = 0xFFFFU;
  actual_crc =
      crc16_ccitt_update(actual_crc, bytes.data(), k_header_size_without_crc);
  if (payload_length > 0U) {
    actual_crc = crc16_ccitt_update(actual_crc,
                                    bytes.data() + k_min_frame_size,
                                    payload_length);
  }
  if (actual_crc != expected_crc) {
    return make_result(FrameDecodeStatus::CrcMismatch, version, type, {});
  }

  std::vector<std::uint8_t> payload;
  payload.insert(payload.end(), bytes.begin() + k_min_frame_size, bytes.end());

  return make_result(FrameDecodeStatus::Ok, version, type, std::move(payload));
}

const char* frame_decode_status_to_string(FrameDecodeStatus status) {
  switch (status) {
    case FrameDecodeStatus::Ok:
      return "Ok";
    case FrameDecodeStatus::TooShort:
      return "TooShort";
    case FrameDecodeStatus::UnsupportedVersion:
      return "UnsupportedVersion";
    case FrameDecodeStatus::LengthMismatch:
      return "LengthMismatch";
    case FrameDecodeStatus::CrcMismatch:
      return "CrcMismatch";
    default:
      return "Unknown";
  }
}

}  // namespace core::lora
