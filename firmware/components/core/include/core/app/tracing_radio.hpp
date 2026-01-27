#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/lora/radio_parameters.hpp"
#include "core/ports/ilogger.hpp"
#include "core/ports/iradio.hpp"

namespace core::app {

struct RadioTraceConfig {
  std::size_t max_preview_bytes = 16U;
};

// Decorator that adds trace logs around the core radio port.
class TracingRadio final : public core::ports::IRadio {
 public:
  TracingRadio(core::ports::IRadio& radio, core::ports::ILogger& logger,
               RadioTraceConfig config);

  bool configure(const core::lora::RadioParameters& parameters) override;
 bool send(const std::vector<std::uint8_t>& bytes) override;
 bool receive(std::vector<std::uint8_t>& out_bytes) override;

 private:
  core::ports::IRadio& radio_;
  core::ports::ILogger& logger_;
  RadioTraceConfig config_;
};

}  // namespace core::app
