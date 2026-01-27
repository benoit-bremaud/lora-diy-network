#pragma once

#include <cstdint>
#include <vector>

#include "core/lora/frame.hpp"
#include "core/lora/radio_parameters.hpp"
#include "core/ports/ilogger.hpp"
#include "core/ports/iradio.hpp"

namespace core::app {

// MVP use case: configure the radio, send a ping frame, and decode a received
// frame without leaking infrastructure concerns into the core.
class LoRaP2PService {
 public:
  LoRaP2PService(core::ports::IRadio& radio, core::ports::ILogger& logger);

  bool initialize(const core::lora::RadioParameters& parameters);
  bool send_ping(const std::vector<std::uint8_t>& payload);
  core::lora::FrameDecodeResult receive_once();

 private:
  core::ports::IRadio& radio_;
  core::ports::ILogger& logger_;
};

}  // namespace core::app

