#include "radio_config.hpp"

#include <cstdint>

#include "sdkconfig.h"

#ifndef CONFIG_LORA_FREQUENCY_HZ
#define CONFIG_LORA_FREQUENCY_HZ 868100000
#endif
#ifndef CONFIG_LORA_BANDWIDTH_HZ
#define CONFIG_LORA_BANDWIDTH_HZ 125000
#endif
#ifndef CONFIG_LORA_SPREADING_FACTOR
#define CONFIG_LORA_SPREADING_FACTOR 7
#endif
#ifndef CONFIG_LORA_CODING_RATE_DENOMINATOR
#define CONFIG_LORA_CODING_RATE_DENOMINATOR 5
#endif
#ifndef CONFIG_LORA_TX_POWER_DBM
#define CONFIG_LORA_TX_POWER_DBM 14
#endif
#ifndef CONFIG_LORA_SYNC_WORD
#define CONFIG_LORA_SYNC_WORD 0x34
#endif

core::lora::RadioParameters mvp_radio_parameters_config() {
  // Radio defaults are owned by the composition root and exposed via sdkconfig.
  // This keeps regional choices out of the core while remaining easy to
  // override with `idf.py menuconfig`.
  return core::lora::RadioParameters{
      core::lora::Region::EU868,
      static_cast<std::uint32_t>(CONFIG_LORA_FREQUENCY_HZ),
      static_cast<std::uint32_t>(CONFIG_LORA_BANDWIDTH_HZ),
      static_cast<std::uint8_t>(CONFIG_LORA_SPREADING_FACTOR),
      static_cast<std::uint8_t>(CONFIG_LORA_CODING_RATE_DENOMINATOR),
      static_cast<std::int8_t>(CONFIG_LORA_TX_POWER_DBM),
      static_cast<std::uint8_t>(CONFIG_LORA_SYNC_WORD),
  };
}
