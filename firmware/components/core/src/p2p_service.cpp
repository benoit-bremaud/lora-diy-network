#include "core/app/p2p_service.hpp"

#include <string>

namespace core::app {
namespace {

core::lora::FrameDecodeResult make_failure(core::lora::FrameDecodeStatus status) {
  return core::lora::FrameDecodeResult{
      status,
      core::lora::Frame{0U, core::lora::FrameType::Data, {}},
  };
}

}  // namespace

LoRaP2PService::LoRaP2PService(core::ports::IRadio& radio,
                               core::ports::ILogger& logger)
    : radio_(radio), logger_(logger) {}

bool LoRaP2PService::initialize(const core::lora::RadioParameters& parameters) {
  logger_.info("P2P", "Initializing radio with MVP parameters");
  const std::string parameters_line =
      core::lora::radio_parameters_to_string(parameters);
  logger_.info("P2P", parameters_line.c_str());
  const bool ok = radio_.configure(parameters);
  if (!ok) {
    logger_.error("P2P", "Radio configuration failed");
  }
  return ok;
}

bool LoRaP2PService::send_ping(const std::vector<std::uint8_t>& payload) {
  const core::lora::Frame frame{1U, core::lora::FrameType::Ping, payload};
  const auto encoded = core::lora::encode_frame(frame);
  if (encoded.empty()) {
    logger_.error("P2P", "Failed to encode frame");
    return false;
  }

  const bool ok = radio_.send(encoded);
  if (!ok) {
    logger_.error("P2P", "Radio send failed");
  }
  return ok;
}

core::lora::FrameDecodeResult LoRaP2PService::receive_once() {
  std::vector<std::uint8_t> bytes;
  const bool ok = radio_.receive(bytes);
  if (!ok || bytes.empty()) {
    return make_failure(core::lora::FrameDecodeStatus::TooShort);
  }

  const auto result = core::lora::decode_frame(bytes);
  if (result.status != core::lora::FrameDecodeStatus::Ok) {
    const std::string line =
        std::string("Decode status=") +
        core::lora::frame_decode_status_to_string(result.status);
    logger_.warn("P2P", line.c_str());
  }
  return result;
}

}  // namespace core::app
