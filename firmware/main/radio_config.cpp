#include "radio_config.hpp"

#include <cstdint>

#include "sdkconfig.h"

#ifndef CONFIG_LORA_PROFILE_LORAWAN_EU868
#define CONFIG_LORA_PROFILE_LORAWAN_EU868 0
#endif
#ifndef CONFIG_LORA_PROFILE_SX1276_DEFAULT
#define CONFIG_LORA_PROFILE_SX1276_DEFAULT 1
#endif
#ifndef CONFIG_LORA_PROFILE_CUSTOM
#define CONFIG_LORA_PROFILE_CUSTOM 0
#endif

#ifndef CONFIG_LORA_FREQUENCY_HZ
#if CONFIG_LORA_PROFILE_LORAWAN_EU868
#define CONFIG_LORA_FREQUENCY_HZ 868100000
#define CONFIG_LORA_BANDWIDTH_HZ 125000
#define CONFIG_LORA_SPREADING_FACTOR 12
#define CONFIG_LORA_CODING_RATE_DENOMINATOR 5
#define CONFIG_LORA_TX_POWER_DBM 14
#define CONFIG_LORA_SYNC_WORD 0x34
#else
#define CONFIG_LORA_FREQUENCY_HZ 868100000
#define CONFIG_LORA_BANDWIDTH_HZ 125000
#define CONFIG_LORA_SPREADING_FACTOR 7
#define CONFIG_LORA_CODING_RATE_DENOMINATOR 5
#define CONFIG_LORA_TX_POWER_DBM 14
#define CONFIG_LORA_SYNC_WORD 0x34
#endif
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

const char* mvp_profile_name() {
#if CONFIG_LORA_PROFILE_LORAWAN_EU868
  return "LoRaWAN EU868 baseline";
#elif CONFIG_LORA_PROFILE_CUSTOM
  return "Custom";
#else
  return "SX1276 default wiring (EU868)";
#endif
}
