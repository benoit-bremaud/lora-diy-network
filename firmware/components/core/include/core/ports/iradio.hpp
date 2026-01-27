#pragma once

#include <cstdint>
#include <vector>

#include "core/lora/radio_parameters.hpp"

namespace core::ports {

class IRadio {
 public:
  virtual ~IRadio() = default;

  virtual bool configure(const core::lora::RadioParameters& parameters) = 0;
  virtual bool send(const std::vector<std::uint8_t>& bytes) = 0;
  virtual bool receive(std::vector<std::uint8_t>& out_bytes) = 0;
};

}  // namespace core::ports
