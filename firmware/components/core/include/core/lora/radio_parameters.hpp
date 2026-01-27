#pragma once

#include <cstdint>
#include <string>

namespace core::lora {

enum class Region {
  EU868,
};

struct RadioParameters {
  Region region;
  std::uint32_t frequency_hz;
  std::uint32_t bandwidth_hz;
  std::uint8_t spreading_factor;
  std::uint8_t coding_rate_denominator;
  std::int8_t tx_power_dbm;
  std::uint8_t sync_word;
};

// Returns a stable string name for the given region.
const char* region_to_string(Region region);

// Returns the MVP default radio parameters for EU868.
RadioParameters eu868_default_radio_parameters();

// Formats the radio parameters into a human-readable log line.
std::string radio_parameters_to_string(const RadioParameters& parameters);

}  // namespace core::lora
