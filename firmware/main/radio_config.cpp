#include "radio_config.hpp"

core::lora::RadioParameters mvp_radio_parameters_config() {
  // EU868 reference profile for MVP bring-up. Keeping it here ensures the core
  // does not own regional defaults.
  return core::lora::RadioParameters{
      core::lora::Region::EU868,
      868100000U,
      125000U,
      7U,
      5U,  // 4/5
      14,
      0x34U,
  };
}

