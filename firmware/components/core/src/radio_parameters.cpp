#include "core/lora/radio_parameters.hpp"

#include <array>
#include <cstdio>

namespace core::lora {

const char* region_to_string(Region region) {
  switch (region) {
    case Region::EU868:
      return "EU868";
    default:
      return "Unknown";
  }
}

RadioParameters eu868_default_radio_parameters() {
  return RadioParameters{
      Region::EU868,
      868100000U,
      125000U,
      7U,
      5U,  // 4/5
      14,
      0x34U,
  };
}

std::string radio_parameters_to_string(const RadioParameters& parameters) {
  // Keep the format explicit and stable so it can be relied on in logs and
  // simple host-side assertions.
  std::array<char, 192> buffer{};
  const int written = std::snprintf(
      buffer.data(),
      buffer.size(),
      "region=%s freq=%luHz bw=%luHz sf=%u cr=4/%u tx=%ddBm sync=0x%02X",
      region_to_string(parameters.region),
      static_cast<unsigned long>(parameters.frequency_hz),
      static_cast<unsigned long>(parameters.bandwidth_hz),
      static_cast<unsigned int>(parameters.spreading_factor),
      static_cast<unsigned int>(parameters.coding_rate_denominator),
      static_cast<int>(parameters.tx_power_dbm),
      static_cast<unsigned int>(parameters.sync_word));

  if (written <= 0) {
    return "radio_parameters=<format_error>";
  }

  const std::size_t length =
      static_cast<std::size_t>(written) < buffer.size()
          ? static_cast<std::size_t>(written)
          : buffer.size() - 1U;
  return std::string(buffer.data(), length);
}

}  // namespace core::lora
