#pragma once

#include <cstdint>
#include <vector>

#include "core/lora/frame.hpp"
#include "core/lora/radio_parameters.hpp"
#include "core/ports/ilogger.hpp"
#include "core/ports/iradio.hpp"

namespace core::app {

struct P2PStats {
  std::uint32_t tx_ok = 0U;
  std::uint32_t tx_fail = 0U;
  std::uint32_t rx_ok = 0U;
  std::uint32_t rx_fail = 0U;
};

// MVP use case: configure the radio, send a ping frame, and decode a received
// frame without leaking infrastructure concerns into the core.
class LoRaP2PService {
 public:
  LoRaP2PService(core::ports::IRadio& radio, core::ports::ILogger& logger);

  bool initialize(const core::lora::RadioParameters& parameters);
  bool send_ping(const std::vector<std::uint8_t>& payload);
  core::lora::FrameDecodeResult receive_once();
  P2PStats stats() const;

 private:
  core::ports::IRadio& radio_;
  core::ports::ILogger& logger_;
  P2PStats stats_{};
};

}  // namespace core::app
